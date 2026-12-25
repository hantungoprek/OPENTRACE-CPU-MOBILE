#include "benchmark/benchmark_engine.hpp"

#include <exception>
#include <new>
#include <utility>

#include "benchmark/monotonic_timer.hpp"

namespace opentrace {

namespace {

constexpr std::uint32_t kMaxStressDurationSeconds = 900U;

struct CleanupGuard {
  IWorkload& workload;
  ~CleanupGuard() noexcept {
    try {
      workload.cleanup();
    } catch (...) {
    }
  }
};

struct RunningFlagGuard {
  std::atomic<bool>& flag;
  ~RunningFlagGuard() noexcept {
    flag.store(false, std::memory_order_release);
  }
};

}  // namespace

ErrorCode BenchmarkEngine::validate_config(const BenchmarkConfig& config,
                                           std::string& error_out) {
  if (config.worker_count == 0) {
    error_out = "worker_count must be >= 1.";
    return ErrorCode::InvalidConfig;
  }
  if (config.core_scope == CoreScope::SingleCore && config.worker_count != 1) {
    error_out = "SingleCore scope requires worker_count == 1.";
    return ErrorCode::InvalidConfig;
  }
  if (config.mode == BenchmarkMode::Stress) {
    if (config.stress_duration_seconds == 0 ||
        config.stress_duration_seconds > kMaxStressDurationSeconds) {
      error_out =
          "Stress duration must be between 1 and 900 seconds (15 minutes max).";
      return ErrorCode::InvalidConfig;
    }
  }
  error_out.clear();
  return ErrorCode::None;
}

void BenchmarkEngine::set_status(EngineState state,
                                 ErrorCode error_code,
                                 double progress_fraction,
                                 std::uint32_t active_workers,
                                 std::string message) {
  std::lock_guard<std::mutex> lock(status_mutex_);
  status_.state = state;
  status_.error_code = error_code;
  status_.progress_fraction = progress_fraction;
  status_.active_workers = active_workers;
  status_.message = std::move(message);
}

BenchmarkResult BenchmarkEngine::finalize_stop_or_fail(
    EngineState target_state,
    ErrorCode error_code,
    std::string message,
    std::uint64_t total_elapsed_ns) {
  set_status(target_state, error_code, 0.0, 0, message);
  BenchmarkResult result;
  result.final_state = target_state;
  result.error_code = error_code;
  result.valid = false;
  result.total_elapsed_ns = total_elapsed_ns;
  result.error_message = std::move(message);
  return result;
}

BenchmarkResult BenchmarkEngine::run_sync(const BenchmarkConfig& config,
                                          IWorkload& workload) {
  bool expected = false;
  if (!running_.compare_exchange_strong(expected, true,
                                        std::memory_order_acq_rel)) {
    BenchmarkResult busy;
    busy.final_state = status().state;
    busy.error_code = ErrorCode::EngineBusy;
    busy.valid = false;
    busy.error_message = "Engine is already executing a benchmark.";
    return busy;
  }

  RunningFlagGuard running_guard{running_};
  cancel_token_.reset();

  std::string err;
  const ErrorCode cfg_err = validate_config(config, err);
  if (cfg_err != ErrorCode::None) {
    return finalize_stop_or_fail(EngineState::Failed, cfg_err, err, 0);
  }

  CleanupGuard cleanup_guard{workload};
  MonotonicTimer total_timer;
  total_timer.start();

  try {
    set_status(EngineState::Preparing, ErrorCode::None, 0.05,
               config.worker_count, "Preparing workload inputs");
    if (!workload.prepare(config.worker_count, err)) {
      total_timer.stop();
      return finalize_stop_or_fail(
          EngineState::Failed, ErrorCode::AllocationFailed,
          err.empty() ? "Failed to prepare workload." : err,
          total_timer.elapsed_ns());
    }

    if (cancel_token_.is_stop_requested()) {
      total_timer.stop();
      const bool interrupted = cancel_token_.is_interrupted();
      return finalize_stop_or_fail(
          interrupted ? EngineState::Interrupted : EngineState::Cancelled,
          interrupted ? ErrorCode::LifecycleInterrupted : ErrorCode::None,
          interrupted ? "Interrupted during preparation."
                      : "Cancelled during preparation.",
          total_timer.elapsed_ns());
    }

    set_status(EngineState::WarmUp, ErrorCode::None, 0.15, config.worker_count,
               "Running untimed warm-up");
    if (!workload.warmup(cancel_token_, err)) {
      total_timer.stop();
      if (cancel_token_.is_stop_requested()) {
        const bool interrupted = cancel_token_.is_interrupted();
        return finalize_stop_or_fail(
            interrupted ? EngineState::Interrupted : EngineState::Cancelled,
            interrupted ? ErrorCode::LifecycleInterrupted : ErrorCode::None,
            interrupted ? "Interrupted during warm-up."
                        : "Cancelled during warm-up.",
            total_timer.elapsed_ns());
      }
      return finalize_stop_or_fail(
          EngineState::Failed, ErrorCode::UnexpectedException,
          err.empty() ? "Warm-up failed." : err, total_timer.elapsed_ns());
    }

    if (cancel_token_.is_stop_requested()) {
      total_timer.stop();
      const bool interrupted = cancel_token_.is_interrupted();
      return finalize_stop_or_fail(
          interrupted ? EngineState::Interrupted : EngineState::Cancelled,
          interrupted ? ErrorCode::LifecycleInterrupted : ErrorCode::None,
          interrupted ? "Interrupted before timed execution."
                      : "Cancelled before timed execution.",
          total_timer.elapsed_ns());
    }

    set_status(EngineState::Running, ErrorCode::None, 0.30,
               config.worker_count, "Running timed compute section");

    WorkerManager worker_manager;
    const WorkerExecutionReport exec_report = worker_manager.run_parallel(
        config.worker_count, cancel_token_,
        [&workload](std::uint32_t worker_index, CancellationToken& token,
                    WorkerRunOutput& output, std::string& worker_err) {
          return workload.run_worker(worker_index, token, output, worker_err);
        });

    if (cancel_token_.is_stop_requested()) {
      total_timer.stop();
      const bool interrupted = cancel_token_.is_interrupted();
      return finalize_stop_or_fail(
          interrupted ? EngineState::Interrupted : EngineState::Cancelled,
          interrupted ? ErrorCode::LifecycleInterrupted : ErrorCode::None,
          interrupted ? "Interrupted during execution."
                      : "Cancelled during execution.",
          total_timer.elapsed_ns());
    }

    if (exec_report.error_code != ErrorCode::None) {
      total_timer.stop();
      return finalize_stop_or_fail(EngineState::Failed, exec_report.error_code,
                                   exec_report.error_message,
                                   total_timer.elapsed_ns());
    }

    set_status(EngineState::Validating, ErrorCode::None, 0.90, 0,
               "Validating workload outputs");

    std::string digest_or_checksum;
    if (!workload.validate(exec_report.outputs, digest_or_checksum, err)) {
      total_timer.stop();
      return finalize_stop_or_fail(
          EngineState::Failed, ErrorCode::ValidationFailed,
          err.empty() ? "Workload validation failed." : err,
          total_timer.elapsed_ns());
    }

    std::uint64_t total_ops = 0;
    for (const auto& out : exec_report.outputs) {
      total_ops += out.operations_count;
    }

    const double elapsed_sec =
        static_cast<double>(exec_report.wall_elapsed_ns) / 1'000'000'000.0;
    const double divisor = workload.throughput_divisor();
    const double throughput = (elapsed_sec > 0.0 && divisor > 0.0)
                                  ? (static_cast<double>(total_ops) / elapsed_sec) /
                                        divisor
                                  : 0.0;

    WorkloadRunMetrics metrics;
    metrics.workload = workload.kind();
    metrics.core_scope = config.core_scope;
    metrics.worker_count = config.worker_count;
    metrics.elapsed_ns = exec_report.wall_elapsed_ns;
    metrics.total_operations = total_ops;
    metrics.throughput_value = throughput;
    metrics.throughput_unit = workload.throughput_unit();
    metrics.digest_or_checksum = std::move(digest_or_checksum);
    metrics.valid = true;

    total_timer.stop();
    set_status(EngineState::Completed, ErrorCode::None, 1.0, 0,
               "Benchmark completed");

    BenchmarkResult result;
    result.final_state = EngineState::Completed;
    result.error_code = ErrorCode::None;
    result.valid = true;
    result.total_elapsed_ns = total_timer.elapsed_ns();
    result.runs.push_back(std::move(metrics));
    return result;
  } catch (const std::bad_alloc& e) {
    total_timer.stop();
    return finalize_stop_or_fail(EngineState::Failed,
                                 ErrorCode::AllocationFailed, e.what(),
                                 total_timer.elapsed_ns());
  } catch (const std::exception& e) {
    total_timer.stop();
    return finalize_stop_or_fail(EngineState::Failed,
                                 ErrorCode::UnexpectedException, e.what(),
                                 total_timer.elapsed_ns());
  } catch (...) {
    total_timer.stop();
    return finalize_stop_or_fail(EngineState::Failed,
                                 ErrorCode::UnexpectedException,
                                 "Unknown native exception in engine.",
                                 total_timer.elapsed_ns());
  }
}

void BenchmarkEngine::request_cancel() noexcept {
  cancel_token_.request_cancel();
  if (running_.load(std::memory_order_acquire)) {
    std::lock_guard<std::mutex> lock(status_mutex_);
    if (status_.state == EngineState::Preparing ||
        status_.state == EngineState::WarmUp ||
        status_.state == EngineState::Running ||
        status_.state == EngineState::Validating) {
      status_.state = EngineState::CancelRequested;
      status_.message = "Cancellation requested";
    }
  }
}

void BenchmarkEngine::request_interrupt() noexcept {
  cancel_token_.request_interrupt();
  if (running_.load(std::memory_order_acquire)) {
    std::lock_guard<std::mutex> lock(status_mutex_);
    if (status_.state == EngineState::Preparing ||
        status_.state == EngineState::WarmUp ||
        status_.state == EngineState::Running ||
        status_.state == EngineState::Validating) {
      status_.state = EngineState::CancelRequested;
      status_.error_code = ErrorCode::LifecycleInterrupted;
      status_.message = "Lifecycle interruption requested";
    }
  }
}

bool BenchmarkEngine::reset() noexcept {
  if (running_.load(std::memory_order_acquire)) {
    return false;
  }
  cancel_token_.reset();
  set_status(EngineState::Idle, ErrorCode::None, 0.0, 0, "Idle");
  return true;
}

bool BenchmarkEngine::is_running() const noexcept {
  return running_.load(std::memory_order_acquire);
}

EngineStatusSnapshot BenchmarkEngine::status() const {
  std::lock_guard<std::mutex> lock(status_mutex_);
  return status_;
}

}  // namespace opentrace

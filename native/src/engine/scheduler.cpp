#include "benchmark/scheduler.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <exception>
#include <new>
#include <numeric>
#include <thread>
#include <utility>

#include "benchmark/monotonic_timer.hpp"
#include "benchmark/worker_manager.hpp"
#include "benchmark/workloads/matrix_workload.hpp"
#include "benchmark/workloads/sha256_workload.hpp"
#include "benchmark/workloads/sieve_workload.hpp"

namespace opentrace {

namespace {

constexpr std::uint32_t kMaxStressDurationSeconds = 900U;

struct RunningFlagGuard {
  std::atomic<bool>& flag;
  ~RunningFlagGuard() noexcept {
    flag.store(false, std::memory_order_release);
  }
};

struct WorkloadCleanupGuard {
  IWorkload& workload;
  ~WorkloadCleanupGuard() noexcept {
    try {
      workload.cleanup();
    } catch (...) {
    }
  }
};

double compute_median(std::vector<double> values) {
  if (values.empty()) {
    return 0.0;
  }
  std::sort(values.begin(), values.end());
  const std::size_t n = values.size();
  if (n % 2U == 1U) {
    return values[n / 2U];
  }
  return 0.5 * (values[n / 2U - 1U] + values[n / 2U]);
}

ScheduleProfile resolve_profile(const SuiteConfig& config) {
  if (config.has_custom_profile) {
    return config.custom_profile;
  }
  switch (config.mode) {
    case BenchmarkMode::Quick:
      return ScheduleProfile::quick();
    case BenchmarkMode::Standard:
      return ScheduleProfile::standard();
    case BenchmarkMode::Stress:
      return ScheduleProfile::stress(config.stress_duration_seconds);
  }
  return ScheduleProfile::quick();
}

}  // namespace

ScheduleProfile ScheduleProfile::quick() {
  ScheduleProfile p;
  p.mode = BenchmarkMode::Quick;
  p.mode_label = "Quick / Informational";
  p.warmup_ms = 2000U;
  p.single_core_duration_ms = 10000U;
  p.single_core_runs = 1U;
  p.multi_core_duration_ms = 10000U;
  p.multi_core_runs = 1U;
  p.phase_break_ms = 0U;
  p.workload_cooldown_ms = 0U;
  return p;
}

ScheduleProfile ScheduleProfile::standard() {
  ScheduleProfile p;
  p.mode = BenchmarkMode::Standard;
  p.mode_label = "Standard / Official";
  p.warmup_ms = 3000U;
  p.single_core_duration_ms = 15000U;
  p.single_core_runs = 3U;
  p.multi_core_duration_ms = 30000U;
  p.multi_core_runs = 3U;
  p.phase_break_ms = 10000U;
  p.workload_cooldown_ms = 15000U;
  return p;
}

ScheduleProfile ScheduleProfile::stress(std::uint32_t duration_seconds) {
  ScheduleProfile p;
  p.mode = BenchmarkMode::Stress;
  p.mode_label = "Stress / Informational";
  p.warmup_ms = 2000U;
  p.stress_duration_seconds = duration_seconds;
  p.stress_interval_ms = 1000U;
  return p;
}

WorkloadPhaseSummary summarize_phase(
    WorkloadKind workload,
    CoreScope core_scope,
    std::uint32_t worker_count,
    const std::string& throughput_unit,
    const std::vector<WorkloadRunMetrics>& runs,
    bool allow_official_median,
    const std::string& secondary_unit,
    const std::vector<double>& secondary_values) {
  WorkloadPhaseSummary summary;
  summary.workload = workload;
  summary.core_scope = core_scope;
  summary.worker_count = worker_count;
  summary.throughput_unit = throughput_unit;
  summary.runs = runs;
  summary.secondary_unit = secondary_unit;

  std::vector<double> valid_values;
  std::vector<double> valid_secondary;
  for (std::size_t i = 0; i < runs.size(); ++i) {
    if (runs[i].valid) {
      valid_values.push_back(runs[i].throughput_value);
      if (i < secondary_values.size()) {
        valid_secondary.push_back(secondary_values[i]);
      }
    }
  }

  summary.valid_run_count = static_cast<std::uint32_t>(valid_values.size());
  if (!valid_values.empty()) {
    const auto [min_it, max_it] =
        std::minmax_element(valid_values.begin(), valid_values.end());
    summary.min_throughput = *min_it;
    summary.max_throughput = *max_it;
    const double sum =
        std::accumulate(valid_values.begin(), valid_values.end(), 0.0);
    summary.mean_throughput = sum / static_cast<double>(valid_values.size());

    if (valid_values.size() >= 2U && summary.mean_throughput > 0.0) {
      double sq_diff = 0.0;
      for (const double v : valid_values) {
        const double diff = v - summary.mean_throughput;
        sq_diff += diff * diff;
      }
      const double stddev = std::sqrt(
          sq_diff / static_cast<double>(valid_values.size() - 1U));
      summary.cv_percent = (stddev / summary.mean_throughput) * 100.0;
    }
  }

  if (!valid_secondary.empty()) {
    const auto [min_s, max_s] =
        std::minmax_element(valid_secondary.begin(), valid_secondary.end());
    summary.min_secondary_throughput = *min_s;
    summary.max_secondary_throughput = *max_s;
  }

  summary.official_median_published =
      allow_official_median && (summary.valid_run_count >= 3U);
  if (summary.official_median_published) {
    summary.median_throughput = compute_median(valid_values);
    if (!valid_secondary.empty()) {
      summary.median_secondary_throughput = compute_median(valid_secondary);
    }
  }

  return summary;
}

ErrorCode BenchmarkScheduler::validate_suite_config(const SuiteConfig& config,
                                                    std::string& error_out) {
  if (config.mode == BenchmarkMode::Stress) {
    const std::uint32_t dur = config.has_custom_profile
                                  ? config.custom_profile.stress_duration_seconds
                                  : config.stress_duration_seconds;
    if (dur == 0 || dur > kMaxStressDurationSeconds) {
      error_out =
          "Stress duration must be between 1 and 900 seconds (15 minutes max).";
      return ErrorCode::InvalidConfig;
    }
  }
  error_out.clear();
  return ErrorCode::None;
}

double BenchmarkScheduler::estimate_duration_seconds(
    const SuiteConfig& config) {
  const ScheduleProfile profile = resolve_profile(config);
  if (config.mode == BenchmarkMode::Stress) {
    return static_cast<double>(profile.warmup_ms) / 1000.0 +
           static_cast<double>(profile.stress_duration_seconds);
  }

  constexpr double kWorkloadCount = 3.0;
  const double per_workload_sec =
      (static_cast<double>(profile.warmup_ms) * 2.0 +
       static_cast<double>(profile.single_core_duration_ms) *
           profile.single_core_runs +
       static_cast<double>(profile.phase_break_ms) +
       static_cast<double>(profile.multi_core_duration_ms) *
           profile.multi_core_runs) /
      1000.0;
  const double cooldowns_sec =
      static_cast<double>(profile.workload_cooldown_ms) *
      (kWorkloadCount - 1.0) / 1000.0;
  return per_workload_sec * kWorkloadCount + cooldowns_sec;
}

void BenchmarkScheduler::set_status(EngineState state,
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

bool BenchmarkScheduler::sleep_interruptible(std::uint32_t duration_ms) {
  if (duration_ms == 0) {
    return !cancel_token_.is_stop_requested();
  }
  MonotonicTimer timer;
  timer.start();
  while (timer.elapsed_ms() < static_cast<double>(duration_ms)) {
    if (cancel_token_.is_stop_requested()) {
      return false;
    }
    const double remaining_ms =
        static_cast<double>(duration_ms) - timer.elapsed_ms();
    const auto slice_ms = static_cast<std::uint32_t>(
        std::min(remaining_ms, 50.0));
    if (slice_ms > 0) {
      std::this_thread::sleep_for(std::chrono::milliseconds(slice_ms));
    }
  }
  return !cancel_token_.is_stop_requested();
}

std::unique_ptr<IWorkload> BenchmarkScheduler::create_workload(
    WorkloadKind kind) const {
  switch (kind) {
    case WorkloadKind::Sieve:
      return std::make_unique<SieveWorkload>();
    case WorkloadKind::MatrixFp64:
      return std::make_unique<MatrixWorkload>();
    case WorkloadKind::Sha256:
      return std::make_unique<Sha256Workload>();
  }
  return std::make_unique<SieveWorkload>();
}

bool BenchmarkScheduler::execute_timed_run(IWorkload& workload,
                                           CoreScope scope,
                                           std::uint32_t worker_count,
                                           std::uint32_t target_duration_ms,
                                           WorkloadRunMetrics& metrics_out,
                                           double& secondary_throughput_out,
                                           ErrorCode& error_out,
                                           std::string& message_out) {
  WorkerManager wm;
  std::uint64_t total_ops = 0;
  std::uint64_t total_compute_ns = 0;
  std::vector<WorkerRunOutput> last_outputs;
  const std::uint64_t target_ns =
      static_cast<std::uint64_t>(target_duration_ms) * 1'000'000ULL;

  do {
    if (cancel_token_.is_stop_requested()) {
      error_out = cancel_token_.is_interrupted()
                      ? ErrorCode::LifecycleInterrupted
                      : ErrorCode::None;
      message_out = cancel_token_.is_interrupted()
                        ? "Interrupted during timed run."
                        : "Cancelled during timed run.";
      return false;
    }

    const WorkerExecutionReport report = wm.run_parallel(
        worker_count, cancel_token_,
        [&workload](std::uint32_t idx, CancellationToken& token,
                    WorkerRunOutput& output, std::string& err) {
          return workload.run_worker(idx, token, output, err);
        });

    if (cancel_token_.is_stop_requested()) {
      error_out = cancel_token_.is_interrupted()
                      ? ErrorCode::LifecycleInterrupted
                      : ErrorCode::None;
      message_out = cancel_token_.is_interrupted()
                        ? "Interrupted during worker execution."
                        : "Cancelled during worker execution.";
      return false;
    }

    if (report.error_code != ErrorCode::None) {
      error_out = report.error_code;
      message_out = report.error_message;
      return false;
    }

    total_compute_ns += report.wall_elapsed_ns;
    for (const auto& out : report.outputs) {
      total_ops += out.operations_count;
    }
    last_outputs = report.outputs;
  } while (total_compute_ns < target_ns);

  set_status(EngineState::Validating, ErrorCode::None,
             status().progress_fraction, 0,
             std::string("Validating ") + workload.name());

  std::string digest_or_checksum;
  std::string val_err;
  if (!workload.validate(last_outputs, digest_or_checksum, val_err)) {
    error_out = ErrorCode::ValidationFailed;
    message_out = val_err.empty() ? "Workload validation failed." : val_err;
    return false;
  }

  const double elapsed_sec =
      static_cast<double>(total_compute_ns) / 1'000'000'000.0;
  const double divisor = workload.throughput_divisor();
  const double throughput =
      (elapsed_sec > 0.0 && divisor > 0.0)
          ? (static_cast<double>(total_ops) / elapsed_sec) / divisor
          : 0.0;

  secondary_throughput_out = 0.0;
  if (workload.kind() == WorkloadKind::Sha256 && elapsed_sec > 0.0) {
    secondary_throughput_out =
        static_cast<double>(total_ops) /
        (static_cast<double>(Sha256Workload::kDefaultBufferBytes) *
         elapsed_sec);
  }

  metrics_out.workload = workload.kind();
  metrics_out.core_scope = scope;
  metrics_out.worker_count = worker_count;
  metrics_out.elapsed_ns = total_compute_ns;
  metrics_out.total_operations = total_ops;
  metrics_out.throughput_value = throughput;
  metrics_out.throughput_unit = workload.throughput_unit();
  metrics_out.digest_or_checksum = std::move(digest_or_checksum);
  metrics_out.valid = true;
  error_out = ErrorCode::None;
  return true;
}

SuiteBenchmarkReport BenchmarkScheduler::run_suite(const SuiteConfig& config) {
  SuiteBenchmarkReport report;
  report.mode = config.mode;
  report.logical_processors = WorkerManager::logical_processor_count();
  report.multi_core_workers = config.multi_core_worker_override > 0
                                  ? config.multi_core_worker_override
                                  : report.logical_processors;
  report.estimated_duration_seconds = estimate_duration_seconds(config);

  const ScheduleProfile profile = resolve_profile(config);
  report.mode_label = profile.mode_label;

  bool expected = false;
  if (!running_.compare_exchange_strong(expected, true,
                                        std::memory_order_acq_rel)) {
    report.final_state = status().state;
    report.error_code = ErrorCode::EngineBusy;
    report.error_message = "Scheduler is already executing a benchmark.";
    return report;
  }

  RunningFlagGuard running_guard{running_};
  cancel_token_.reset();

  std::string cfg_err;
  const ErrorCode cfg_code = validate_suite_config(config, cfg_err);
  if (cfg_code != ErrorCode::None) {
    report.final_state = EngineState::Failed;
    report.error_code = cfg_code;
    report.error_message = cfg_err;
    set_status(EngineState::Failed, cfg_code, 0.0, 0, cfg_err);
    return report;
  }

  MonotonicTimer total_timer;
  total_timer.start();

  try {
    if (config.mode == BenchmarkMode::Stress) {
      const std::uint32_t workers =
          (config.stress_scope == CoreScope::SingleCore)
              ? 1U
              : report.multi_core_workers;
      auto workload = create_workload(config.stress_workload);
      WorkloadCleanupGuard cleanup_guard{*workload};

      set_status(EngineState::Preparing, ErrorCode::None, 0.05, workers,
                 "Preparing stress workload");
      std::string err;
      if (!workload->prepare(workers, err)) {
        total_timer.stop();
        report.total_elapsed_ns = total_timer.elapsed_ns();
        report.final_state = EngineState::Failed;
        report.error_code = ErrorCode::AllocationFailed;
        report.error_message = err;
        set_status(EngineState::Failed, ErrorCode::AllocationFailed, 0.0, 0,
                   err);
        return report;
      }

      set_status(EngineState::WarmUp, ErrorCode::None, 0.10, workers,
                 "Warming up stress workload");
      if (!workload->warmup(cancel_token_, err)) {
        total_timer.stop();
        report.total_elapsed_ns = total_timer.elapsed_ns();
        const bool interrupted = cancel_token_.is_interrupted();
        report.final_state =
            interrupted ? EngineState::Interrupted : EngineState::Cancelled;
        report.error_code = interrupted ? ErrorCode::LifecycleInterrupted
                                        : ErrorCode::None;
        report.warnings.push_back("Stress test stopped during warm-up.");
        set_status(report.final_state, report.error_code, 0.0, 0,
                   "Stress stopped");
        return report;
      }

      const std::uint64_t stress_target_ns =
          static_cast<std::uint64_t>(profile.stress_duration_seconds) *
          1'000'000'000ULL;
      const std::uint64_t interval_ns =
          static_cast<std::uint64_t>(profile.stress_interval_ms) *
          1'000'000ULL;

      MonotonicTimer stress_timer;
      stress_timer.start();
      WorkerManager wm;
      std::uint64_t interval_ops = 0;
      std::uint64_t interval_compute_ns = 0;
      std::uint32_t interval_idx = 0;

      while (stress_timer.elapsed_ns() < stress_target_ns) {
        if (cancel_token_.is_stop_requested()) {
          break;
        }
        const double frac =
            0.10 + 0.85 * std::min(1.0, static_cast<double>(
                                            stress_timer.elapsed_ns()) /
                                            static_cast<double>(
                                                stress_target_ns));
        set_status(EngineState::Running, ErrorCode::None, frac, workers,
                   "Running stress test");

        const WorkerExecutionReport exec = wm.run_parallel(
            workers, cancel_token_,
            [&workload](std::uint32_t idx, CancellationToken& token,
                        WorkerRunOutput& output, std::string& werr) {
              return workload->run_worker(idx, token, output, werr);
            });

        if (cancel_token_.is_stop_requested()) {
          break;
        }
        if (exec.error_code != ErrorCode::None) {
          total_timer.stop();
          report.total_elapsed_ns = total_timer.elapsed_ns();
          report.final_state = EngineState::Failed;
          report.error_code = exec.error_code;
          report.error_message = exec.error_message;
          set_status(EngineState::Failed, exec.error_code, 0.0, 0,
                     exec.error_message);
          return report;
        }

        interval_compute_ns += exec.wall_elapsed_ns;
        for (const auto& out : exec.outputs) {
          interval_ops += out.operations_count;
        }

        if (interval_compute_ns >= interval_ns) {
          const double sec =
              static_cast<double>(interval_compute_ns) / 1'000'000'000.0;
          const double divisor = workload->throughput_divisor();
          const double tp = (sec > 0.0 && divisor > 0.0)
                                ? (static_cast<double>(interval_ops) / sec) /
                                      divisor
                                : 0.0;
          StressIntervalSample sample;
          sample.interval_index = interval_idx++;
          sample.elapsed_ns = stress_timer.elapsed_ns();
          sample.throughput_value = tp;
          sample.throughput_unit = workload->throughput_unit();
          sample.operations_in_interval = interval_ops;
          report.stress_samples.push_back(std::move(sample));
          interval_ops = 0;
          interval_compute_ns = 0;
        }
      }

      if (interval_compute_ns > 0 && !cancel_token_.is_stop_requested()) {
        const double sec =
            static_cast<double>(interval_compute_ns) / 1'000'000'000.0;
        const double divisor = workload->throughput_divisor();
        const double tp =
            (sec > 0.0 && divisor > 0.0)
                ? (static_cast<double>(interval_ops) / sec) / divisor
                : 0.0;
        StressIntervalSample sample;
        sample.interval_index = interval_idx++;
        sample.elapsed_ns = stress_timer.elapsed_ns();
        sample.throughput_value = tp;
        sample.throughput_unit = workload->throughput_unit();
        sample.operations_in_interval = interval_ops;
        report.stress_samples.push_back(std::move(sample));
      }

      total_timer.stop();
      report.total_elapsed_ns = total_timer.elapsed_ns();
      if (cancel_token_.is_stop_requested()) {
        const bool interrupted = cancel_token_.is_interrupted();
        report.final_state =
            interrupted ? EngineState::Interrupted : EngineState::Cancelled;
        report.error_code = interrupted ? ErrorCode::LifecycleInterrupted
                                        : ErrorCode::None;
        report.complete = false;
        report.warnings.push_back(
            "Stress test stopped early; marked incomplete.");
        set_status(report.final_state, report.error_code, 0.0, 0,
                   "Stress stopped early");
        return report;
      }

      report.final_state = EngineState::Completed;
      report.error_code = ErrorCode::None;
      report.complete = true;
      set_status(EngineState::Completed, ErrorCode::None, 1.0, 0,
                 "Stress test completed");
      return report;
    }

    // Quick or Standard suite across all 3 workloads.
    constexpr std::array<WorkloadKind, 3> kWorkloads = {
        WorkloadKind::Sieve,
        WorkloadKind::MatrixFp64,
        WorkloadKind::Sha256,
    };
    const bool is_standard = (config.mode == BenchmarkMode::Standard);

    for (std::size_t w_idx = 0; w_idx < kWorkloads.size(); ++w_idx) {
      const WorkloadKind kind = kWorkloads[w_idx];
      auto workload = create_workload(kind);
      WorkloadCleanupGuard cleanup_guard{*workload};

      const std::array<std::pair<CoreScope, std::uint32_t>, 2> scopes = {{
          {CoreScope::SingleCore, 1U},
          {CoreScope::MultiCore, report.multi_core_workers},
      }};

      for (std::size_t s_idx = 0; s_idx < scopes.size(); ++s_idx) {
        const CoreScope scope = scopes[s_idx].first;
        const std::uint32_t workers = scopes[s_idx].second;
        const std::uint32_t target_ms = (scope == CoreScope::SingleCore)
                                            ? profile.single_core_duration_ms
                                            : profile.multi_core_duration_ms;
        const std::uint32_t rep_count = (scope == CoreScope::SingleCore)
                                            ? profile.single_core_runs
                                            : profile.multi_core_runs;

        const double base_progress =
            (static_cast<double>(w_idx * 2U + s_idx)) / 6.0;

        set_status(EngineState::Preparing, ErrorCode::None, base_progress,
                   workers, std::string("Preparing ") + workload->name());
        std::string err;
        if (!workload->prepare(workers, err)) {
          total_timer.stop();
          report.total_elapsed_ns = total_timer.elapsed_ns();
          report.final_state = EngineState::Failed;
          report.error_code = ErrorCode::AllocationFailed;
          report.error_message = err;
          set_status(EngineState::Failed, ErrorCode::AllocationFailed, 0.0, 0,
                     err);
          return report;
        }

        set_status(EngineState::WarmUp, ErrorCode::None, base_progress + 0.02,
                   workers, std::string("Warm-up ") + workload->name());
        if (!workload->warmup(cancel_token_, err)) {
          total_timer.stop();
          report.total_elapsed_ns = total_timer.elapsed_ns();
          const bool interrupted = cancel_token_.is_interrupted();
          report.final_state =
              interrupted ? EngineState::Interrupted : EngineState::Cancelled;
          report.error_code = interrupted ? ErrorCode::LifecycleInterrupted
                                          : ErrorCode::None;
          report.warnings.push_back(
              "Suite stopped during warm-up; incomplete.");
          set_status(report.final_state, report.error_code, 0.0, 0,
                     "Suite stopped");
          return report;
        }

        std::vector<WorkloadRunMetrics> phase_runs;
        std::vector<double> secondary_vals;
        for (std::uint32_t r = 0; r < rep_count; ++r) {
          set_status(EngineState::Running, ErrorCode::None,
                     base_progress + 0.05 +
                         0.10 * (static_cast<double>(r) /
                                 static_cast<double>(rep_count)),
                     workers, std::string("Running ") + workload->name());

          WorkloadRunMetrics m;
          double sec_tp = 0.0;
          ErrorCode run_err = ErrorCode::None;
          std::string run_msg;
          if (!execute_timed_run(*workload, scope, workers, target_ms, m,
                                 sec_tp, run_err, run_msg)) {
            total_timer.stop();
            report.total_elapsed_ns = total_timer.elapsed_ns();
            if (cancel_token_.is_stop_requested()) {
              const bool interrupted = cancel_token_.is_interrupted();
              report.final_state = interrupted ? EngineState::Interrupted
                                               : EngineState::Cancelled;
              report.error_code = run_err;
              report.warnings.push_back(
                  "Suite stopped before all runs completed; no official "
                  "median published for incomplete phase.");
              // Record partial phase summary without official median.
              report.phase_summaries.push_back(summarize_phase(
                  kind, scope, workers, workload->throughput_unit(), phase_runs,
                  false, kind == WorkloadKind::Sha256 ? "hashes/s" : "",
                  secondary_vals));
              set_status(report.final_state, report.error_code, 0.0, 0,
                         run_msg);
              return report;
            }
            report.final_state = EngineState::Failed;
            report.error_code = run_err;
            report.error_message = run_msg;
            set_status(EngineState::Failed, run_err, 0.0, 0, run_msg);
            return report;
          }

          phase_runs.push_back(std::move(m));
          if (kind == WorkloadKind::Sha256) {
            secondary_vals.push_back(sec_tp);
          }
        }

        report.phase_summaries.push_back(summarize_phase(
            kind, scope, workers, workload->throughput_unit(), phase_runs,
            is_standard, kind == WorkloadKind::Sha256 ? "hashes/s" : "",
            secondary_vals));

        if (s_idx == 0 && profile.phase_break_ms > 0) {
          set_status(EngineState::Preparing, ErrorCode::None,
                     base_progress + 0.16, 0, "Phase break");
          if (!sleep_interruptible(profile.phase_break_ms)) {
            total_timer.stop();
            report.total_elapsed_ns = total_timer.elapsed_ns();
            const bool interrupted = cancel_token_.is_interrupted();
            report.final_state =
                interrupted ? EngineState::Interrupted : EngineState::Cancelled;
            report.error_code = interrupted ? ErrorCode::LifecycleInterrupted
                                            : ErrorCode::None;
            report.warnings.push_back("Suite stopped during phase break.");
            set_status(report.final_state, report.error_code, 0.0, 0,
                       "Suite stopped");
            return report;
          }
        }
      }

      if (w_idx + 1U < kWorkloads.size() && profile.workload_cooldown_ms > 0) {
        set_status(EngineState::Preparing, ErrorCode::None,
                   static_cast<double>(w_idx + 1U) / 3.0, 0,
                   "Workload cooldown");
        if (!sleep_interruptible(profile.workload_cooldown_ms)) {
          total_timer.stop();
          report.total_elapsed_ns = total_timer.elapsed_ns();
          const bool interrupted = cancel_token_.is_interrupted();
          report.final_state =
              interrupted ? EngineState::Interrupted : EngineState::Cancelled;
          report.error_code = interrupted ? ErrorCode::LifecycleInterrupted
                                          : ErrorCode::None;
          report.warnings.push_back("Suite stopped during workload cooldown.");
          set_status(report.final_state, report.error_code, 0.0, 0,
                     "Suite stopped");
          return report;
        }
      }
    }

    total_timer.stop();
    report.total_elapsed_ns = total_timer.elapsed_ns();
    report.final_state = EngineState::Completed;
    report.error_code = ErrorCode::None;
    report.complete = true;
    set_status(EngineState::Completed, ErrorCode::None, 1.0, 0,
               "Benchmark suite completed");
    return report;
  } catch (const std::bad_alloc& e) {
    total_timer.stop();
    report.total_elapsed_ns = total_timer.elapsed_ns();
    report.final_state = EngineState::Failed;
    report.error_code = ErrorCode::AllocationFailed;
    report.error_message = e.what();
    set_status(EngineState::Failed, ErrorCode::AllocationFailed, 0.0, 0,
               e.what());
    return report;
  } catch (const std::exception& e) {
    total_timer.stop();
    report.total_elapsed_ns = total_timer.elapsed_ns();
    report.final_state = EngineState::Failed;
    report.error_code = ErrorCode::UnexpectedException;
    report.error_message = e.what();
    set_status(EngineState::Failed, ErrorCode::UnexpectedException, 0.0, 0,
               e.what());
    return report;
  } catch (...) {
    total_timer.stop();
    report.total_elapsed_ns = total_timer.elapsed_ns();
    report.final_state = EngineState::Failed;
    report.error_code = ErrorCode::UnexpectedException;
    report.error_message = "Unknown native exception in scheduler.";
    set_status(EngineState::Failed, ErrorCode::UnexpectedException, 0.0, 0,
               report.error_message);
    return report;
  }
}

void BenchmarkScheduler::request_cancel() noexcept {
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

void BenchmarkScheduler::request_interrupt() noexcept {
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

bool BenchmarkScheduler::reset() noexcept {
  if (running_.load(std::memory_order_acquire)) {
    return false;
  }
  cancel_token_.reset();
  set_status(EngineState::Idle, ErrorCode::None, 0.0, 0, "Idle");
  return true;
}

bool BenchmarkScheduler::is_running() const noexcept {
  return running_.load(std::memory_order_acquire);
}

EngineStatusSnapshot BenchmarkScheduler::status() const {
  std::lock_guard<std::mutex> lock(status_mutex_);
  return status_;
}

}  // namespace opentrace

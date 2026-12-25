#include "benchmark/benchmark_engine.hpp"
#include "benchmark/cancellation_token.hpp"
#include "benchmark/monotonic_timer.hpp"
#include "benchmark/worker_manager.hpp"
#include "benchmark/workload.hpp"

#include <atomic>
#include <cassert>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

class StubWorkload final : public opentrace::IWorkload {
 public:
  bool fail_validation = false;
  bool block_until_cancelled = false;
  std::atomic<bool> in_run_worker{false};
  std::atomic<int> cleanup_calls{0};

  [[nodiscard]] opentrace::WorkloadKind kind() const noexcept override {
    return opentrace::WorkloadKind::Sieve;
  }

  [[nodiscard]] const char* name() const noexcept override {
    return "stub_sieve";
  }

  [[nodiscard]] const char* throughput_unit() const noexcept override {
    return "ops/s";
  }

  bool prepare(std::uint32_t worker_count, std::string& error_out) override {
    if (worker_count == 0) {
      error_out = "Invalid worker_count";
      return false;
    }
    return true;
  }

  bool warmup(opentrace::CancellationToken& token,
              std::string& /*error_out*/) override {
    return !token.is_stop_requested();
  }

  bool run_worker(std::uint32_t worker_index,
                  opentrace::CancellationToken& token,
                  opentrace::WorkerRunOutput& output,
                  std::string& /*error_out*/) override {
    in_run_worker.store(true, std::memory_order_release);
    output.worker_index = worker_index;
    output.operations_count = 0;

    if (block_until_cancelled) {
      while (!token.is_stop_requested()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        output.operations_count += 1;
      }
      return false;
    }

    for (int i = 0; i < 1000; ++i) {
      if (token.is_stop_requested()) {
        return false;
      }
      output.operations_count += 1;
    }
    output.checksum = static_cast<std::uint64_t>(worker_index + 1) * 42ULL;
    return true;
  }

  bool validate(const std::vector<opentrace::WorkerRunOutput>& outputs,
                std::string& digest_or_checksum_out,
                std::string& error_out) override {
    if (fail_validation) {
      error_out = "Forced validation failure";
      return false;
    }
    std::uint64_t sum = 0;
    for (const auto& o : outputs) {
      sum += o.checksum;
    }
    digest_or_checksum_out = std::to_string(sum);
    return !outputs.empty();
  }

  void cleanup() noexcept override {
    cleanup_calls.fetch_add(1, std::memory_order_relaxed);
  }
};

void test_monotonic_timer() {
  opentrace::MonotonicTimer timer;
  assert(!timer.is_running());
  assert(timer.elapsed_ns() == 0);

  const auto t0 = opentrace::MonotonicTimer::now_ns();
  timer.start();
  assert(timer.is_running());
  std::this_thread::sleep_for(std::chrono::milliseconds(5));
  timer.stop();
  assert(!timer.is_running());
  const auto elapsed = timer.elapsed_ns();
  const auto t1 = opentrace::MonotonicTimer::now_ns();
  assert(elapsed > 0);
  assert(t1 >= t0);

  timer.reset();
  assert(timer.elapsed_ns() == 0);
}

void test_cancellation_token() {
  opentrace::CancellationToken token;
  assert(!token.is_stop_requested());
  assert(!token.is_cancelled());
  assert(!token.is_interrupted());

  token.request_cancel();
  assert(token.is_stop_requested());
  assert(token.is_cancelled());
  assert(!token.is_interrupted());

  // Interrupt overrides cancel.
  token.request_interrupt();
  assert(token.is_stop_requested());
  assert(token.is_interrupted());
  assert(!token.is_cancelled());

  token.reset();
  assert(!token.is_stop_requested());
}

void test_config_validation() {
  std::string err;
  opentrace::BenchmarkConfig cfg;
  cfg.worker_count = 0;
  assert(opentrace::BenchmarkEngine::validate_config(cfg, err) ==
         opentrace::ErrorCode::InvalidConfig);

  cfg.worker_count = 2;
  cfg.core_scope = opentrace::CoreScope::SingleCore;
  assert(opentrace::BenchmarkEngine::validate_config(cfg, err) ==
         opentrace::ErrorCode::InvalidConfig);

  cfg.core_scope = opentrace::CoreScope::MultiCore;
  cfg.mode = opentrace::BenchmarkMode::Stress;
  cfg.stress_duration_seconds = 0;
  assert(opentrace::BenchmarkEngine::validate_config(cfg, err) ==
         opentrace::ErrorCode::InvalidConfig);

  cfg.stress_duration_seconds = 901;
  assert(opentrace::BenchmarkEngine::validate_config(cfg, err) ==
         opentrace::ErrorCode::InvalidConfig);

  cfg.stress_duration_seconds = 60;
  assert(opentrace::BenchmarkEngine::validate_config(cfg, err) ==
         opentrace::ErrorCode::None);
}

void test_engine_happy_path_and_validation_fail() {
  opentrace::BenchmarkEngine engine;
  assert(!engine.is_running());
  assert(engine.status().state == opentrace::EngineState::Idle);

  StubWorkload workload;
  opentrace::BenchmarkConfig cfg;
  cfg.mode = opentrace::BenchmarkMode::Quick;
  cfg.core_scope = opentrace::CoreScope::MultiCore;
  cfg.worker_count = 2;

  const auto result = engine.run_sync(cfg, workload);
  assert(result.final_state == opentrace::EngineState::Completed);
  assert(result.error_code == opentrace::ErrorCode::None);
  assert(result.valid);
  assert(result.runs.size() == 1);
  assert(result.runs[0].total_operations == 2000);
  assert(result.runs[0].valid);
  assert(workload.cleanup_calls.load() == 1);

  workload.fail_validation = true;
  const auto fail_res = engine.run_sync(cfg, workload);
  assert(fail_res.final_state == opentrace::EngineState::Failed);
  assert(fail_res.error_code == opentrace::ErrorCode::ValidationFailed);
  assert(!fail_res.valid);
  assert(workload.cleanup_calls.load() == 2);
}

void test_engine_cancel_interrupt_and_busy() {
  opentrace::BenchmarkEngine engine;
  StubWorkload workload;
  workload.block_until_cancelled = true;

  opentrace::BenchmarkConfig cfg;
  cfg.mode = opentrace::BenchmarkMode::Quick;
  cfg.core_scope = opentrace::CoreScope::MultiCore;
  cfg.worker_count = 2;

  opentrace::BenchmarkResult async_res;
  std::thread runner([&]() { async_res = engine.run_sync(cfg, workload); });

  while (!workload.in_run_worker.load(std::memory_order_acquire)) {
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }

  // Concurrent run_sync must return EngineBusy.
  StubWorkload other;
  const auto busy_res = engine.run_sync(cfg, other);
  assert(busy_res.error_code == opentrace::ErrorCode::EngineBusy);
  assert(!busy_res.valid);

  engine.request_cancel();
  runner.join();

  assert(async_res.final_state == opentrace::EngineState::Cancelled);
  assert(!async_res.valid);
  assert(workload.cleanup_calls.load() == 1);

  // Test lifecycle interruption.
  workload.in_run_worker.store(false, std::memory_order_release);
  opentrace::BenchmarkResult int_res;
  std::thread runner2([&]() { int_res = engine.run_sync(cfg, workload); });
  while (!workload.in_run_worker.load(std::memory_order_acquire)) {
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
  engine.request_interrupt();
  runner2.join();

  assert(int_res.final_state == opentrace::EngineState::Interrupted);
  assert(int_res.error_code == opentrace::ErrorCode::LifecycleInterrupted);
  assert(!int_res.valid);
  assert(engine.reset());
  assert(engine.status().state == opentrace::EngineState::Idle);
}

void test_worker_manager_exception_safety() {
  opentrace::WorkerManager wm;
  assert(opentrace::WorkerManager::logical_processor_count() >= 1);

  opentrace::CancellationToken token;
  const auto report = wm.run_parallel(
      2, token,
      [](std::uint32_t idx, opentrace::CancellationToken& /*t*/,
         opentrace::WorkerRunOutput& /*out*/, std::string& /*err*/) -> bool {
        if (idx == 1) {
          throw std::runtime_error("Simulated worker exception");
        }
        return true;
      });
  assert(report.error_code == opentrace::ErrorCode::UnexpectedException);
}

}  // namespace

int main() {
  test_monotonic_timer();
  test_cancellation_token();
  test_config_validation();
  test_engine_happy_path_and_validation_fail();
  test_engine_cancel_interrupt_and_busy();
  test_worker_manager_exception_safety();

  std::cout << "opentrace_engine_foundation_tests: all tests passed\n";
  return 0;
}

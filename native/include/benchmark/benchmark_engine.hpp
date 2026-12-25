#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>

#include "benchmark/cancellation_token.hpp"
#include "benchmark/types.hpp"
#include "benchmark/worker_manager.hpp"
#include "benchmark/workload.hpp"

namespace opentrace {

/// Coordinates benchmark lifecycle, state transitions, cancellation, and errors.
class BenchmarkEngine {
 public:
  BenchmarkEngine() = default;
  BenchmarkEngine(const BenchmarkEngine&) = delete;
  BenchmarkEngine& operator=(const BenchmarkEngine&) = delete;

  [[nodiscard]] static ErrorCode validate_config(const BenchmarkConfig& config,
                                                 std::string& error_out);

  /// Executes a single workload pass through Preparing -> WarmUp -> Running -> Validating.
  BenchmarkResult run_sync(const BenchmarkConfig& config, IWorkload& workload);

  void request_cancel() noexcept;
  void request_interrupt() noexcept;
  bool reset() noexcept;

  [[nodiscard]] bool is_running() const noexcept;
  [[nodiscard]] EngineStatusSnapshot status() const;

 private:
  void set_status(EngineState state,
                  ErrorCode error_code,
                  double progress_fraction,
                  std::uint32_t active_workers,
                  std::string message);

  BenchmarkResult finalize_stop_or_fail(EngineState target_state,
                                        ErrorCode error_code,
                                        std::string message,
                                        std::uint64_t total_elapsed_ns);

  mutable std::mutex status_mutex_;
  EngineStatusSnapshot status_;
  CancellationToken cancel_token_;
  std::atomic<bool> running_{false};
};

}  // namespace opentrace

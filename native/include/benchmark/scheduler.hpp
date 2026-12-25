#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "benchmark/cancellation_token.hpp"
#include "benchmark/types.hpp"
#include "benchmark/workload.hpp"

namespace opentrace {

struct MobileProfileInfo {
  std::string profile_id = "opentrace_mobile_v1";
  std::string profile_version = "1.0.0";
  std::string platform_class = "mobile";
};

struct ScheduleProfile {
  BenchmarkMode mode = BenchmarkMode::Quick;
  std::string mode_label;
  std::uint32_t warmup_ms = 0;
  std::uint32_t single_core_duration_ms = 0;
  std::uint32_t single_core_runs = 1;
  std::uint32_t multi_core_duration_ms = 0;
  std::uint32_t multi_core_runs = 1;
  std::uint32_t phase_break_ms = 0;
  std::uint32_t workload_cooldown_ms = 0;
  std::uint32_t stress_duration_seconds = 900;
  std::uint32_t stress_interval_ms = 1000;

  static ScheduleProfile quick();
  static ScheduleProfile standard();
  static ScheduleProfile stress(std::uint32_t duration_seconds = 900);
};

struct SuiteConfig {
  BenchmarkMode mode = BenchmarkMode::Quick;
  WorkloadKind stress_workload = WorkloadKind::MatrixFp64;
  CoreScope stress_scope = CoreScope::MultiCore;
  std::uint32_t stress_duration_seconds = 900;
  /// Optional override for multi-core worker count (0 = auto logical processors).
  std::uint32_t multi_core_worker_override = 0;
  /// Optional custom schedule profile (if has_custom_profile is true).
  bool has_custom_profile = false;
  ScheduleProfile custom_profile;
};

struct WorkloadPhaseSummary {
  WorkloadKind workload = WorkloadKind::Sieve;
  CoreScope core_scope = CoreScope::SingleCore;
  std::uint32_t worker_count = 1;
  std::string throughput_unit;
  std::vector<WorkloadRunMetrics> runs;
  std::uint32_t valid_run_count = 0;
  bool official_median_published = false;
  double median_throughput = 0.0;
  double min_throughput = 0.0;
  double max_throughput = 0.0;
  double mean_throughput = 0.0;
  double cv_percent = 0.0;

  /// Optional secondary metric (e.g., hashes/s for SHA-256 alongside MB/s).
  std::string secondary_unit;
  double median_secondary_throughput = 0.0;
  double min_secondary_throughput = 0.0;
  double max_secondary_throughput = 0.0;
};

struct StressIntervalSample {
  std::uint32_t interval_index = 0;
  std::uint64_t elapsed_ns = 0;
  double throughput_value = 0.0;
  std::string throughput_unit;
  std::uint64_t operations_in_interval = 0;
};

struct SuiteBenchmarkReport {
  MobileProfileInfo mobile_profile;
  BenchmarkMode mode = BenchmarkMode::Quick;
  std::string mode_label;
  EngineState final_state = EngineState::Idle;
  ErrorCode error_code = ErrorCode::None;
  bool complete = false;
  std::uint32_t logical_processors = 1;
  std::uint32_t multi_core_workers = 1;
  std::uint64_t total_elapsed_ns = 0;
  double estimated_duration_seconds = 0.0;
  std::vector<WorkloadPhaseSummary> phase_summaries;
  std::vector<StressIntervalSample> stress_samples;
  std::vector<std::string> warnings;
  std::string error_message;
};

/// Computes summary statistics; official_median_published is true only when
/// require_three_valid_runs is met (or >= 3 valid runs in Standard mode).
WorkloadPhaseSummary summarize_phase(
    WorkloadKind workload,
    CoreScope core_scope,
    std::uint32_t worker_count,
    const std::string& throughput_unit,
    const std::vector<WorkloadRunMetrics>& runs,
    bool allow_official_median,
    const std::string& secondary_unit = "",
    const std::vector<double>& secondary_values = {});

/// Orchestrates Quick, Standard, and Stress schedules across workloads.
class BenchmarkScheduler {
 public:
  BenchmarkScheduler() = default;
  BenchmarkScheduler(const BenchmarkScheduler&) = delete;
  BenchmarkScheduler& operator=(const BenchmarkScheduler&) = delete;

  [[nodiscard]] static ErrorCode validate_suite_config(
      const SuiteConfig& config,
      std::string& error_out);

  [[nodiscard]] static double estimate_duration_seconds(
      const SuiteConfig& config);

  SuiteBenchmarkReport run_suite(const SuiteConfig& config);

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

  bool sleep_interruptible(std::uint32_t duration_ms);

  std::unique_ptr<IWorkload> create_workload(WorkloadKind kind) const;

  bool execute_timed_run(IWorkload& workload,
                         CoreScope scope,
                         std::uint32_t worker_count,
                         std::uint32_t target_duration_ms,
                         WorkloadRunMetrics& metrics_out,
                         double& secondary_throughput_out,
                         ErrorCode& error_out,
                         std::string& message_out);

  mutable std::mutex status_mutex_;
  EngineStatusSnapshot status_;
  CancellationToken cancel_token_;
  std::atomic<bool> running_{false};
};

}  // namespace opentrace

#include "benchmark/scheduler.hpp"

#include <cassert>
#include <chrono>
#include <cmath>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {

void test_default_profiles_and_validation() {
  const auto q = opentrace::ScheduleProfile::quick();
  assert(q.warmup_ms == 2000U);
  assert(q.single_core_duration_ms == 10000U);
  assert(q.single_core_runs == 1U);
  assert(q.multi_core_duration_ms == 10000U);
  assert(q.multi_core_runs == 1U);
  assert(q.mode_label == "Quick / Informational");

  const auto s = opentrace::ScheduleProfile::standard();
  assert(s.warmup_ms == 3000U);
  assert(s.single_core_duration_ms == 15000U);
  assert(s.single_core_runs == 3U);
  assert(s.multi_core_duration_ms == 30000U);
  assert(s.multi_core_runs == 3U);
  assert(s.phase_break_ms == 10000U);
  assert(s.workload_cooldown_ms == 15000U);
  assert(s.mode_label == "Standard / Official");

  const auto st = opentrace::ScheduleProfile::stress();
  assert(st.stress_duration_seconds == 900U);
  assert(st.mode_label == "Stress / Informational");

  std::string err;
  opentrace::SuiteConfig bad;
  bad.mode = opentrace::BenchmarkMode::Stress;
  bad.stress_duration_seconds = 0;
  assert(opentrace::BenchmarkScheduler::validate_suite_config(bad, err) ==
         opentrace::ErrorCode::InvalidConfig);

  bad.stress_duration_seconds = 901;
  assert(opentrace::BenchmarkScheduler::validate_suite_config(bad, err) ==
         opentrace::ErrorCode::InvalidConfig);

  bad.stress_duration_seconds = 900;
  assert(opentrace::BenchmarkScheduler::validate_suite_config(bad, err) ==
         opentrace::ErrorCode::None);

  opentrace::SuiteConfig std_cfg;
  std_cfg.mode = opentrace::BenchmarkMode::Standard;
  assert(opentrace::BenchmarkScheduler::estimate_duration_seconds(std_cfg) >
         450.0);
}

void test_median_and_incomplete_policy() {
  std::vector<opentrace::WorkloadRunMetrics> runs(3);
  runs[0].valid = true;
  runs[0].throughput_value = 10.0;
  runs[1].valid = true;
  runs[1].throughput_value = 30.0;
  runs[2].valid = true;
  runs[2].throughput_value = 20.0;

  const auto complete_sum = opentrace::summarize_phase(
      opentrace::WorkloadKind::MatrixFp64, opentrace::CoreScope::SingleCore,
      1, "GFLOPS", runs, true);
  assert(complete_sum.valid_run_count == 3);
  assert(complete_sum.official_median_published);
  assert(std::abs(complete_sum.median_throughput - 20.0) < 1e-9);
  assert(std::abs(complete_sum.min_throughput - 10.0) < 1e-9);
  assert(std::abs(complete_sum.max_throughput - 30.0) < 1e-9);
  assert(complete_sum.cv_percent > 0.0);

  // Incomplete Standard (< 3 valid runs) must NOT publish official median.
  runs[2].valid = false;
  const auto incomplete_sum = opentrace::summarize_phase(
      opentrace::WorkloadKind::MatrixFp64, opentrace::CoreScope::SingleCore,
      1, "GFLOPS", runs, true);
  assert(incomplete_sum.valid_run_count == 2);
  assert(!incomplete_sum.official_median_published);
  assert(incomplete_sum.median_throughput == 0.0);
}

void test_accelerated_quick_and_standard_suites() {
  opentrace::BenchmarkScheduler scheduler;

  // Quick suite (1 run per scope, 20ms target window for fast test).
  {
    opentrace::SuiteConfig cfg;
    cfg.mode = opentrace::BenchmarkMode::Quick;
    cfg.multi_core_worker_override = 2;
    cfg.has_custom_profile = true;
    cfg.custom_profile = opentrace::ScheduleProfile::quick();
    cfg.custom_profile.warmup_ms = 0;
    cfg.custom_profile.single_core_duration_ms = 20;
    cfg.custom_profile.multi_core_duration_ms = 20;

    const auto report = scheduler.run_suite(cfg);
    assert(report.final_state == opentrace::EngineState::Completed);
    assert(report.complete);
    assert(report.mobile_profile.profile_id == "opentrace_mobile_v1");
    assert(report.phase_summaries.size() == 6);
    for (const auto& phase : report.phase_summaries) {
      assert(phase.valid_run_count == 1);
      assert(!phase.official_median_published);
      assert(phase.runs.size() == 1);
      assert(phase.runs[0].valid);
      assert(phase.runs[0].throughput_value > 0.0);
      if (phase.workload == opentrace::WorkloadKind::Sha256) {
        assert(phase.secondary_unit == "hashes/s");
        assert(phase.min_secondary_throughput > 0.0);
      }
    }
  }

  // Standard suite (3 runs per scope, 20ms target window, 10ms breaks).
  {
    opentrace::SuiteConfig cfg;
    cfg.mode = opentrace::BenchmarkMode::Standard;
    cfg.multi_core_worker_override = 2;
    cfg.has_custom_profile = true;
    cfg.custom_profile = opentrace::ScheduleProfile::standard();
    cfg.custom_profile.warmup_ms = 0;
    cfg.custom_profile.single_core_duration_ms = 20;
    cfg.custom_profile.multi_core_duration_ms = 20;
    cfg.custom_profile.phase_break_ms = 10;
    cfg.custom_profile.workload_cooldown_ms = 10;

    const auto report = scheduler.run_suite(cfg);
    assert(report.final_state == opentrace::EngineState::Completed);
    assert(report.complete);
    assert(report.phase_summaries.size() == 6);
    for (const auto& phase : report.phase_summaries) {
      assert(phase.valid_run_count == 3);
      assert(phase.official_median_published);
      assert(phase.median_throughput > 0.0);
      assert(phase.min_throughput <= phase.median_throughput);
      assert(phase.median_throughput <= phase.max_throughput);
    }
  }
}

void test_stress_completion_and_cancellation() {
  opentrace::BenchmarkScheduler scheduler;

  // Short stress test completion (1 second, 200ms intervals).
  {
    opentrace::SuiteConfig cfg;
    cfg.mode = opentrace::BenchmarkMode::Stress;
    cfg.stress_workload = opentrace::WorkloadKind::Sha256;
    cfg.multi_core_worker_override = 2;
    cfg.has_custom_profile = true;
    cfg.custom_profile = opentrace::ScheduleProfile::stress(1);
    cfg.custom_profile.stress_interval_ms = 200;

    const auto report = scheduler.run_suite(cfg);
    assert(report.final_state == opentrace::EngineState::Completed);
    assert(report.complete);
    assert(!report.stress_samples.empty());
  }

  // Stress test cooperative cancellation.
  {
    opentrace::SuiteConfig cfg;
    cfg.mode = opentrace::BenchmarkMode::Stress;
    cfg.stress_workload = opentrace::WorkloadKind::MatrixFp64;
    cfg.multi_core_worker_override = 2;
    cfg.has_custom_profile = true;
    cfg.custom_profile = opentrace::ScheduleProfile::stress(10);
    cfg.custom_profile.stress_interval_ms = 100;

    opentrace::SuiteBenchmarkReport report;
    std::thread t([&]() { report = scheduler.run_suite(cfg); });
    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    scheduler.request_cancel();
    t.join();

    assert(report.final_state == opentrace::EngineState::Cancelled);
    assert(!report.complete);
    assert(!report.warnings.empty());
  }
}

}  // namespace

int main() {
  test_default_profiles_and_validation();
  test_median_and_incomplete_policy();
  test_accelerated_quick_and_standard_suites();
  test_stress_completion_and_cancellation();

  std::cout << "opentrace_scheduler_tests: all tests passed\n";
  return 0;
}

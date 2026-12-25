#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace opentrace {

enum class EngineState : std::uint8_t {
  Idle = 0,
  Preparing,
  WarmUp,
  Running,
  Validating,
  Completed,
  CancelRequested,
  Cancelled,
  Interrupted,
  Failed,
};

enum class ErrorCode : std::uint8_t {
  None = 0,
  InvalidConfig,
  EngineBusy,
  AllocationFailed,
  WorkerCreationFailed,
  ValidationFailed,
  AbiMismatch,
  PlatformUnavailable,
  LifecycleInterrupted,
  StorageFailure,
  UnexpectedException,
};

enum class WorkloadKind : std::uint8_t {
  Sieve = 0,
  MatrixFp64,
  Sha256,
};

enum class BenchmarkMode : std::uint8_t {
  Quick = 0,
  Standard,
  Stress,
};

enum class CoreScope : std::uint8_t {
  SingleCore = 0,
  MultiCore,
};

struct BenchmarkConfig {
  BenchmarkMode mode = BenchmarkMode::Quick;
  WorkloadKind workload = WorkloadKind::Sieve;
  CoreScope core_scope = CoreScope::SingleCore;
  std::uint32_t worker_count = 1;
  std::uint32_t stress_duration_seconds = 0;
};

struct WorkerRunOutput {
  std::uint32_t worker_index = 0;
  std::uint64_t operations_count = 0;
  std::uint64_t elapsed_ns = 0;
  std::uint64_t checksum = 0;
  bool completed = false;
};

struct WorkloadRunMetrics {
  WorkloadKind workload = WorkloadKind::Sieve;
  CoreScope core_scope = CoreScope::SingleCore;
  std::uint32_t worker_count = 1;
  std::uint64_t elapsed_ns = 0;
  std::uint64_t total_operations = 0;
  double throughput_value = 0.0;
  std::string throughput_unit;
  std::string digest_or_checksum;
  bool valid = false;
};

struct EngineStatusSnapshot {
  EngineState state = EngineState::Idle;
  ErrorCode error_code = ErrorCode::None;
  double progress_fraction = 0.0;
  std::uint32_t active_workers = 0;
  std::string message;
};

struct BenchmarkResult {
  EngineState final_state = EngineState::Idle;
  ErrorCode error_code = ErrorCode::None;
  bool valid = false;
  std::uint64_t total_elapsed_ns = 0;
  std::vector<WorkloadRunMetrics> runs;
  std::string error_message;
};

const char* to_string(EngineState state) noexcept;
const char* to_string(ErrorCode code) noexcept;
const char* to_string(WorkloadKind kind) noexcept;
const char* to_string(BenchmarkMode mode) noexcept;
const char* to_string(CoreScope scope) noexcept;

}  // namespace opentrace

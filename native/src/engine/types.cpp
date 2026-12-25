#include "benchmark/types.hpp"

namespace opentrace {

const char* to_string(EngineState state) noexcept {
  switch (state) {
    case EngineState::Idle:
      return "idle";
    case EngineState::Preparing:
      return "preparing";
    case EngineState::WarmUp:
      return "warm_up";
    case EngineState::Running:
      return "running";
    case EngineState::Validating:
      return "validating";
    case EngineState::Completed:
      return "completed";
    case EngineState::CancelRequested:
      return "cancel_requested";
    case EngineState::Cancelled:
      return "cancelled";
    case EngineState::Interrupted:
      return "interrupted";
    case EngineState::Failed:
      return "failed";
  }
  return "unknown";
}

const char* to_string(ErrorCode code) noexcept {
  switch (code) {
    case ErrorCode::None:
      return "none";
    case ErrorCode::InvalidConfig:
      return "invalid_config";
    case ErrorCode::EngineBusy:
      return "engine_busy";
    case ErrorCode::AllocationFailed:
      return "allocation_failed";
    case ErrorCode::WorkerCreationFailed:
      return "worker_creation_failed";
    case ErrorCode::ValidationFailed:
      return "validation_failed";
    case ErrorCode::AbiMismatch:
      return "abi_mismatch";
    case ErrorCode::PlatformUnavailable:
      return "platform_unavailable";
    case ErrorCode::LifecycleInterrupted:
      return "lifecycle_interrupted";
    case ErrorCode::StorageFailure:
      return "storage_failure";
    case ErrorCode::UnexpectedException:
      return "unexpected_exception";
  }
  return "unknown";
}

const char* to_string(WorkloadKind kind) noexcept {
  switch (kind) {
    case WorkloadKind::Sieve:
      return "sieve";
    case WorkloadKind::MatrixFp64:
      return "matrix_fp64";
    case WorkloadKind::Sha256:
      return "sha256";
  }
  return "unknown";
}

const char* to_string(BenchmarkMode mode) noexcept {
  switch (mode) {
    case BenchmarkMode::Quick:
      return "quick";
    case BenchmarkMode::Standard:
      return "standard";
    case BenchmarkMode::Stress:
      return "stress";
  }
  return "unknown";
}

const char* to_string(CoreScope scope) noexcept {
  switch (scope) {
    case CoreScope::SingleCore:
      return "single_core";
    case CoreScope::MultiCore:
      return "multi_core";
  }
  return "unknown";
}

}  // namespace opentrace

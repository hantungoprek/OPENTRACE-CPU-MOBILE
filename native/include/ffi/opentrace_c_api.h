#ifndef OPENTRACE_C_API_H
#define OPENTRACE_C_API_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32)
#if defined(OPENTRACE_FFI_EXPORTS)
#define OPENTRACE_API __declspec(dllexport)
#else
#define OPENTRACE_API __declspec(dllimport)
#endif
#else
#define OPENTRACE_API __attribute__((visibility("default")))
#endif

#define OPENTRACE_C_ABI_VERSION 1U

typedef struct OpentraceEngineHandle OpentraceEngineHandle;

typedef enum OpentraceStatusCode {
  OPENTRACE_OK = 0,
  OPENTRACE_ERR_INVALID_HANDLE = 1,
  OPENTRACE_ERR_INVALID_ARG = 2,
  OPENTRACE_ERR_ABI_MISMATCH = 3,
  OPENTRACE_ERR_INVALID_CONFIG = 4,
  OPENTRACE_ERR_ENGINE_BUSY = 5,
  OPENTRACE_ERR_ALLOCATION_FAILED = 6,
  OPENTRACE_ERR_WORKER_CREATION_FAILED = 7,
  OPENTRACE_ERR_VALIDATION_FAILED = 8,
  OPENTRACE_ERR_CANCELLED = 9,
  OPENTRACE_ERR_INTERRUPTED = 10,
  OPENTRACE_ERR_PLATFORM_UNAVAILABLE = 11,
  OPENTRACE_ERR_INTERNAL = 12,
} OpentraceStatusCode;

typedef enum OpentraceEngineState {
  OPENTRACE_STATE_IDLE = 0,
  OPENTRACE_STATE_PREPARING = 1,
  OPENTRACE_STATE_WARM_UP = 2,
  OPENTRACE_STATE_RUNNING = 3,
  OPENTRACE_STATE_VALIDATING = 4,
  OPENTRACE_STATE_COMPLETED = 5,
  OPENTRACE_STATE_CANCEL_REQUESTED = 6,
  OPENTRACE_STATE_CANCELLED = 7,
  OPENTRACE_STATE_INTERRUPTED = 8,
  OPENTRACE_STATE_FAILED = 9,
} OpentraceEngineState;

typedef enum OpentraceMode {
  OPENTRACE_MODE_QUICK = 0,
  OPENTRACE_MODE_STANDARD = 1,
  OPENTRACE_MODE_STRESS = 2,
} OpentraceMode;

typedef enum OpentraceWorkloadKind {
  OPENTRACE_WORKLOAD_SIEVE = 0,
  OPENTRACE_WORKLOAD_MATRIX_FP64 = 1,
  OPENTRACE_WORKLOAD_SHA256 = 2,
} OpentraceWorkloadKind;

typedef enum OpentraceCoreScope {
  OPENTRACE_SCOPE_SINGLE_CORE = 0,
  OPENTRACE_SCOPE_MULTI_CORE = 1,
} OpentraceCoreScope;

typedef struct OpentraceEngineCapabilities {
  uint32_t abi_version;
  uint32_t logical_processors;
  uint32_t supports_quick;
  uint32_t supports_standard;
  uint32_t supports_stress;
  uint32_t max_stress_duration_seconds;
} OpentraceEngineCapabilities;

typedef struct OpentraceSystemSnapshot {
  uint32_t logical_processors;
  uint64_t total_ram_bytes;
  char os_name[64];
  char os_version[64];
  char cpu_model[128];
  char thermal_status[32];
} OpentraceSystemSnapshot;

typedef struct OpentraceBenchmarkConfig {
  uint32_t struct_size;
  uint32_t abi_version;
  int32_t mode;
  int32_t stress_workload;
  int32_t stress_scope;
  uint32_t stress_duration_seconds;
  uint32_t multi_core_worker_override;
} OpentraceBenchmarkConfig;

typedef struct OpentraceBenchmarkStatus {
  int32_t state;
  int32_t error_code;
  double progress_fraction;
  uint32_t active_workers;
  uint32_t is_running;
  char message[128];
} OpentraceBenchmarkStatus;

typedef struct OpentraceRunResult {
  int32_t workload;
  int32_t core_scope;
  uint32_t worker_count;
  uint32_t valid;
  uint64_t elapsed_ns;
  uint64_t total_operations;
  double throughput_value;
  double secondary_throughput_value;
  char throughput_unit[32];
  char secondary_unit[32];
  char digest_or_checksum[128];
} OpentraceRunResult;

typedef struct OpentracePhaseSummary {
  int32_t workload;
  int32_t core_scope;
  uint32_t worker_count;
  uint32_t valid_run_count;
  uint32_t official_median_published;
  double median_throughput;
  double min_throughput;
  double max_throughput;
  double mean_throughput;
  double cv_percent;
  double median_secondary_throughput;
  char throughput_unit[32];
  char secondary_unit[32];
  uint32_t run_count;
  const OpentraceRunResult* runs;
} OpentracePhaseSummary;

typedef struct OpentraceStressSample {
  uint32_t interval_index;
  uint64_t elapsed_ns;
  double throughput_value;
  uint64_t operations_in_interval;
  char throughput_unit[32];
} OpentraceStressSample;

typedef struct OpentraceBenchmarkResult {
  uint32_t abi_version;
  int32_t mode;
  int32_t final_state;
  int32_t error_code;
  uint32_t complete;
  uint32_t logical_processors;
  uint32_t multi_core_workers;
  uint64_t total_elapsed_ns;
  double estimated_duration_seconds;
  char profile_id[64];
  char profile_version[32];
  char mode_label[64];
  char error_message[256];
  uint32_t warning_count;
  const char* const* warnings;
  uint32_t phase_count;
  const OpentracePhaseSummary* phases;
  uint32_t stress_sample_count;
  const OpentraceStressSample* stress_samples;
} OpentraceBenchmarkResult;

OPENTRACE_API uint32_t opentrace_engine_abi_version(void);

OPENTRACE_API OpentraceEngineHandle* opentrace_engine_create(void);

OPENTRACE_API void opentrace_engine_destroy(OpentraceEngineHandle* handle);

OPENTRACE_API int32_t opentrace_engine_get_capabilities(
    OpentraceEngineHandle* handle,
    OpentraceEngineCapabilities* out_caps);

OPENTRACE_API int32_t opentrace_engine_get_system_snapshot(
    OpentraceEngineHandle* handle,
    OpentraceSystemSnapshot* out_snapshot);

OPENTRACE_API int32_t opentrace_engine_validate_config(
    OpentraceEngineHandle* handle,
    const OpentraceBenchmarkConfig* config,
    char* error_buf,
    size_t error_buf_size);

OPENTRACE_API int32_t opentrace_engine_start(
    OpentraceEngineHandle* handle,
    const OpentraceBenchmarkConfig* config);

OPENTRACE_API int32_t opentrace_engine_get_status(
    OpentraceEngineHandle* handle,
    OpentraceBenchmarkStatus* out_status);

OPENTRACE_API int32_t opentrace_engine_get_result(
    OpentraceEngineHandle* handle,
    OpentraceBenchmarkResult** out_result);

OPENTRACE_API void opentrace_engine_release_result(
    OpentraceBenchmarkResult* result);

OPENTRACE_API int32_t opentrace_engine_cancel(OpentraceEngineHandle* handle);

OPENTRACE_API int32_t opentrace_engine_interrupt(OpentraceEngineHandle* handle);

#ifdef __cplusplus
}
#endif

#endif  // OPENTRACE_C_API_H

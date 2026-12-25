#include "ffi/opentrace_c_api.h"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <memory>
#include <mutex>
#include <new>
#include <string>
#include <thread>
#include <vector>

#include "benchmark/scheduler.hpp"
#include "benchmark/worker_manager.hpp"

struct OpentraceEngineHandle {
  opentrace::BenchmarkScheduler scheduler;
  std::mutex lifecycle_mutex;
  std::mutex result_mutex;
  std::thread worker_thread;
  std::atomic<bool> thread_active{false};
  bool has_result = false;
  opentrace::SuiteBenchmarkReport last_report;
};

namespace {

template <std::size_t N>
void copy_cstr(char (&dest)[N], const std::string& src) noexcept {
  std::memset(dest, 0, N);
  if (N == 0) {
    return;
  }
  const std::size_t count = std::min(N - 1, src.size());
  if (count > 0) {
    std::memcpy(dest, src.data(), count);
  }
}

void copy_cstr_buf(char* dest, std::size_t dest_size, const std::string& src) noexcept {
  if (dest == nullptr || dest_size == 0) {
    return;
  }
  std::memset(dest, 0, dest_size);
  const std::size_t count = std::min(dest_size - 1, src.size());
  if (count > 0) {
    std::memcpy(dest, src.data(), count);
  }
}

int32_t map_error_code(opentrace::ErrorCode code) noexcept {
  switch (code) {
    case opentrace::ErrorCode::None:
      return OPENTRACE_OK;
    case opentrace::ErrorCode::InvalidConfig:
      return OPENTRACE_ERR_INVALID_CONFIG;
    case opentrace::ErrorCode::EngineBusy:
      return OPENTRACE_ERR_ENGINE_BUSY;
    case opentrace::ErrorCode::AllocationFailed:
      return OPENTRACE_ERR_ALLOCATION_FAILED;
    case opentrace::ErrorCode::WorkerCreationFailed:
      return OPENTRACE_ERR_WORKER_CREATION_FAILED;
    case opentrace::ErrorCode::ValidationFailed:
      return OPENTRACE_ERR_VALIDATION_FAILED;
    case opentrace::ErrorCode::AbiMismatch:
      return OPENTRACE_ERR_ABI_MISMATCH;
    case opentrace::ErrorCode::PlatformUnavailable:
      return OPENTRACE_ERR_PLATFORM_UNAVAILABLE;
    case opentrace::ErrorCode::LifecycleInterrupted:
      return OPENTRACE_ERR_INTERRUPTED;
    case opentrace::ErrorCode::StorageFailure:
    case opentrace::ErrorCode::UnexpectedException:
      return OPENTRACE_ERR_INTERNAL;
  }
  return OPENTRACE_ERR_INTERNAL;
}

int32_t map_engine_state(opentrace::EngineState s) noexcept {
  return static_cast<int32_t>(s);
}

bool to_suite_config(const OpentraceBenchmarkConfig* cfg,
                     opentrace::SuiteConfig& out,
                     int32_t& err_out,
                     std::string& msg_out) {
  if (cfg == nullptr) {
    err_out = OPENTRACE_ERR_INVALID_ARG;
    msg_out = "Config pointer must not be null.";
    return false;
  }
  if (cfg->abi_version != OPENTRACE_C_ABI_VERSION ||
      cfg->struct_size != sizeof(OpentraceBenchmarkConfig)) {
    err_out = OPENTRACE_ERR_ABI_MISMATCH;
    msg_out = "BenchmarkConfig ABI version or struct_size mismatch.";
    return false;
  }
  if (cfg->mode < OPENTRACE_MODE_QUICK || cfg->mode > OPENTRACE_MODE_STRESS) {
    err_out = OPENTRACE_ERR_INVALID_CONFIG;
    msg_out = "Invalid benchmark mode.";
    return false;
  }
  if (cfg->stress_workload < OPENTRACE_WORKLOAD_SIEVE ||
      cfg->stress_workload > OPENTRACE_WORKLOAD_SHA256) {
    err_out = OPENTRACE_ERR_INVALID_CONFIG;
    msg_out = "Invalid stress workload kind.";
    return false;
  }
  if (cfg->stress_scope < OPENTRACE_SCOPE_SINGLE_CORE ||
      cfg->stress_scope > OPENTRACE_SCOPE_MULTI_CORE) {
    err_out = OPENTRACE_ERR_INVALID_CONFIG;
    msg_out = "Invalid stress core scope.";
    return false;
  }

  out.mode = static_cast<opentrace::BenchmarkMode>(cfg->mode);
  out.stress_workload =
      static_cast<opentrace::WorkloadKind>(cfg->stress_workload);
  out.stress_scope = static_cast<opentrace::CoreScope>(cfg->stress_scope);
  out.stress_duration_seconds = cfg->stress_duration_seconds;
  out.multi_core_worker_override = cfg->multi_core_worker_override;

  const auto code = opentrace::BenchmarkScheduler::validate_suite_config(
      out, msg_out);
  if (code != opentrace::ErrorCode::None) {
    err_out = map_error_code(code);
    return false;
  }
  err_out = OPENTRACE_OK;
  return true;
}

struct OwnedResultStorage {
  std::vector<OpentracePhaseSummary> phases;
  std::vector<std::vector<OpentraceRunResult>> runs_per_phase;
  std::vector<OpentraceStressSample> stress_samples;
  std::vector<std::string> warning_strings;
  std::vector<const char*> warning_ptrs;
};

struct OwnedResultBox {
  OpentraceBenchmarkResult result{};
  OwnedResultStorage* storage = nullptr;
};

}  // namespace

extern "C" {

uint32_t opentrace_engine_abi_version(void) {
  return OPENTRACE_C_ABI_VERSION;
}

OpentraceEngineHandle* opentrace_engine_create(void) {
  try {
    return new (std::nothrow) OpentraceEngineHandle();
  } catch (...) {
    return nullptr;
  }
}

void opentrace_engine_destroy(OpentraceEngineHandle* handle) {
  if (handle == nullptr) {
    return;
  }
  try {
    handle->scheduler.request_cancel();
    std::thread to_join;
    {
      std::lock_guard<std::mutex> lock(handle->lifecycle_mutex);
      if (handle->worker_thread.joinable()) {
        to_join = std::move(handle->worker_thread);
      }
    }
    if (to_join.joinable()) {
      to_join.join();
    }
    delete handle;
  } catch (...) {
  }
}

int32_t opentrace_engine_get_capabilities(
    OpentraceEngineHandle* handle,
    OpentraceEngineCapabilities* out_caps) {
  if (handle == nullptr) {
    return OPENTRACE_ERR_INVALID_HANDLE;
  }
  if (out_caps == nullptr) {
    return OPENTRACE_ERR_INVALID_ARG;
  }
  try {
    out_caps->abi_version = OPENTRACE_C_ABI_VERSION;
    out_caps->logical_processors =
        opentrace::WorkerManager::logical_processor_count();
    out_caps->supports_quick = 1U;
    out_caps->supports_standard = 1U;
    out_caps->supports_stress = 1U;
    out_caps->max_stress_duration_seconds = 900U;
    return OPENTRACE_OK;
  } catch (...) {
    return OPENTRACE_ERR_INTERNAL;
  }
}

int32_t opentrace_engine_get_system_snapshot(
    OpentraceEngineHandle* handle,
    OpentraceSystemSnapshot* out_snapshot) {
  if (handle == nullptr) {
    return OPENTRACE_ERR_INVALID_HANDLE;
  }
  if (out_snapshot == nullptr) {
    return OPENTRACE_ERR_INVALID_ARG;
  }
  try {
    std::memset(out_snapshot, 0, sizeof(*out_snapshot));
    out_snapshot->logical_processors =
        opentrace::WorkerManager::logical_processor_count();
    out_snapshot->total_ram_bytes = 0;
    copy_cstr(out_snapshot->os_name, "Unavailable");
    copy_cstr(out_snapshot->os_version, "Unavailable");
    copy_cstr(out_snapshot->cpu_model, "Unavailable");
    copy_cstr(out_snapshot->thermal_status, "Unavailable");
    return OPENTRACE_OK;
  } catch (...) {
    return OPENTRACE_ERR_INTERNAL;
  }
}

int32_t opentrace_engine_validate_config(
    OpentraceEngineHandle* handle,
    const OpentraceBenchmarkConfig* config,
    char* error_buf,
    size_t error_buf_size) {
  if (handle == nullptr) {
    return OPENTRACE_ERR_INVALID_HANDLE;
  }
  try {
    opentrace::SuiteConfig suite_cfg;
    int32_t err_code = OPENTRACE_OK;
    std::string msg;
    if (!to_suite_config(config, suite_cfg, err_code, msg)) {
      copy_cstr_buf(error_buf, error_buf_size, msg);
      return err_code;
    }
    copy_cstr_buf(error_buf, error_buf_size, "");
    return OPENTRACE_OK;
  } catch (...) {
    copy_cstr_buf(error_buf, error_buf_size,
                  "Unexpected native exception during config validation.");
    return OPENTRACE_ERR_INTERNAL;
  }
}

int32_t opentrace_engine_start(OpentraceEngineHandle* handle,
                               const OpentraceBenchmarkConfig* config) {
  if (handle == nullptr) {
    return OPENTRACE_ERR_INVALID_HANDLE;
  }
  try {
    opentrace::SuiteConfig suite_cfg;
    int32_t err_code = OPENTRACE_OK;
    std::string msg;
    if (!to_suite_config(config, suite_cfg, err_code, msg)) {
      return err_code;
    }

    std::lock_guard<std::mutex> lock(handle->lifecycle_mutex);
    if (handle->thread_active.load(std::memory_order_acquire) ||
        handle->scheduler.is_running()) {
      return OPENTRACE_ERR_ENGINE_BUSY;
    }
    if (handle->worker_thread.joinable()) {
      handle->worker_thread.join();
    }
    {
      std::lock_guard<std::mutex> res_lock(handle->result_mutex);
      handle->has_result = false;
    }
    handle->thread_active.store(true, std::memory_order_release);
    handle->worker_thread = std::thread([handle, suite_cfg]() {
      try {
        auto report = handle->scheduler.run_suite(suite_cfg);
        std::lock_guard<std::mutex> res_lock(handle->result_mutex);
        handle->last_report = std::move(report);
        handle->has_result = true;
      } catch (...) {
        std::lock_guard<std::mutex> res_lock(handle->result_mutex);
        handle->last_report = opentrace::SuiteBenchmarkReport{};
        handle->last_report.final_state = opentrace::EngineState::Failed;
        handle->last_report.error_code =
            opentrace::ErrorCode::UnexpectedException;
        handle->last_report.error_message =
            "Unexpected native exception in background thread.";
        handle->has_result = true;
      }
      handle->thread_active.store(false, std::memory_order_release);
    });
    return OPENTRACE_OK;
  } catch (const std::bad_alloc&) {
    handle->thread_active.store(false, std::memory_order_release);
    return OPENTRACE_ERR_ALLOCATION_FAILED;
  } catch (...) {
    handle->thread_active.store(false, std::memory_order_release);
    return OPENTRACE_ERR_WORKER_CREATION_FAILED;
  }
}

int32_t opentrace_engine_get_status(OpentraceEngineHandle* handle,
                                    OpentraceBenchmarkStatus* out_status) {
  if (handle == nullptr) {
    return OPENTRACE_ERR_INVALID_HANDLE;
  }
  if (out_status == nullptr) {
    return OPENTRACE_ERR_INVALID_ARG;
  }
  try {
    const auto snap = handle->scheduler.status();
    std::memset(out_status, 0, sizeof(*out_status));
    out_status->state = map_engine_state(snap.state);
    out_status->error_code = map_error_code(snap.error_code);
    out_status->progress_fraction = snap.progress_fraction;
    out_status->active_workers = snap.active_workers;
    out_status->is_running =
        (handle->thread_active.load(std::memory_order_acquire) ||
         handle->scheduler.is_running())
            ? 1U
            : 0U;
    copy_cstr(out_status->message, snap.message);
    return OPENTRACE_OK;
  } catch (...) {
    return OPENTRACE_ERR_INTERNAL;
  }
}

int32_t opentrace_engine_get_result(OpentraceEngineHandle* handle,
                                    OpentraceBenchmarkResult** out_result) {
  if (handle == nullptr) {
    return OPENTRACE_ERR_INVALID_HANDLE;
  }
  if (out_result == nullptr) {
    return OPENTRACE_ERR_INVALID_ARG;
  }
  *out_result = nullptr;
  try {
    std::lock_guard<std::mutex> lock(handle->lifecycle_mutex);
    if (handle->thread_active.load(std::memory_order_acquire) ||
        handle->scheduler.is_running()) {
      return OPENTRACE_ERR_ENGINE_BUSY;
    }
    if (handle->worker_thread.joinable()) {
      handle->worker_thread.join();
    }
    std::lock_guard<std::mutex> res_lock(handle->result_mutex);
    if (!handle->has_result) {
      return OPENTRACE_ERR_INVALID_ARG;
    }

    const auto& src = handle->last_report;
    auto* box = new (std::nothrow) OwnedResultBox();
    auto* storage = new (std::nothrow) OwnedResultStorage();
    if (box == nullptr || storage == nullptr) {
      delete box;
      delete storage;
      return OPENTRACE_ERR_ALLOCATION_FAILED;
    }
    box->storage = storage;

    box->result.abi_version = OPENTRACE_C_ABI_VERSION;
    box->result.mode = static_cast<int32_t>(src.mode);
    box->result.final_state = static_cast<int32_t>(src.final_state);
    box->result.error_code = map_error_code(src.error_code);
    box->result.complete = src.complete ? 1U : 0U;
    box->result.logical_processors = src.logical_processors;
    box->result.multi_core_workers = src.multi_core_workers;
    box->result.total_elapsed_ns = src.total_elapsed_ns;
    box->result.estimated_duration_seconds = src.estimated_duration_seconds;
    copy_cstr(box->result.profile_id, src.mobile_profile.profile_id);
    copy_cstr(box->result.profile_version,
              src.mobile_profile.profile_version);
    copy_cstr(box->result.mode_label, src.mode_label);
    copy_cstr(box->result.error_message, src.error_message);

    storage->warning_strings = src.warnings;
    storage->warning_ptrs.reserve(storage->warning_strings.size());
    for (const auto& w : storage->warning_strings) {
      storage->warning_ptrs.push_back(w.c_str());
    }
    box->result.warning_count =
        static_cast<uint32_t>(storage->warning_ptrs.size());
    box->result.warnings = storage->warning_ptrs.empty()
                               ? nullptr
                               : storage->warning_ptrs.data();

    storage->phases.resize(src.phase_summaries.size());
    storage->runs_per_phase.resize(src.phase_summaries.size());
    for (std::size_t p = 0; p < src.phase_summaries.size(); ++p) {
      const auto& ps = src.phase_summaries[p];
      auto& dst_p = storage->phases[p];
      std::memset(&dst_p, 0, sizeof(dst_p));
      dst_p.workload = static_cast<int32_t>(ps.workload);
      dst_p.core_scope = static_cast<int32_t>(ps.core_scope);
      dst_p.worker_count = ps.worker_count;
      dst_p.valid_run_count = ps.valid_run_count;
      dst_p.official_median_published = ps.official_median_published ? 1U : 0U;
      dst_p.median_throughput = ps.median_throughput;
      dst_p.min_throughput = ps.min_throughput;
      dst_p.max_throughput = ps.max_throughput;
      dst_p.mean_throughput = ps.mean_throughput;
      dst_p.cv_percent = ps.cv_percent;
      dst_p.median_secondary_throughput = ps.median_secondary_throughput;
      copy_cstr(dst_p.throughput_unit, ps.throughput_unit);
      copy_cstr(dst_p.secondary_unit, ps.secondary_unit);

      auto& dst_runs = storage->runs_per_phase[p];
      dst_runs.resize(ps.runs.size());
      for (std::size_t r = 0; r < ps.runs.size(); ++r) {
        const auto& sr = ps.runs[r];
        auto& dr = dst_runs[r];
        std::memset(&dr, 0, sizeof(dr));
        dr.workload = static_cast<int32_t>(sr.workload);
        dr.core_scope = static_cast<int32_t>(sr.core_scope);
        dr.worker_count = sr.worker_count;
        dr.valid = sr.valid ? 1U : 0U;
        dr.elapsed_ns = sr.elapsed_ns;
        dr.total_operations = sr.total_operations;
        dr.throughput_value = sr.throughput_value;
        copy_cstr(dr.throughput_unit, sr.throughput_unit);
        copy_cstr(dr.digest_or_checksum, sr.digest_or_checksum);
      }
      dst_p.run_count = static_cast<uint32_t>(dst_runs.size());
      dst_p.runs = dst_runs.empty() ? nullptr : dst_runs.data();
    }
    box->result.phase_count =
        static_cast<uint32_t>(storage->phases.size());
    box->result.phases =
        storage->phases.empty() ? nullptr : storage->phases.data();

    storage->stress_samples.resize(src.stress_samples.size());
    for (std::size_t i = 0; i < src.stress_samples.size(); ++i) {
      const auto& ss = src.stress_samples[i];
      auto& ds = storage->stress_samples[i];
      std::memset(&ds, 0, sizeof(ds));
      ds.interval_index = ss.interval_index;
      ds.elapsed_ns = ss.elapsed_ns;
      ds.throughput_value = ss.throughput_value;
      ds.operations_in_interval = ss.operations_in_interval;
      copy_cstr(ds.throughput_unit, ss.throughput_unit);
    }
    box->result.stress_sample_count =
        static_cast<uint32_t>(storage->stress_samples.size());
    box->result.stress_samples = storage->stress_samples.empty()
                                     ? nullptr
                                     : storage->stress_samples.data();

    *out_result = &box->result;
    return OPENTRACE_OK;
  } catch (const std::bad_alloc&) {
    return OPENTRACE_ERR_ALLOCATION_FAILED;
  } catch (...) {
    return OPENTRACE_ERR_INTERNAL;
  }
}

void opentrace_engine_release_result(OpentraceBenchmarkResult* result) {
  if (result == nullptr) {
    return;
  }
  try {
    auto* box = reinterpret_cast<OwnedResultBox*>(result);
    delete box->storage;
    delete box;
  } catch (...) {
  }
}

int32_t opentrace_engine_cancel(OpentraceEngineHandle* handle) {
  if (handle == nullptr) {
    return OPENTRACE_ERR_INVALID_HANDLE;
  }
  try {
    handle->scheduler.request_cancel();
    return OPENTRACE_OK;
  } catch (...) {
    return OPENTRACE_ERR_INTERNAL;
  }
}

int32_t opentrace_engine_interrupt(OpentraceEngineHandle* handle) {
  if (handle == nullptr) {
    return OPENTRACE_ERR_INVALID_HANDLE;
  }
  try {
    handle->scheduler.request_interrupt();
    return OPENTRACE_OK;
  } catch (...) {
    return OPENTRACE_ERR_INTERNAL;
  }
}

}  // extern "C"

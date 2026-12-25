#include "ffi/opentrace_c_api.h"

#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>

int main() {
  assert(opentrace_engine_abi_version() == OPENTRACE_C_ABI_VERSION);

  // Null handle checks.
  OpentraceEngineCapabilities caps{};
  assert(opentrace_engine_get_capabilities(nullptr, &caps) ==
         OPENTRACE_ERR_INVALID_HANDLE);
  assert(opentrace_engine_cancel(nullptr) == OPENTRACE_ERR_INVALID_HANDLE);

  OpentraceEngineHandle* handle = opentrace_engine_create();
  assert(handle != nullptr);

  assert(opentrace_engine_get_capabilities(handle, &caps) == OPENTRACE_OK);
  assert(caps.abi_version == OPENTRACE_C_ABI_VERSION);
  assert(caps.logical_processors >= 1U);
  assert(caps.max_stress_duration_seconds == 900U);

  OpentraceSystemSnapshot snap{};
  assert(opentrace_engine_get_system_snapshot(handle, &snap) == OPENTRACE_OK);
  assert(snap.logical_processors >= 1U);

  // ABI mismatch check.
  OpentraceBenchmarkConfig bad_cfg{};
  bad_cfg.struct_size = sizeof(OpentraceBenchmarkConfig);
  bad_cfg.abi_version = 999U;
  char err_buf[128] = {0};
  assert(opentrace_engine_validate_config(handle, &bad_cfg, err_buf,
                                          sizeof(err_buf)) ==
         OPENTRACE_ERR_ABI_MISMATCH);

  // Valid Stress config (2s) -> start -> poll -> cancel -> get_result -> release.
  OpentraceBenchmarkConfig cfg{};
  cfg.struct_size = sizeof(OpentraceBenchmarkConfig);
  cfg.abi_version = OPENTRACE_C_ABI_VERSION;
  cfg.mode = OPENTRACE_MODE_STRESS;
  cfg.stress_workload = OPENTRACE_WORKLOAD_SHA256;
  cfg.stress_scope = OPENTRACE_SCOPE_MULTI_CORE;
  cfg.stress_duration_seconds = 5U;
  cfg.multi_core_worker_override = 2U;

  assert(opentrace_engine_validate_config(handle, &cfg, err_buf,
                                          sizeof(err_buf)) == OPENTRACE_OK);
  assert(opentrace_engine_start(handle, &cfg) == OPENTRACE_OK);

  // Starting while running must return ENGINE_BUSY.
  assert(opentrace_engine_start(handle, &cfg) == OPENTRACE_ERR_ENGINE_BUSY);

  std::this_thread::sleep_for(std::chrono::milliseconds(150));
  OpentraceBenchmarkStatus status{};
  assert(opentrace_engine_get_status(handle, &status) == OPENTRACE_OK);

  assert(opentrace_engine_cancel(handle) == OPENTRACE_OK);

  // Poll until finished.
  for (int i = 0; i < 100; ++i) {
    assert(opentrace_engine_get_status(handle, &status) == OPENTRACE_OK);
    if (status.is_running == 0U) {
      break;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
  }
  assert(status.is_running == 0U);

  OpentraceBenchmarkResult* result = nullptr;
  assert(opentrace_engine_get_result(handle, &result) == OPENTRACE_OK);
  assert(result != nullptr);
  assert(result->abi_version == OPENTRACE_C_ABI_VERSION);
  assert(result->final_state == OPENTRACE_STATE_CANCELLED);
  assert(result->complete == 0U);
  assert(result->warning_count >= 1U);

  opentrace_engine_release_result(result);
  opentrace_engine_destroy(handle);

  std::cout << "opentrace_c_api_tests: all tests passed\n";
  return 0;
}

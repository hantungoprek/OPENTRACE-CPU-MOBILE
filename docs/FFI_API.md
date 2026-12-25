# Stable C ABI and FFI Reference

Header: [opentrace_c_api.h](file:///Users/hantungoprek/PROJECT%20APP%20PLUS%20AI/OPENTRACE%20CPU%20MOBILE%20AI/native/include/ffi/opentrace_c_api.h)  
ABI Version: `OPENTRACE_C_ABI_VERSION = 1`

## Rules
- All exported symbols use `extern "C"` linkage and `OPENTRACE_API` visibility.
- Fixed-width integers (`int32_t`, `uint32_t`, `uint64_t`) and `double` only.
- No C++ STL types, templates, or exceptions cross the ABI boundary.
- `OpentraceBenchmarkConfig` includes `struct_size` and `abi_version` for mismatch detection (`OPENTRACE_ERR_ABI_MISMATCH`).

## Functions

| Function | Description |
|---|---|
| `opentrace_engine_abi_version()` | Returns `OPENTRACE_C_ABI_VERSION` (`1`). |
| `opentrace_engine_create()` | Allocates and returns an opaque `OpentraceEngineHandle*`. |
| `opentrace_engine_destroy(handle)` | Cooperatively cancels, joins background worker thread, and frees the handle. |
| `opentrace_engine_get_capabilities(handle, out_caps)` | Returns ABI version, logical processor count, supported modes, and max stress duration (`900 s`). |
| `opentrace_engine_get_system_snapshot(handle, out_snapshot)` | Returns native fallback snapshot (`Unavailable` for OS-level fields supplied by platform adapters). |
| `opentrace_engine_validate_config(handle, config, error_buf, error_buf_size)` | Validates config ABI, mode, workload, scope, and stress bounds. |
| `opentrace_engine_start(handle, config)` | Starts benchmark asynchronously on a managed background `std::thread`. Returns `OPENTRACE_ERR_ENGINE_BUSY` if already running. |
| `opentrace_engine_get_status(handle, out_status)` | Thread-safe polling snapshot (`state`, `error_code`, `progress_fraction`, `active_workers`, `is_running`, `message`). |
| `opentrace_engine_get_result(handle, out_result)` | Allocates an owned `OpentraceBenchmarkResult*` once execution finishes. |
| `opentrace_engine_release_result(result)` | Releases memory allocated by `opentrace_engine_get_result`. |
| `opentrace_engine_cancel(handle)` | Requests cooperative cancellation. |
| `opentrace_engine_interrupt(handle)` | Requests lifecycle interruption (takes precedence over cancellation). |

## Dart Bindings
- Low-level bindings: `app/lib/platform/ffi/opentrace_bindings.dart`
- High-level wrapper: `app/lib/platform/ffi/ffi_benchmark_engine.dart`
- Shared library names:
  - Android / Linux: `libopentrace_ffi.so`
  - macOS: `libopentrace_ffi.dylib`
  - iOS: `DynamicLibrary.process()` (future Phase 9)

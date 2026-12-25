# Architecture

OPENTRACE CPU Mobile separates measurement logic, platform integration, and user interface into three independent layers:

```text
Flutter UI (Dart)
    |
    v
AppState / BenchmarkRepository (Dart)
    |
    v
Dart FFI (app/lib/platform/ffi/)
    |
    v
Stable C ABI (native/include/ffi/opentrace_c_api.h)
    |
    v
C++20 Benchmark Engine (native/src/)
    |-- BenchmarkScheduler (Quick / Standard / Stress)
    |-- Workload: Sieve of Eratosthenes
    |-- Workload: Matrix Multiplication FP64
    |-- Workload: Portable SHA-256
    |-- WorkerManager (synchronized start gate, RAII join)
    |-- MonotonicTimer (std::chrono::steady_clock)
    |-- CancellationToken (cooperative cancel / interrupt)
    |
    +--- PlatformService (Dart MethodChannel abstraction)
             |-- Android adapter (Kotlin in MainActivity.kt)
             +-- iOS adapter (deferred, Phase 9)
```

## Module Boundaries

- **C++20 Engine (`native/`)**: Owns workloads, deterministic inputs, warm-up, monotonic timing, worker lifecycle, scheduling, validation, raw metrics, and error states. Zero Flutter or Android NDK dependencies.
- **Stable C ABI (`native/include/ffi/opentrace_c_api.h`)**: Opaque handle `OpentraceEngineHandle`, fixed-width types, explicit error codes, explicit `opentrace_engine_release_result`, and zero C++ exceptions crossing the boundary.
- **Flutter Shell (`app/lib/`)**: Owns navigation, configuration, 250ms polling of engine status, displaying raw metrics without modification, local JSON/CSV persistence, export, theme switching, and lifecycle interruption forwarding.
- **Android Platform Adapter (`app/android/.../MainActivity.kt`)**: Provides `getSystemSnapshot` (OS/API version, device model, architecture, CPU/SoC model, logical processors, RAM, API 29+ thermal status with `Unavailable` fallback) and `setKeepScreenOn`.

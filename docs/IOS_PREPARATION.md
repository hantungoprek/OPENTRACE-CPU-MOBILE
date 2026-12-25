# iOS Preparation Notes (Deferred: Phase 9)

iOS full implementation is **out of scope** for the Android-first v1.0 handoff, but architectural boundaries are prepared:

- Planned Bundle ID: `com.andrajeff.cpubenchmark`
- Planned minimum deployment target: iOS `15.0`
- Core C++20 engine (`native/`) has **zero** Android/JNI dependencies and uses standard C++20 only.
- Dart FFI wrapper (`app/lib/platform/ffi/ffi_benchmark_engine.dart`) already uses `DynamicLibrary.process()` for `Platform.isIOS`.
- Platform abstraction (`PlatformService` in `app/lib/platform/platform_service.dart`) decouples UI from Android `MethodChannel` specifics.

## Current Environment Limitation
- Host toolchain has Xcode `14.3.1` (below Flutter's recommended Xcode 15+) and CocoaPods is not installed.
- Status: **BLOCKED** (iOS build not attempted or claimed).

## Required Work for Phase 9
1. Implement Swift `PlatformService` channel (`com.andrajeff.cpubenchmark/platform`) for `getSystemSnapshot` (including `ProcessInfo.processInfo.thermalState`) and `setKeepScreenOn` (`isIdleTimerDisabled`).
2. Compile/link `native/` C++20 sources as a static framework or Xcode target exporting C ABI symbols.
3. Verify iOS build, signing, and physical iOS device behavior on a machine with Xcode 15+ and CocoaPods.

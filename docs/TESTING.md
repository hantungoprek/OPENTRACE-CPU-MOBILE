# Testing and Verification Status

## Commands

Run native C++20 unit, workload, scheduler, and C ABI tests:

```bash
./scripts/run_native_tests.sh
```

Run Flutter static analysis and unit/FFI/platform/widget tests:

```bash
cd app && flutter analyze && flutter test
```

Build Android debug APK:

```bash
./scripts/build_android.sh
```

## Latest Verified Results (2026-12-25)

| Suite / Check | Status | Actual Output Summary |
|---|---|---|
| `foundation_tests` (CTest) | VERIFIED | Passed (`0.03s`) |
| `engine_foundation_tests` (CTest) | VERIFIED | Passed (`0.05s`) |
| `workload_tests` (CTest) | VERIFIED | Passed (`0.66s`) |
| `scheduler_tests` (CTest) | VERIFIED | Passed (`9.31s`) |
| `c_api_tests` (CTest) | VERIFIED | Passed (`0.28s`) |
| `flutter analyze` | VERIFIED | `No issues found!` |
| `flutter test` (`widget_test`, `ffi_bindings_test`, `platform_service_test`, `app_shell_test`) | VERIFIED | `6/6 All tests passed!` |
| Android debug APK (`assembleDebug`, JDK 21) | VERIFIED | `BUILD SUCCESSFUL in 8m 49s`; `app-debug.apk` `154M` with `libopentrace_ffi.so` for 4 ABIs |
| Android release APK / signing | NOT TESTED | Out of Phase 7 scope |
| Physical Android device testing | NOT TESTED | Deferred to fork / device owner |
| iOS build | BLOCKED | Xcode `14.3.1` < 15, CocoaPods missing |

# OPENTRACE CPU Mobile

Offline Android-first CPU benchmark application powered by an independent **C++20 benchmark engine** connected to a **Flutter application shell** via a stable **C ABI / Dart FFI** boundary.

- **Android application ID / namespace:** `com.andrajeff.cpubenchmark` (`minSdk 29`)
- **iOS bundle ID (deferred, Phase 9):** `com.andrajeff.cpubenchmark` (`iOS 15+`)
- **Mobile profile:** `opentrace_mobile_v1` (`1.0.0`)
- **Metrics policy:** **Raw metrics only.** No aggregate score is computed.
- **Privacy:** Runs strictly offline and locally. Zero cloud, login, telemetry, or broad storage permissions.

## Verified Toolchain

- macOS `13.7.8` (`darwin-x64`)
- Flutter `3.32.8` (channel stable, Dart `3.8.1`)
- CMake `4.4.2` (native host) and `3.22.1` (Android SDK)
- Apple Clang `14.0.3` (C++20)
- OpenJDK `21.0.11` (`jbr-21.0.11`)
- Android SDK `36.0.0`, NDK `28.2.13676358`, `cmdline-tools` `10.0`

## Quick Start Commands

```bash
# Run native C++20 unit, workload, scheduler, and C ABI tests
./scripts/run_native_tests.sh

# Run Flutter static analysis and unit/FFI/platform/widget tests
cd app && flutter analyze && flutter test

# Build Android debug APK (uses JDK 21 for Gradle 8.12)
./scripts/build_android.sh
```

## Documentation

- [Implementation Plan](OPENTRACE_CPU_Mobile_Implementation_Plan.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Benchmark Methodology](docs/BENCHMARK_METHODOLOGY.md)
- [FFI / C ABI API](docs/FFI_API.md)
- [Report Schema](docs/REPORT_SCHEMA.md)
- [Android Build Guide](docs/BUILD_ANDROID.md)
- [iOS Preparation Notes](docs/IOS_PREPARATION.md)
- [Testing & Verification Status](docs/TESTING.md)
- [Current Status](CURRENT_STATUS.md)
- [Session Summary](SESSION_SUMMARY.md)

## Known Limitations

- **Physical Android device testing:** `NOT TESTED` (no physical device testing performed in this environment).
- **Android release build / signing:** `NOT TESTED` (debug APK build is verified).
- **iOS build:** `BLOCKED` (Xcode `14.3.1` < 15 and CocoaPods unavailable; deferred to Phase 9).
- **JDK 25 / Gradle 8.12 note:** Android Studio `2026.2` bundles JDK `25.0.4.1`, which is incompatible with Gradle `8.12`; use `./scripts/build_android.sh` or set `JAVA_HOME` / `org.gradle.java.home` to JDK `21.0.11`.
- **x86 target notice:** Flutter warns that Android `x86` target support will be removed in a future stable release

## Handoff & License

This initial repository contains the completed Android-first foundation (Phases 0 through 8) ready for downstream forks to extend UI/UX, run physical device testing, and optionally activate Phase 9 (iOS).  
**License:** Not yet selected by the project owner. Please add a `LICENSE` file before public distribution.

## Catatan Pengembangan

100 persen dibuat pakai AI, tidak 100 persen sempurna, banyak revisinya ini.

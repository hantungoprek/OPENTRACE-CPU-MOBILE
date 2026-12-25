# Android Build Guide

## Targets
- `applicationId` / `namespace`: `com.andrajeff.cpubenchmark`
- `minSdk`: `29` (Android 10)
- Native library: `libopentrace_ffi.so` built via Android NDK `28.2.13676358` + CMake `3.22.1`
- ABIs packaged and verified in debug APK: `arm64-v8a`, `armeabi-v7a`, `x86`, `x86_64`

## Verified Build Environment
- macOS `13.7.8` (`darwin-x64`)
- Flutter `3.32.8` (Dart `3.8.1`)
- Android SDK `36.0.0`, NDK `28.2.13676358`, CMake `3.22.1`, `cmdline-tools` `10.0`
- OpenJDK `21.0.11` (`jbr-21.0.11`)

## JDK 21 Note (Gradle 8.12)
Android Studio `2026.2` bundles JDK `25.0.4.1`, which fails with Gradle `8.12`. When building from the CLI on this machine, point both `JAVA_HOME` and `-Dorg.gradle.java.home` to JDK `21.0.11`:

```bash
./scripts/build_android.sh
```

Or run Gradle directly:

```bash
cd app/android
ANDROID_HOME=/Users/hantungoprek/Library/Android/sdk \
JAVA_HOME=/Users/hantungoprek/Library/Java/JavaVirtualMachines/jbr-21.0.11/Contents/Home \
./gradlew -Dorg.gradle.java.home=/Users/hantungoprek/Library/Java/JavaVirtualMachines/jbr-21.0.11/Contents/Home assembleDebug
```

Output APK: `app/build/app/outputs/flutter-apk/app-debug.apk`.

## Permissions
`app/android/app/src/main/AndroidManifest.xml` declares zero `<uses-permission>` entries (no root, no broad storage, no network/cloud permissions).

## Not Tested
- Android release build (`assembleRelease` / signing config)
- Physical Android device installation and benchmark run

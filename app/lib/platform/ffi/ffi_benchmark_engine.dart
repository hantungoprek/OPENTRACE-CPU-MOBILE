import 'dart:convert';
import 'dart:ffi';
import 'dart:io';

import 'package:ffi/ffi.dart';

import 'opentrace_bindings.dart';

enum BenchmarkMode { quick, standard, stress }

enum WorkloadKind { sieve, matrixFp64, sha256 }

enum CoreScope { singleCore, multiCore }

enum EngineState {
  idle,
  preparing,
  warmUp,
  running,
  validating,
  completed,
  cancelRequested,
  cancelled,
  interrupted,
  failed,
}

class EngineCapabilities {
  const EngineCapabilities({
    required this.abiVersion,
    required this.logicalProcessors,
    required this.supportsQuick,
    required this.supportsStandard,
    required this.supportsStress,
    required this.maxStressDurationSeconds,
  });

  final int abiVersion;
  final int logicalProcessors;
  final bool supportsQuick;
  final bool supportsStandard;
  final bool supportsStress;
  final int maxStressDurationSeconds;
}

class SystemSnapshot {
  const SystemSnapshot({
    required this.logicalProcessors,
    required this.totalRamBytes,
    required this.osName,
    required this.osVersion,
    required this.cpuModel,
    required this.thermalStatus,
  });

  final int logicalProcessors;
  final int totalRamBytes;
  final String osName;
  final String osVersion;
  final String cpuModel;
  final String thermalStatus;
}

class BenchmarkConfig {
  const BenchmarkConfig({
    required this.mode,
    this.stressWorkload = WorkloadKind.matrixFp64,
    this.stressScope = CoreScope.multiCore,
    this.stressDurationSeconds = 900,
    this.multiCoreWorkerOverride = 0,
  });

  final BenchmarkMode mode;
  final WorkloadKind stressWorkload;
  final CoreScope stressScope;
  final int stressDurationSeconds;
  final int multiCoreWorkerOverride;
}

class BenchmarkStatus {
  const BenchmarkStatus({
    required this.state,
    required this.errorCode,
    required this.progressFraction,
    required this.activeWorkers,
    required this.isRunning,
    required this.message,
  });

  final EngineState state;
  final int errorCode;
  final double progressFraction;
  final int activeWorkers;
  final bool isRunning;
  final String message;
}

class RunResult {
  const RunResult({
    required this.workload,
    required this.coreScope,
    required this.workerCount,
    required this.valid,
    required this.elapsedNs,
    required this.totalOperations,
    required this.throughputValue,
    required this.secondaryThroughputValue,
    required this.throughputUnit,
    required this.secondaryUnit,
    required this.digestOrChecksum,
  });

  final WorkloadKind workload;
  final CoreScope coreScope;
  final int workerCount;
  final bool valid;
  final int elapsedNs;
  final int totalOperations;
  final double throughputValue;
  final double secondaryThroughputValue;
  final String throughputUnit;
  final String secondaryUnit;
  final String digestOrChecksum;
}

class PhaseSummary {
  const PhaseSummary({
    required this.workload,
    required this.coreScope,
    required this.workerCount,
    required this.validRunCount,
    required this.officialMedianPublished,
    required this.medianThroughput,
    required this.minThroughput,
    required this.maxThroughput,
    required this.meanThroughput,
    required this.cvPercent,
    required this.medianSecondaryThroughput,
    required this.throughputUnit,
    required this.secondaryUnit,
    required this.runs,
  });

  final WorkloadKind workload;
  final CoreScope coreScope;
  final int workerCount;
  final int validRunCount;
  final bool officialMedianPublished;
  final double medianThroughput;
  final double minThroughput;
  final double maxThroughput;
  final double meanThroughput;
  final double cvPercent;
  final double medianSecondaryThroughput;
  final String throughputUnit;
  final String secondaryUnit;
  final List<RunResult> runs;
}

class StressSample {
  const StressSample({
    required this.intervalIndex,
    required this.elapsedNs,
    required this.throughputValue,
    required this.operationsInInterval,
    required this.throughputUnit,
  });

  final int intervalIndex;
  final int elapsedNs;
  final double throughputValue;
  final int operationsInInterval;
  final String throughputUnit;
}

class BenchmarkResult {
  const BenchmarkResult({
    required this.abiVersion,
    required this.mode,
    required this.finalState,
    required this.errorCode,
    required this.complete,
    required this.logicalProcessors,
    required this.multiCoreWorkers,
    required this.totalElapsedNs,
    required this.estimatedDurationSeconds,
    required this.profileId,
    required this.profileVersion,
    required this.modeLabel,
    required this.errorMessage,
    required this.warnings,
    required this.phases,
    required this.stressSamples,
  });

  final int abiVersion;
  final BenchmarkMode mode;
  final EngineState finalState;
  final int errorCode;
  final bool complete;
  final int logicalProcessors;
  final int multiCoreWorkers;
  final int totalElapsedNs;
  final double estimatedDurationSeconds;
  final String profileId;
  final String profileVersion;
  final String modeLabel;
  final String errorMessage;
  final List<String> warnings;
  final List<PhaseSummary> phases;
  final List<StressSample> stressSamples;
}

class FfiEngineException implements Exception {
  FfiEngineException(this.statusCode, this.message);

  final int statusCode;
  final String message;

  @override
  String toString() => 'FfiEngineException(code=$statusCode, message=$message)';
}

/// High-level Dart FFI wrapper around the native C++20 engine C ABI.
class FfiBenchmarkEngine {
  FfiBenchmarkEngine(DynamicLibrary library)
      : _bindings = OpentraceBindings(library) {
    final version = _bindings.abiVersion();
    if (version != opentraceCAbiVersion) {
      throw FfiEngineException(
        3,
        'Native C ABI mismatch: expected $opentraceCAbiVersion, got $version',
      );
    }
    _handle = _bindings.create();
    if (_handle == nullptr) {
      throw FfiEngineException(6, 'Failed to allocate native engine handle.');
    }
  }

  static DynamicLibrary openDefaultLibrary() {
    if (Platform.isAndroid || Platform.isLinux) {
      return DynamicLibrary.open('libopentrace_ffi.so');
    }
    if (Platform.isMacOS) {
      return DynamicLibrary.open('libopentrace_ffi.dylib');
    }
    if (Platform.isIOS) {
      return DynamicLibrary.process();
    }
    if (Platform.isWindows) {
      return DynamicLibrary.open('opentrace_ffi.dll');
    }
    throw UnsupportedError('Unsupported platform for FFI.');
  }

  final OpentraceBindings _bindings;
  late Pointer<OpentraceEngineHandle> _handle;
  bool _disposed = false;

  void _ensureOpen() {
    if (_disposed) {
      throw StateError('FfiBenchmarkEngine has already been disposed.');
    }
  }

  int get abiVersion => _bindings.abiVersion();

  EngineCapabilities getCapabilities() {
    _ensureOpen();
    final ptr = calloc<OpentraceEngineCapabilitiesNative>();
    try {
      final code = _bindings.getCapabilities(_handle, ptr);
      if (code != 0) {
        throw FfiEngineException(code, 'Failed to read engine capabilities.');
      }
      final ref = ptr.ref;
      return EngineCapabilities(
        abiVersion: ref.abiVersion,
        logicalProcessors: ref.logicalProcessors,
        supportsQuick: ref.supportsQuick != 0,
        supportsStandard: ref.supportsStandard != 0,
        supportsStress: ref.supportsStress != 0,
        maxStressDurationSeconds: ref.maxStressDurationSeconds,
      );
    } finally {
      calloc.free(ptr);
    }
  }

  SystemSnapshot getSystemSnapshot() {
    _ensureOpen();
    final ptr = calloc<OpentraceSystemSnapshotNative>();
    try {
      final code = _bindings.getSystemSnapshot(_handle, ptr);
      if (code != 0) {
        throw FfiEngineException(code, 'Failed to read system snapshot.');
      }
      final ref = ptr.ref;
      return SystemSnapshot(
        logicalProcessors: ref.logicalProcessors,
        totalRamBytes: ref.totalRamBytes,
        osName: _decodeFixedArray(ref.osName, 64),
        osVersion: _decodeFixedArray(ref.osVersion, 64),
        cpuModel: _decodeFixedArray(ref.cpuModel, 128),
        thermalStatus: _decodeFixedArray(ref.thermalStatus, 32),
      );
    } finally {
      calloc.free(ptr);
    }
  }

  String? validateConfig(BenchmarkConfig config) {
    _ensureOpen();
    final cfgPtr = _allocConfig(config);
    final errBuf = calloc<Uint8>(256);
    try {
      final code = _bindings.validateConfig(
        _handle,
        cfgPtr,
        errBuf.cast<Utf8>(),
        256,
      );
      if (code == 0) {
        return null;
      }
      return errBuf.cast<Utf8>().toDartString();
    } finally {
      calloc.free(cfgPtr);
      calloc.free(errBuf);
    }
  }

  void start(BenchmarkConfig config) {
    _ensureOpen();
    final cfgPtr = _allocConfig(config);
    try {
      final code = _bindings.start(_handle, cfgPtr);
      if (code != 0) {
        throw FfiEngineException(code, 'Failed to start benchmark.');
      }
    } finally {
      calloc.free(cfgPtr);
    }
  }

  BenchmarkStatus getStatus() {
    _ensureOpen();
    final ptr = calloc<OpentraceBenchmarkStatusNative>();
    try {
      final code = _bindings.getStatus(_handle, ptr);
      if (code != 0) {
        throw FfiEngineException(code, 'Failed to read benchmark status.');
      }
      final ref = ptr.ref;
      return BenchmarkStatus(
        state: _mapState(ref.state),
        errorCode: ref.errorCode,
        progressFraction: ref.progressFraction,
        activeWorkers: ref.activeWorkers,
        isRunning: ref.isRunning != 0,
        message: _decodeFixedArray(ref.message, 128),
      );
    } finally {
      calloc.free(ptr);
    }
  }

  BenchmarkResult getResult() {
    _ensureOpen();
    final outPtr = calloc<Pointer<OpentraceBenchmarkResultNative>>();
    try {
      final code = _bindings.getResult(_handle, outPtr);
      if (code != 0) {
        throw FfiEngineException(code, 'Failed to retrieve benchmark result.');
      }
      final resPtr = outPtr.value;
      if (resPtr == nullptr) {
        throw FfiEngineException(12, 'Native engine returned null result.');
      }
      try {
        return _mapResult(resPtr.ref);
      } finally {
        _bindings.releaseResult(resPtr);
      }
    } finally {
      calloc.free(outPtr);
    }
  }

  void cancel() {
    _ensureOpen();
    final code = _bindings.cancel(_handle);
    if (code != 0) {
      throw FfiEngineException(code, 'Failed to cancel benchmark.');
    }
  }

  void interrupt() {
    _ensureOpen();
    final code = _bindings.interrupt(_handle);
    if (code != 0) {
      throw FfiEngineException(code, 'Failed to interrupt benchmark.');
    }
  }

  void dispose() {
    if (_disposed) {
      return;
    }
    _disposed = true;
    _bindings.destroy(_handle);
    _handle = nullptr;
  }

  Pointer<OpentraceBenchmarkConfigNative> _allocConfig(BenchmarkConfig config) {
    final ptr = calloc<OpentraceBenchmarkConfigNative>();
    ptr.ref
      ..structSize = sizeOf<OpentraceBenchmarkConfigNative>()
      ..abiVersion = opentraceCAbiVersion
      ..mode = config.mode.index
      ..stressWorkload = config.stressWorkload.index
      ..stressScope = config.stressScope.index
      ..stressDurationSeconds = config.stressDurationSeconds
      ..multiCoreWorkerOverride = config.multiCoreWorkerOverride;
    return ptr;
  }

  BenchmarkResult _mapResult(OpentraceBenchmarkResultNative ref) {
    final warnings = <String>[];
    for (var i = 0; i < ref.warningCount; i++) {
      final wPtr = ref.warnings[i];
      if (wPtr != nullptr) {
        warnings.add(wPtr.toDartString());
      }
    }

    final phases = <PhaseSummary>[];
    for (var p = 0; p < ref.phaseCount; p++) {
      final ps = ref.phases[p];
      final runs = <RunResult>[];
      for (var r = 0; r < ps.runCount; r++) {
        final rr = ps.runs[r];
        runs.add(
          RunResult(
            workload: WorkloadKind.values[rr.workload],
            coreScope: CoreScope.values[rr.coreScope],
            workerCount: rr.workerCount,
            valid: rr.valid != 0,
            elapsedNs: rr.elapsedNs,
            totalOperations: rr.totalOperations,
            throughputValue: rr.throughputValue,
            secondaryThroughputValue: rr.secondaryThroughputValue,
            throughputUnit: _decodeFixedArray(rr.throughputUnit, 32),
            secondaryUnit: _decodeFixedArray(rr.secondaryUnit, 32),
            digestOrChecksum: _decodeFixedArray(rr.digestOrChecksum, 128),
          ),
        );
      }
      phases.add(
        PhaseSummary(
          workload: WorkloadKind.values[ps.workload],
          coreScope: CoreScope.values[ps.coreScope],
          workerCount: ps.workerCount,
          validRunCount: ps.validRunCount,
          officialMedianPublished: ps.officialMedianPublished != 0,
          medianThroughput: ps.medianThroughput,
          minThroughput: ps.minThroughput,
          maxThroughput: ps.maxThroughput,
          meanThroughput: ps.meanThroughput,
          cvPercent: ps.cvPercent,
          medianSecondaryThroughput: ps.medianSecondaryThroughput,
          throughputUnit: _decodeFixedArray(ps.throughputUnit, 32),
          secondaryUnit: _decodeFixedArray(ps.secondaryUnit, 32),
          runs: runs,
        ),
      );
    }

    final stressSamples = <StressSample>[];
    for (var i = 0; i < ref.stressSampleCount; i++) {
      final ss = ref.stressSamples[i];
      stressSamples.add(
        StressSample(
          intervalIndex: ss.intervalIndex,
          elapsedNs: ss.elapsedNs,
          throughputValue: ss.throughputValue,
          operationsInInterval: ss.operationsInInterval,
          throughputUnit: _decodeFixedArray(ss.throughputUnit, 32),
        ),
      );
    }

    return BenchmarkResult(
      abiVersion: ref.abiVersion,
      mode: BenchmarkMode.values[ref.mode],
      finalState: _mapState(ref.finalState),
      errorCode: ref.errorCode,
      complete: ref.complete != 0,
      logicalProcessors: ref.logicalProcessors,
      multiCoreWorkers: ref.multiCoreWorkers,
      totalElapsedNs: ref.totalElapsedNs,
      estimatedDurationSeconds: ref.estimatedDurationSeconds,
      profileId: _decodeFixedArray(ref.profileId, 64),
      profileVersion: _decodeFixedArray(ref.profileVersion, 32),
      modeLabel: _decodeFixedArray(ref.modeLabel, 64),
      errorMessage: _decodeFixedArray(ref.errorMessage, 256),
      warnings: warnings,
      phases: phases,
      stressSamples: stressSamples,
    );
  }

  static EngineState _mapState(int raw) {
    if (raw >= 0 && raw < EngineState.values.length) {
      return EngineState.values[raw];
    }
    return EngineState.failed;
  }

  static String _decodeFixedArray(Array<Uint8> arr, int maxLen) {
    final bytes = <int>[];
    for (var i = 0; i < maxLen; i++) {
      final b = arr[i];
      if (b == 0) {
        break;
      }
      bytes.add(b);
    }
    return utf8.decode(bytes, allowMalformed: true);
  }
}

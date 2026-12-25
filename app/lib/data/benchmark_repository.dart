import '../platform/ffi/ffi_benchmark_engine.dart';
import '../platform/ffi/opentrace_bindings.dart';

abstract class BenchmarkRepository {
  bool get isMock;
  int get abiVersion;
  String? get unavailableReason;
  bool get isAvailable;

  EngineCapabilities getCapabilities();
  String? validateConfig(BenchmarkConfig config);
  void start(BenchmarkConfig config);
  BenchmarkStatus getStatus();
  BenchmarkResult getResult();
  void cancel();
  void interrupt();
  void dispose();
}

/// Real repository backed by the native C++20 engine over Dart FFI.
class FfiBenchmarkRepository implements BenchmarkRepository {
  FfiBenchmarkRepository._(this._engine, this.unavailableReason);

  factory FfiBenchmarkRepository.tryCreate() {
    try {
      final lib = FfiBenchmarkEngine.openDefaultLibrary();
      final engine = FfiBenchmarkEngine(lib);
      return FfiBenchmarkRepository._(engine, null);
    } catch (e) {
      return FfiBenchmarkRepository._(
        null,
        'Native benchmark engine unavailable: $e',
      );
    }
  }

  final FfiBenchmarkEngine? _engine;

  @override
  final String? unavailableReason;

  @override
  bool get isMock => false;

  @override
  bool get isAvailable => _engine != null;

  @override
  int get abiVersion => _engine?.abiVersion ?? opentraceCAbiVersion;

  void _ensureAvailable() {
    if (_engine == null) {
      throw StateError(unavailableReason ?? 'Native engine unavailable.');
    }
  }

  @override
  EngineCapabilities getCapabilities() {
    _ensureAvailable();
    return _engine!.getCapabilities();
  }

  @override
  String? validateConfig(BenchmarkConfig config) {
    _ensureAvailable();
    return _engine!.validateConfig(config);
  }

  @override
  void start(BenchmarkConfig config) {
    _ensureAvailable();
    _engine!.start(config);
  }

  @override
  BenchmarkStatus getStatus() {
    _ensureAvailable();
    return _engine!.getStatus();
  }

  @override
  BenchmarkResult getResult() {
    _ensureAvailable();
    return _engine!.getResult();
  }

  @override
  void cancel() {
    _engine?.cancel();
  }

  @override
  void interrupt() {
    _engine?.interrupt();
  }

  @override
  void dispose() {
    _engine?.dispose();
  }
}

/// Deterministic mock repository used exclusively for UI tests and previews.
/// Results produced here are always flagged with `isMock = true`.
class MockBenchmarkRepository implements BenchmarkRepository {
  MockBenchmarkRepository({this.logicalProcessors = 4});

  final int logicalProcessors;
  bool _running = false;
  bool _cancelled = false;
  bool _interrupted = false;
  int _pollCount = 0;
  BenchmarkConfig? _activeConfig;

  @override
  bool get isMock => true;

  @override
  bool get isAvailable => true;

  @override
  int get abiVersion => opentraceCAbiVersion;

  @override
  String? get unavailableReason => null;

  @override
  EngineCapabilities getCapabilities() {
    return EngineCapabilities(
      abiVersion: opentraceCAbiVersion,
      logicalProcessors: logicalProcessors,
      supportsQuick: true,
      supportsStandard: true,
      supportsStress: true,
      maxStressDurationSeconds: 900,
    );
  }

  @override
  String? validateConfig(BenchmarkConfig config) {
    if (config.mode == BenchmarkMode.stress &&
        (config.stressDurationSeconds < 1 ||
            config.stressDurationSeconds > 900)) {
      return 'Stress duration must be between 1 and 900 seconds.';
    }
    return null;
  }

  @override
  void start(BenchmarkConfig config) {
    _activeConfig = config;
    _running = true;
    _cancelled = false;
    _interrupted = false;
    _pollCount = 0;
  }

  @override
  BenchmarkStatus getStatus() {
    if (!_running) {
      return BenchmarkStatus(
        state: _interrupted
            ? EngineState.interrupted
            : (_cancelled ? EngineState.cancelled : EngineState.completed),
        errorCode: _interrupted ? 10 : 0,
        progressFraction: _cancelled || _interrupted ? 0.0 : 1.0,
        activeWorkers: 0,
        isRunning: false,
        message: 'Mock run finished',
      );
    }
    _pollCount += 1;
    if (_cancelled || _interrupted || _pollCount >= 2) {
      _running = false;
      return BenchmarkStatus(
        state: _interrupted
            ? EngineState.interrupted
            : (_cancelled ? EngineState.cancelled : EngineState.completed),
        errorCode: _interrupted ? 10 : 0,
        progressFraction: _cancelled || _interrupted ? 0.0 : 1.0,
        activeWorkers: 0,
        isRunning: false,
        message: 'Mock run finished',
      );
    }
    return BenchmarkStatus(
      state: EngineState.running,
      errorCode: 0,
      progressFraction: 0.5,
      activeWorkers: logicalProcessors,
      isRunning: true,
      message: 'Mock benchmark running',
    );
  }

  @override
  BenchmarkResult getResult() {
    final cfg = _activeConfig ?? const BenchmarkConfig(mode: BenchmarkMode.quick);
    final stopped = _cancelled || _interrupted;
    return BenchmarkResult(
      abiVersion: opentraceCAbiVersion,
      mode: cfg.mode,
      finalState: _interrupted
          ? EngineState.interrupted
          : (_cancelled ? EngineState.cancelled : EngineState.completed),
      errorCode: _interrupted ? 10 : 0,
      complete: !stopped,
      logicalProcessors: logicalProcessors,
      multiCoreWorkers: logicalProcessors,
      totalElapsedNs: 1000000000,
      estimatedDurationSeconds: cfg.mode == BenchmarkMode.standard ? 540 : 60,
      profileId: 'opentrace_mobile_v1',
      profileVersion: '1.0.0',
      modeLabel: cfg.mode == BenchmarkMode.standard
          ? 'Standard / Official'
          : (cfg.mode == BenchmarkMode.stress
              ? 'Stress / Informational'
              : 'Quick / Informational'),
      errorMessage: '',
      warnings: const ['MOCK DATA: Not generated by native C++20 engine.'],
      phases: stopped
          ? const []
          : [
              const PhaseSummary(
                workload: WorkloadKind.sieve,
                coreScope: CoreScope.singleCore,
                workerCount: 1,
                validRunCount: 1,
                officialMedianPublished: false,
                medianThroughput: 0,
                minThroughput: 1.0,
                maxThroughput: 1.0,
                meanThroughput: 1.0,
                cvPercent: 0,
                medianSecondaryThroughput: 0,
                throughputUnit: 'iterations/s',
                secondaryUnit: '',
                runs: [
                  RunResult(
                    workload: WorkloadKind.sieve,
                    coreScope: CoreScope.singleCore,
                    workerCount: 1,
                    valid: true,
                    elapsedNs: 1000000000,
                    totalOperations: 1,
                    throughputValue: 1.0,
                    secondaryThroughputValue: 0,
                    throughputUnit: 'iterations/s',
                    secondaryUnit: '',
                    digestOrChecksum: 'primes=3001134',
                  ),
                ],
              ),
            ],
      stressSamples: const [],
    );
  }

  @override
  void cancel() {
    _cancelled = true;
    _running = false;
  }

  @override
  void interrupt() {
    _interrupted = true;
    _running = false;
  }

  @override
  void dispose() {}
}

import 'dart:async';
import 'dart:io';

import 'package:flutter/material.dart';

import '../core/models/benchmark_report.dart';
import '../platform/ffi/ffi_benchmark_engine.dart';
import '../platform/platform_service.dart';
import '../data/benchmark_repository.dart';
import '../data/report_repository.dart';

class AppState extends ChangeNotifier {
  AppState({
    required this.benchmarkRepository,
    required this.platformService,
    required this.reportRepository,
  });

  final BenchmarkRepository benchmarkRepository;
  final PlatformService platformService;
  final ReportRepository reportRepository;

  ThemeMode _themeMode = ThemeMode.dark;
  ThemeMode get themeMode => _themeMode;

  PlatformSystemSnapshot _snapshot = PlatformSystemSnapshot.unavailable();
  PlatformSystemSnapshot get snapshot => _snapshot;
  bool _snapshotLoading = false;
  bool get snapshotLoading => _snapshotLoading;
  String? _snapshotError;
  String? get snapshotError => _snapshotError;

  List<BenchmarkReport> _history = [];
  List<BenchmarkReport> get history => List.unmodifiable(_history);
  bool _historyLoading = false;
  bool get historyLoading => _historyLoading;
  String? _historyError;
  String? get historyError => _historyError;

  BenchmarkConfig _config = const BenchmarkConfig(mode: BenchmarkMode.quick);
  BenchmarkConfig get config => _config;

  BenchmarkStatus _status = const BenchmarkStatus(
    state: EngineState.idle,
    errorCode: 0,
    progressFraction: 0.0,
    activeWorkers: 0,
    isRunning: false,
    message: 'Idle',
  );
  BenchmarkStatus get status => _status;

  BenchmarkReport? _latestReport;
  BenchmarkReport? get latestReport => _latestReport;
  String? _runError;
  String? get runError => _runError;

  Timer? _pollTimer;
  void Function(BenchmarkReport report)? _onCompleted;
  bool _disposed = false;

  int get logicalProcessors {
    if (benchmarkRepository.isAvailable) {
      return benchmarkRepository.getCapabilities().logicalProcessors;
    }
    return _snapshot.logicalProcessors > 0 ? _snapshot.logicalProcessors : 0;
  }

  Future<void> initialize() async {
    await Future.wait([refreshSnapshot(), loadHistory()]);
  }

  void setThemeMode(ThemeMode mode) {
    _themeMode = mode;
    notifyListeners();
  }

  void updateConfig(BenchmarkConfig newConfig) {
    _config = newConfig;
    notifyListeners();
  }

  double estimateDurationSeconds(BenchmarkConfig cfg) {
    switch (cfg.mode) {
      case BenchmarkMode.quick:
        return 72.0; // ~2s warm-up * 6 + 10s * 6
      case BenchmarkMode.standard:
        return 468.0; // ~3s warm-up * 6 + 15s*9 + 30s*9 + breaks/cooldowns
      case BenchmarkMode.stress:
        return cfg.stressDurationSeconds.toDouble() + 2.0;
    }
  }

  Future<void> refreshSnapshot() async {
    _snapshotLoading = true;
    _snapshotError = null;
    notifyListeners();
    try {
      _snapshot = await platformService.getSystemSnapshot();
    } catch (e) {
      _snapshotError = 'Unable to read device information: $e';
      _snapshot = PlatformSystemSnapshot.unavailable();
    } finally {
      _snapshotLoading = false;
      if (!_disposed) {
        notifyListeners();
      }
    }
  }

  Future<void> loadHistory() async {
    _historyLoading = true;
    _historyError = null;
    notifyListeners();
    try {
      _history = await reportRepository.loadReports();
      if (_history.isNotEmpty && _latestReport == null) {
        _latestReport = _history.first;
      }
    } catch (e) {
      _historyError = 'Unable to load local history: $e';
    } finally {
      _historyLoading = false;
      if (!_disposed) {
        notifyListeners();
      }
    }
  }

  Future<bool> startBenchmark(
    BenchmarkConfig cfg, {
    void Function(BenchmarkReport report)? onCompleted,
  }) async {
    _runError = null;
    if (!benchmarkRepository.isAvailable) {
      _runError = benchmarkRepository.unavailableReason ??
          'Native benchmark engine is unavailable.';
      notifyListeners();
      return false;
    }
    final validationError = benchmarkRepository.validateConfig(cfg);
    if (validationError != null) {
      _runError = validationError;
      notifyListeners();
      return false;
    }

    _config = cfg;
    _onCompleted = onCompleted;
    try {
      await platformService.setKeepScreenOn(true);
      benchmarkRepository.start(cfg);
      _status = benchmarkRepository.getStatus();
      notifyListeners();
      _startPolling();
      return true;
    } catch (e) {
      await platformService.setKeepScreenOn(false);
      _runError = 'Failed to start benchmark: $e';
      notifyListeners();
      return false;
    }
  }

  void _startPolling() {
    _pollTimer?.cancel();
    _pollTimer = Timer.periodic(
      const Duration(milliseconds: 250),
      (_) => _pollOnce(),
    );
  }

  Future<void> _pollOnce() async {
    if (_disposed) {
      return;
    }
    try {
      _status = benchmarkRepository.getStatus();
      if (!_status.isRunning) {
        _pollTimer?.cancel();
        await platformService.setKeepScreenOn(false);
        final result = benchmarkRepository.getResult();
        final reportId =
            'r_${DateTime.now().toUtc().millisecondsSinceEpoch}';
        final report = BenchmarkReport.fromEngineResult(
          reportId: reportId,
          result: result,
          snapshot: _snapshot,
          isMock: benchmarkRepository.isMock,
        );
        _latestReport = report;
        // Mock results are never persisted into real history automatically.
        if (!report.isMock) {
          await reportRepository.saveReport(report);
          await loadHistory();
        }
        final callback = _onCompleted;
        _onCompleted = null;
        notifyListeners();
        callback?.call(report);
        return;
      }
      notifyListeners();
    } catch (e) {
      _pollTimer?.cancel();
      await platformService.setKeepScreenOn(false);
      _runError = 'Benchmark polling error: $e';
      notifyListeners();
    }
  }

  void cancelBenchmark() {
    benchmarkRepository.cancel();
    notifyListeners();
  }

  void interruptBenchmark() {
    if (_status.isRunning) {
      benchmarkRepository.interrupt();
      notifyListeners();
    }
  }

  Future<void> deleteReport(String reportId) async {
    await reportRepository.deleteReport(reportId);
    if (_latestReport?.reportId == reportId) {
      _latestReport = null;
    }
    await loadHistory();
  }

  Future<void> clearHistory() async {
    await reportRepository.clearAll();
    _latestReport = null;
    await loadHistory();
  }

  Future<File> exportReportJson(BenchmarkReport report, Directory dir) {
    return reportRepository.exportJson(report, dir);
  }

  Future<File> exportReportCsv(BenchmarkReport report, Directory dir) {
    return reportRepository.exportCsv(report, dir);
  }

  @override
  void dispose() {
    _disposed = true;
    _pollTimer?.cancel();
    benchmarkRepository.dispose();
    super.dispose();
  }
}

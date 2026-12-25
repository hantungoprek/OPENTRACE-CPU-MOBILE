import 'dart:convert';
import 'dart:io';

import 'package:cpubenchmark/app/app_state.dart';
import 'package:cpubenchmark/core/models/benchmark_report.dart';
import 'package:cpubenchmark/data/benchmark_repository.dart';
import 'package:cpubenchmark/data/report_repository.dart';
import 'package:cpubenchmark/main.dart';
import 'package:cpubenchmark/platform/ffi/ffi_benchmark_engine.dart';
import 'package:cpubenchmark/platform/platform_service.dart';
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';

class _FakePlatformService implements PlatformService {
  @override
  Future<PlatformSystemSnapshot> getSystemSnapshot() async {
    return const PlatformSystemSnapshot(
      osName: 'Android',
      osVersion: 'Android 14 (API 34)',
      deviceModel: 'Test Device',
      architecture: 'arm64-v8a',
      cpuModel: 'TestSoC',
      logicalProcessors: 4,
      totalRamBytes: 4 * 1024 * 1024 * 1024,
      thermalStatus: 'none',
      thermalSeverity: 0,
    );
  }

  @override
  Future<void> setKeepScreenOn(bool enabled) async {}
}

class _InMemoryReportRepository implements ReportRepository {
  final List<BenchmarkReport> _items = [];

  @override
  Future<void> clearAll() async => _items.clear();

  @override
  Future<void> deleteReport(String reportId) async =>
      _items.removeWhere((e) => e.reportId == reportId);

  @override
  Future<File> exportCsv(BenchmarkReport report, Directory targetDir) async {
    throw UnimplementedError();
  }

  @override
  Future<File> exportJson(BenchmarkReport report, Directory targetDir) async {
    throw UnimplementedError();
  }

  @override
  Future<List<BenchmarkReport>> loadReports() async => List.of(_items);

  @override
  Future<void> saveReport(BenchmarkReport report) async => _items.add(report);
}

void main() {
  test('LocalReportRepository saves, loads, exports JSON/CSV, and deletes', () async {
    final tempDir = await Directory.systemTemp.createTemp('opentrace_repo_');
    final exportDir = await Directory.systemTemp.createTemp('opentrace_exp_');
    addTearDown(() async {
      if (await tempDir.exists()) await tempDir.delete(recursive: true);
      if (await exportDir.exists()) await exportDir.delete(recursive: true);
    });

    final repo = LocalReportRepository(storageDir: tempDir);
    final mockRepo = MockBenchmarkRepository(logicalProcessors: 4);
    mockRepo.start(const BenchmarkConfig(mode: BenchmarkMode.quick));
    mockRepo.getStatus();
    mockRepo.getStatus();
    final res = mockRepo.getResult();

    final report = BenchmarkReport.fromEngineResult(
      reportId: 'test_001',
      result: res,
      snapshot: PlatformSystemSnapshot.unavailable(logicalProcessors: 4),
      isMock: true,
    );

    await repo.saveReport(report);
    final loaded = await repo.loadReports();
    expect(loaded.length, 1);
    expect(loaded.first.reportId, 'test_001');
    expect(loaded.first.isMock, isTrue);

    final jsonFile = await repo.exportJson(report, exportDir);
    expect(await jsonFile.exists(), isTrue);
    final decoded = jsonDecode(await jsonFile.readAsString()) as Map<String, dynamic>;
    expect(decoded.containsKey('aggregate_score'), isFalse);

    final csvFile = await repo.exportCsv(report, exportDir);
    expect(await csvFile.exists(), isTrue);
    final csvText = await csvFile.readAsString();
    expect(csvText.contains('sieve'), isTrue);
    expect(csvText.contains('aggregate_score'), isFalse);

    await repo.deleteReport('test_001');
    expect(await repo.loadReports(), isEmpty);
  });

  testWidgets('Mock flow navigates Dashboard -> Configure -> Running -> Results', (
    WidgetTester tester,
  ) async {
    tester.view.physicalSize = const Size(360, 800);
    tester.view.devicePixelRatio = 1.0;
    addTearDown(tester.view.resetPhysicalSize);
    addTearDown(tester.view.resetDevicePixelRatio);

    final state = AppState(
      benchmarkRepository: MockBenchmarkRepository(logicalProcessors: 4),
      platformService: _FakePlatformService(),
      reportRepository: _InMemoryReportRepository(),
    );

    await tester.pumpWidget(OpenTraceApp(appState: state));
    await tester.pumpAndSettle();

    expect(find.textContaining('[MOCK MODE]'), findsOneWidget);

    await tester.tap(find.text('Configure'));
    await tester.pumpAndSettle();
    expect(find.text('Benchmark Mode'), findsOneWidget);

    await tester.tap(find.text('Start Quick Test'));
    await tester.pump();
    await tester.pump(const Duration(milliseconds: 50));
    expect(find.text('Benchmark Running'), findsOneWidget);

    // Advance past 250ms poll tick until mock finishes.
    await tester.pump(const Duration(milliseconds: 300));
    await tester.pumpAndSettle();

    expect(find.text('Benchmark Results'), findsOneWidget);
    expect(find.textContaining('[MOCK DATA]'), findsOneWidget);
    expect(find.text('Export JSON'), findsOneWidget);
    expect(find.text('Export CSV'), findsOneWidget);

    // Return to Settings -> About.
    await tester.pageBack();
    await tester.pumpAndSettle();
    await tester.tap(find.text('Settings'));
    await tester.pumpAndSettle();
    await tester.tap(find.text('About OPENTRACE CPU Mobile'));
    await tester.pumpAndSettle();
    expect(find.text('Methodology and Privacy'), findsOneWidget);

    state.dispose();
  });
}

import 'dart:io';

import 'package:cpubenchmark/app/app_state.dart';
import 'package:cpubenchmark/core/models/benchmark_report.dart';
import 'package:cpubenchmark/data/benchmark_repository.dart';
import 'package:cpubenchmark/data/report_repository.dart';
import 'package:cpubenchmark/main.dart';
import 'package:cpubenchmark/platform/platform_service.dart';
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';

class _FakePlatformService implements PlatformService {
  @override
  Future<PlatformSystemSnapshot> getSystemSnapshot() async {
    return PlatformSystemSnapshot.unavailable(logicalProcessors: 4);
  }

  @override
  Future<void> setKeepScreenOn(bool enabled) async {}
}

class _InMemoryReportRepository implements ReportRepository {
  @override
  Future<void> clearAll() async {}

  @override
  Future<void> deleteReport(String reportId) async {}

  @override
  Future<File> exportCsv(BenchmarkReport report, Directory targetDir) async {
    throw UnimplementedError();
  }

  @override
  Future<File> exportJson(BenchmarkReport report, Directory targetDir) async {
    throw UnimplementedError();
  }

  @override
  Future<List<BenchmarkReport>> loadReports() async => const [];

  @override
  Future<void> saveReport(BenchmarkReport report) async {}
}

void main() {
  testWidgets('Shell renders navigation destinations and opens Settings', (
    WidgetTester tester,
  ) async {
    final state = AppState(
      benchmarkRepository: MockBenchmarkRepository(logicalProcessors: 4),
      platformService: _FakePlatformService(),
      reportRepository: _InMemoryReportRepository(),
    );

    await tester.pumpWidget(OpenTraceApp(appState: state));
    await tester.pumpAndSettle();

    expect(find.text('OPENTRACE CPU Mobile'), findsOneWidget);
    expect(find.text('Start Quick Test'), findsOneWidget);
    expect(find.byType(NavigationBar), findsOneWidget);

    await tester.tap(find.text('Settings'));
    await tester.pumpAndSettle();
    expect(find.text('Appearance'), findsOneWidget);

    state.dispose();
  });
}

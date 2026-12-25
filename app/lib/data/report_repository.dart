import 'dart:convert';
import 'dart:io';

import '../core/models/benchmark_report.dart';

abstract class ReportRepository {
  Future<List<BenchmarkReport>> loadReports();
  Future<void> saveReport(BenchmarkReport report);
  Future<void> deleteReport(String reportId);
  Future<void> clearAll();
  Future<File> exportJson(BenchmarkReport report, Directory targetDir);
  Future<File> exportCsv(BenchmarkReport report, Directory targetDir);
}

/// Offline JSON-file report repository stored in app-private storage.
class LocalReportRepository implements ReportRepository {
  LocalReportRepository({Directory? storageDir})
      : _storageDir = storageDir ?? _defaultAppStorageDir();

  final Directory _storageDir;

  static Directory _defaultAppStorageDir() {
    final sep = Platform.pathSeparator;
    if (Platform.isAndroid) {
      return Directory(
        '/data/data/com.andrajeff.cpubenchmark/files/opentrace_reports',
      );
    }
    return Directory('${Directory.systemTemp.path}${sep}opentrace_reports');
  }

  Future<void> _ensureDir() async {
    if (!await _storageDir.exists()) {
      await _storageDir.create(recursive: true);
    }
  }

  @override
  Future<List<BenchmarkReport>> loadReports() async {
    await _ensureDir();
    final reports = <BenchmarkReport>[];
    await for (final entity in _storageDir.list()) {
      if (entity is File && entity.path.endsWith('.json')) {
        try {
          final content = await entity.readAsString();
          final decoded = jsonDecode(content) as Map<String, dynamic>;
          reports.add(BenchmarkReport.fromJson(decoded));
        } catch (_) {
          // Skip unreadable or corrupted report files without crashing history.
        }
      }
    }
    reports.sort((a, b) => b.timestampIso.compareTo(a.timestampIso));
    return reports;
  }

  @override
  Future<void> saveReport(BenchmarkReport report) async {
    await _ensureDir();
    final file = File('${_storageDir.path}${Platform.pathSeparator}${report.reportId}.json');
    await file.writeAsString(report.toPrettyJson(), flush: true);
  }

  @override
  Future<void> deleteReport(String reportId) async {
    await _ensureDir();
    final file = File('${_storageDir.path}${Platform.pathSeparator}$reportId.json');
    if (await file.exists()) {
      await file.delete();
    }
  }

  @override
  Future<void> clearAll() async {
    await _ensureDir();
    await for (final entity in _storageDir.list()) {
      if (entity is File && entity.path.endsWith('.json')) {
        await entity.delete();
      }
    }
  }

  @override
  Future<File> exportJson(BenchmarkReport report, Directory targetDir) async {
    if (!await targetDir.exists()) {
      await targetDir.create(recursive: true);
    }
    final file = File(
      '${targetDir.path}${Platform.pathSeparator}${report.exportFileStem}.json',
    );
    return file.writeAsString(report.toPrettyJson(), flush: true);
  }

  @override
  Future<File> exportCsv(BenchmarkReport report, Directory targetDir) async {
    if (!await targetDir.exists()) {
      await targetDir.create(recursive: true);
    }
    final file = File(
      '${targetDir.path}${Platform.pathSeparator}${report.exportFileStem}.csv',
    );
    return file.writeAsString(report.toCsv(), flush: true);
  }
}

import 'dart:convert';

import '../../platform/ffi/ffi_benchmark_engine.dart';
import '../../platform/platform_service.dart';

class BenchmarkReport {
  const BenchmarkReport({
    required this.schemaVersion,
    required this.reportId,
    required this.timestampIso,
    required this.appVersion,
    required this.abiVersion,
    required this.profileId,
    required this.profileVersion,
    required this.mode,
    required this.modeLabel,
    required this.finalState,
    required this.complete,
    required this.isMock,
    required this.logicalProcessors,
    required this.multiCoreWorkers,
    required this.totalElapsedNs,
    required this.snapshot,
    required this.phases,
    required this.stressSamples,
    required this.warnings,
    required this.errorMessage,
    this.shaImplementation = 'portable_cpp20_fips180_4',
  });

  factory BenchmarkReport.fromEngineResult({
    required String reportId,
    required BenchmarkResult result,
    required PlatformSystemSnapshot snapshot,
    bool isMock = false,
    String appVersion = '1.0.0+1',
  }) {
    final now = DateTime.now().toUtc().toIso8601String();
    return BenchmarkReport(
      schemaVersion: '1.0',
      reportId: reportId,
      timestampIso: now,
      appVersion: appVersion,
      abiVersion: result.abiVersion,
      profileId: result.profileId,
      profileVersion: result.profileVersion,
      mode: result.mode.name,
      modeLabel: isMock ? '${result.modeLabel} [MOCK]' : result.modeLabel,
      finalState: result.finalState.name,
      complete: result.complete,
      isMock: isMock,
      logicalProcessors: result.logicalProcessors,
      multiCoreWorkers: result.multiCoreWorkers,
      totalElapsedNs: result.totalElapsedNs,
      snapshot: snapshot,
      phases: result.phases,
      stressSamples: result.stressSamples,
      warnings: result.warnings,
      errorMessage: result.errorMessage,
    );
  }

  final String schemaVersion;
  final String reportId;
  final String timestampIso;
  final String appVersion;
  final int abiVersion;
  final String profileId;
  final String profileVersion;
  final String mode;
  final String modeLabel;
  final String finalState;
  final bool complete;
  final bool isMock;
  final int logicalProcessors;
  final int multiCoreWorkers;
  final int totalElapsedNs;
  final PlatformSystemSnapshot snapshot;
  final List<PhaseSummary> phases;
  final List<StressSample> stressSamples;
  final List<String> warnings;
  final String errorMessage;
  final String shaImplementation;

  String get exportFileStem {
    final safeTs = timestampIso.replaceAll(RegExp(r'[^0-9A-Za-z]'), '');
    return 'opentrace_${reportId}_$safeTs';
  }

  Map<String, dynamic> toJson() {
    return {
      'schema_version': schemaVersion,
      'report_id': reportId,
      'timestamp': timestampIso,
      'app_version': appVersion,
      'abi_version': abiVersion,
      'profile_id': profileId,
      'profile_version': profileVersion,
      'mode': mode,
      'mode_label': modeLabel,
      'final_state': finalState,
      'complete': complete,
      'is_mock': isMock,
      'logical_processors': logicalProcessors,
      'multi_core_workers': multiCoreWorkers,
      'total_elapsed_ns': totalElapsedNs,
      'sha_implementation': shaImplementation,
      'device': {
        'os_name': snapshot.osName,
        'os_version': snapshot.osVersion,
        'device_model': snapshot.deviceModel,
        'architecture': snapshot.architecture,
        'cpu_model': snapshot.cpuModel,
        'logical_processors': snapshot.logicalProcessors,
        'total_ram_bytes': snapshot.totalRamBytes,
        'thermal_status': snapshot.thermalStatus,
      },
      'warnings': warnings,
      'error_message': errorMessage,
      'phases': phases
          .map(
            (p) => {
              'workload': p.workload.name,
              'core_scope': p.coreScope.name,
              'worker_count': p.workerCount,
              'valid_run_count': p.validRunCount,
              'official_median_published': p.officialMedianPublished,
              'median_throughput': p.medianThroughput,
              'min_throughput': p.minThroughput,
              'max_throughput': p.maxThroughput,
              'mean_throughput': p.meanThroughput,
              'cv_percent': p.cvPercent,
              'median_secondary_throughput': p.medianSecondaryThroughput,
              'throughput_unit': p.throughputUnit,
              'secondary_unit': p.secondaryUnit,
              'runs': p.runs
                  .map(
                    (r) => {
                      'workload': r.workload.name,
                      'core_scope': r.coreScope.name,
                      'worker_count': r.workerCount,
                      'valid': r.valid,
                      'elapsed_ns': r.elapsedNs,
                      'total_operations': r.totalOperations,
                      'throughput_value': r.throughputValue,
                      'secondary_throughput_value': r.secondaryThroughputValue,
                      'throughput_unit': r.throughputUnit,
                      'secondary_unit': r.secondaryUnit,
                      'digest_or_checksum': r.digestOrChecksum,
                    },
                  )
                  .toList(),
            },
          )
          .toList(),
      'stress_samples': stressSamples
          .map(
            (s) => {
              'interval_index': s.intervalIndex,
              'elapsed_ns': s.elapsedNs,
              'throughput_value': s.throughputValue,
              'operations_in_interval': s.operationsInInterval,
              'throughput_unit': s.throughputUnit,
            },
          )
          .toList(),
    };
  }

  String toPrettyJson() => const JsonEncoder.withIndent('  ').convert(toJson());

  String toCsv() {
    final lines = <String>[
      'report_id,timestamp,mode,is_mock,workload,core_scope,worker_count,run_index,valid,elapsed_ns,total_operations,throughput_value,throughput_unit,digest_or_checksum',
    ];
    for (final phase in phases) {
      for (var i = 0; i < phase.runs.length; i++) {
        final r = phase.runs[i];
        lines.add(
          [
            reportId,
            timestampIso,
            mode,
            isMock,
            r.workload.name,
            r.coreScope.name,
            r.workerCount,
            i + 1,
            r.valid,
            r.elapsedNs,
            r.totalOperations,
            r.throughputValue.toStringAsFixed(6),
            r.throughputUnit,
            _csvEscape(r.digestOrChecksum),
          ].join(','),
        );
      }
    }
    for (final s in stressSamples) {
      lines.add(
        [
          reportId,
          timestampIso,
          mode,
          isMock,
          'stress_sample',
          'interval',
          multiCoreWorkers,
          s.intervalIndex,
          complete,
          s.elapsedNs,
          s.operationsInInterval,
          s.throughputValue.toStringAsFixed(6),
          s.throughputUnit,
          '',
        ].join(','),
      );
    }
    return '${lines.join('\n')}\n';
  }

  static String _csvEscape(String value) {
    if (value.contains(',') || value.contains('"') || value.contains('\n')) {
      return '"${value.replaceAll('"', '""')}"';
    }
    return value;
  }

  static BenchmarkReport fromJson(Map<String, dynamic> map) {
    final device = (map['device'] as Map<String, dynamic>?) ?? const {};
    final snapshot = PlatformSystemSnapshot(
      osName: (device['os_name'] as String?) ?? 'Unavailable',
      osVersion: (device['os_version'] as String?) ?? 'Unavailable',
      deviceModel: (device['device_model'] as String?) ?? 'Unavailable',
      architecture: (device['architecture'] as String?) ?? 'Unavailable',
      cpuModel: (device['cpu_model'] as String?) ?? 'Unavailable',
      logicalProcessors: (device['logical_processors'] as num?)?.toInt() ?? 0,
      totalRamBytes: (device['total_ram_bytes'] as num?)?.toInt() ?? 0,
      thermalStatus: (device['thermal_status'] as String?) ?? 'Unavailable',
      thermalSeverity: -1,
    );

    final phasesRaw = (map['phases'] as List<dynamic>?) ?? const [];
    final phases = phasesRaw.map((item) {
      final p = item as Map<String, dynamic>;
      final runsRaw = (p['runs'] as List<dynamic>?) ?? const [];
      final runs = runsRaw.map((rItem) {
        final r = rItem as Map<String, dynamic>;
        return RunResult(
          workload: WorkloadKind.values.firstWhere(
            (e) => e.name == r['workload'],
            orElse: () => WorkloadKind.sieve,
          ),
          coreScope: CoreScope.values.firstWhere(
            (e) => e.name == r['core_scope'],
            orElse: () => CoreScope.singleCore,
          ),
          workerCount: (r['worker_count'] as num?)?.toInt() ?? 1,
          valid: r['valid'] == true,
          elapsedNs: (r['elapsed_ns'] as num?)?.toInt() ?? 0,
          totalOperations: (r['total_operations'] as num?)?.toInt() ?? 0,
          throughputValue: (r['throughput_value'] as num?)?.toDouble() ?? 0.0,
          secondaryThroughputValue:
              (r['secondary_throughput_value'] as num?)?.toDouble() ?? 0.0,
          throughputUnit: (r['throughput_unit'] as String?) ?? '',
          secondaryUnit: (r['secondary_unit'] as String?) ?? '',
          digestOrChecksum: (r['digest_or_checksum'] as String?) ?? '',
        );
      }).toList();

      return PhaseSummary(
        workload: WorkloadKind.values.firstWhere(
          (e) => e.name == p['workload'],
          orElse: () => WorkloadKind.sieve,
        ),
        coreScope: CoreScope.values.firstWhere(
          (e) => e.name == p['core_scope'],
          orElse: () => CoreScope.singleCore,
        ),
        workerCount: (p['worker_count'] as num?)?.toInt() ?? 1,
        validRunCount: (p['valid_run_count'] as num?)?.toInt() ?? 0,
        officialMedianPublished: p['official_median_published'] == true,
        medianThroughput: (p['median_throughput'] as num?)?.toDouble() ?? 0.0,
        minThroughput: (p['min_throughput'] as num?)?.toDouble() ?? 0.0,
        maxThroughput: (p['max_throughput'] as num?)?.toDouble() ?? 0.0,
        meanThroughput: (p['mean_throughput'] as num?)?.toDouble() ?? 0.0,
        cvPercent: (p['cv_percent'] as num?)?.toDouble() ?? 0.0,
        medianSecondaryThroughput:
            (p['median_secondary_throughput'] as num?)?.toDouble() ?? 0.0,
        throughputUnit: (p['throughput_unit'] as String?) ?? '',
        secondaryUnit: (p['secondary_unit'] as String?) ?? '',
        runs: runs,
      );
    }).toList();

    final samplesRaw = (map['stress_samples'] as List<dynamic>?) ?? const [];
    final samples = samplesRaw.map((sItem) {
      final s = sItem as Map<String, dynamic>;
      return StressSample(
        intervalIndex: (s['interval_index'] as num?)?.toInt() ?? 0,
        elapsedNs: (s['elapsed_ns'] as num?)?.toInt() ?? 0,
        throughputValue: (s['throughput_value'] as num?)?.toDouble() ?? 0.0,
        operationsInInterval:
            (s['operations_in_interval'] as num?)?.toInt() ?? 0,
        throughputUnit: (s['throughput_unit'] as String?) ?? '',
      );
    }).toList();

    final warningsRaw = (map['warnings'] as List<dynamic>?) ?? const [];
    return BenchmarkReport(
      schemaVersion: (map['schema_version'] as String?) ?? '1.0',
      reportId: (map['report_id'] as String?) ?? 'unknown',
      timestampIso: (map['timestamp'] as String?) ?? '',
      appVersion: (map['app_version'] as String?) ?? '1.0.0+1',
      abiVersion: (map['abi_version'] as num?)?.toInt() ?? 1,
      profileId: (map['profile_id'] as String?) ?? 'opentrace_mobile_v1',
      profileVersion: (map['profile_version'] as String?) ?? '1.0.0',
      mode: (map['mode'] as String?) ?? 'quick',
      modeLabel: (map['mode_label'] as String?) ?? 'Quick / Informational',
      finalState: (map['final_state'] as String?) ?? 'completed',
      complete: map['complete'] == true,
      isMock: map['is_mock'] == true,
      logicalProcessors: (map['logical_processors'] as num?)?.toInt() ?? 0,
      multiCoreWorkers: (map['multi_core_workers'] as num?)?.toInt() ?? 0,
      totalElapsedNs: (map['total_elapsed_ns'] as num?)?.toInt() ?? 0,
      snapshot: snapshot,
      phases: phases,
      stressSamples: samples,
      warnings: warningsRaw.whereType<String>().toList(),
      errorMessage: (map['error_message'] as String?) ?? '',
      shaImplementation:
          (map['sha_implementation'] as String?) ?? 'portable_cpp20_fips180_4',
    );
  }
}

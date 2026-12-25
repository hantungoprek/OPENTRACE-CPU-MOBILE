import 'package:flutter/material.dart';

import '../../app/app_state.dart';
import '../../app/theme.dart';
import '../../platform/ffi/ffi_benchmark_engine.dart';
import 'results_screen.dart';

class DashboardScreen extends StatelessWidget {
  const DashboardScreen({
    super.key,
    required this.appState,
    required this.onStartBenchmark,
    required this.onOpenConfigure,
  });

  final AppState appState;
  final Future<void> Function(BenchmarkConfig config) onStartBenchmark;
  final VoidCallback onOpenConfigure;

  String _formatRam(int bytes) {
    if (bytes <= 0) {
      return 'Unavailable';
    }
    final gib = bytes / (1024 * 1024 * 1024);
    return '${gib.toStringAsFixed(1)} GiB';
  }

  @override
  Widget build(BuildContext context) {
    final textTheme = Theme.of(context).textTheme;
    final colors = Theme.of(context).colorScheme;
    final snap = appState.snapshot;
    final repo = appState.benchmarkRepository;

    return SingleChildScrollView(
      padding: const EdgeInsets.all(16),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          if (repo.isMock) ...[
            Container(
              padding: const EdgeInsets.all(12),
              decoration: BoxDecoration(
                color: colors.surfaceContainerHighest,
                borderRadius: BorderRadius.circular(8),
                border: Border.all(color: colors.primary),
              ),
              child: const Text(
                '[MOCK MODE] Preview repository active. Results are not from '
                'the native C++20 engine.',
              ),
            ),
            const SizedBox(height: 12),
          ],
          if (!repo.isAvailable) ...[
            Container(
              padding: const EdgeInsets.all(12),
              decoration: BoxDecoration(
                color: colors.errorContainer,
                borderRadius: BorderRadius.circular(8),
              ),
              child: Text(
                repo.unavailableReason ??
                    'Native C++20 benchmark engine is unavailable.',
                style: TextStyle(color: colors.onErrorContainer),
              ),
            ),
            const SizedBox(height: 12),
          ],
          Text('Run Benchmark', style: textTheme.titleMedium),
          const SizedBox(height: 8),
          FilledButton(
            style: FilledButton.styleFrom(minimumSize: const Size.fromHeight(48)),
            onPressed: repo.isAvailable
                ? () => onStartBenchmark(
                      const BenchmarkConfig(mode: BenchmarkMode.quick),
                    )
                : null,
            child: const Text('Start Quick Test'),
          ),
          const SizedBox(height: 8),
          Row(
            children: [
              Expanded(
                child: OutlinedButton(
                  style: OutlinedButton.styleFrom(
                    minimumSize: const Size.fromHeight(48),
                  ),
                  onPressed: repo.isAvailable
                      ? () => onStartBenchmark(
                            const BenchmarkConfig(mode: BenchmarkMode.standard),
                          )
                      : null,
                  child: const Text('Run Standard'),
                ),
              ),
              const SizedBox(width: 8),
              Expanded(
                child: OutlinedButton(
                  style: OutlinedButton.styleFrom(
                    minimumSize: const Size.fromHeight(48),
                  ),
                  onPressed: onOpenConfigure,
                  child: const Text('Configure Stress'),
                ),
              ),
            ],
          ),
          const SizedBox(height: 20),
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceBetween,
            children: [
              Expanded(
                child: Text('Device Snapshot', style: textTheme.titleMedium),
              ),
              TextButton(
                onPressed: appState.refreshSnapshot,
                child: const Text('Refresh'),
              ),
            ],
          ),
          const SizedBox(height: 8),
          Card(
            child: Padding(
              padding: const EdgeInsets.all(16),
              child: appState.snapshotLoading
                  ? const Center(
                      child: Padding(
                        padding: EdgeInsets.all(12),
                        child: CircularProgressIndicator(),
                      ),
                    )
                  : appState.snapshotError != null
                      ? Text(
                          appState.snapshotError!,
                          style: TextStyle(color: colors.error),
                        )
                      : Column(
                          children: [
                            _InfoRow(label: 'OS', value: snap.osVersion),
                            _InfoRow(label: 'Device', value: snap.deviceModel),
                            _InfoRow(label: 'CPU / SoC', value: snap.cpuModel),
                            _InfoRow(
                              label: 'Architecture',
                              value: snap.architecture,
                            ),
                            _InfoRow(
                              label: 'Logical CPUs',
                              value: appState.logicalProcessors > 0
                                  ? '${appState.logicalProcessors}'
                                  : 'Unavailable',
                              tabular: true,
                            ),
                            _InfoRow(
                              label: 'Total RAM',
                              value: _formatRam(snap.totalRamBytes),
                              tabular: true,
                            ),
                            _InfoRow(
                              label: 'Thermal Status',
                              value: snap.thermalStatus,
                              highlight: snap.isThermalWarning,
                            ),
                          ],
                        ),
            ),
          ),
          const SizedBox(height: 20),
          Text('Latest Run', style: textTheme.titleMedium),
          const SizedBox(height: 8),
          if (appState.latestReport == null)
            const Card(
              child: Padding(
                padding: EdgeInsets.all(16),
                child: Text(
                  'No benchmark results yet. Start a Quick Test or Standard '
                  'Benchmark to record raw metrics.',
                ),
              ),
            )
          else
            Card(
              child: ListTile(
                title: Text(appState.latestReport!.modeLabel),
                subtitle: Text(
                  'State: ${appState.latestReport!.finalState} | '
                  'Workers: ${appState.latestReport!.multiCoreWorkers}',
                ),
                trailing: const Text('Open'),
                onTap: () {
                  Navigator.of(context).push(
                    MaterialPageRoute<void>(
                      builder: (_) => ResultsScreen(
                        report: appState.latestReport!,
                        appState: appState,
                      ),
                    ),
                  );
                },
              ),
            ),
        ],
      ),
    );
  }
}

class _InfoRow extends StatelessWidget {
  const _InfoRow({
    required this.label,
    required this.value,
    this.tabular = false,
    this.highlight = false,
  });

  final String label;
  final String value;
  final bool tabular;
  final bool highlight;

  @override
  Widget build(BuildContext context) {
    final colors = Theme.of(context).colorScheme;
    return Padding(
      padding: const EdgeInsets.symmetric(vertical: 4),
      child: Row(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          SizedBox(
            width: 120,
            child: Text(
              label,
              style: TextStyle(color: colors.onSurfaceVariant),
            ),
          ),
          Expanded(
            child: Text(
              value,
              textAlign: TextAlign.end,
              style: TextStyle(
                color: highlight ? colors.error : colors.onSurface,
                fontFeatures: tabular ? AppTheme.tabularNumber.fontFeatures : null,
              ),
            ),
          ),
        ],
      ),
    );
  }
}

import 'package:flutter/material.dart';

import '../../app/app_state.dart';
import '../../app/theme.dart';
import '../../platform/ffi/ffi_benchmark_engine.dart';

class ConfigureScreen extends StatefulWidget {
  const ConfigureScreen({
    super.key,
    required this.appState,
    required this.onStartBenchmark,
  });

  final AppState appState;
  final Future<void> Function(BenchmarkConfig config) onStartBenchmark;

  @override
  State<ConfigureScreen> createState() => _ConfigureScreenState();
}

class _ConfigureScreenState extends State<ConfigureScreen> {
  late BenchmarkMode _mode;
  late WorkloadKind _stressWorkload;
  late int _stressMinutes;

  @override
  void initState() {
    super.initState();
    _mode = widget.appState.config.mode;
    _stressWorkload = widget.appState.config.stressWorkload;
    _stressMinutes =
        (widget.appState.config.stressDurationSeconds / 60).round().clamp(1, 15);
  }

  BenchmarkConfig get _currentConfig => BenchmarkConfig(
        mode: _mode,
        stressWorkload: _stressWorkload,
        stressScope: CoreScope.multiCore,
        stressDurationSeconds: _stressMinutes * 60,
      );

  String _formatEstimate(double seconds) {
    final mins = (seconds / 60).floor();
    final rem = (seconds % 60).round();
    if (mins == 0) {
      return '~$rem sec';
    }
    return '~$mins min $rem sec';
  }

  @override
  Widget build(BuildContext context) {
    final textTheme = Theme.of(context).textTheme;
    final colors = Theme.of(context).colorScheme;
    final workers = widget.appState.logicalProcessors;
    final est = widget.appState.estimateDurationSeconds(_currentConfig);

    return SingleChildScrollView(
      padding: const EdgeInsets.all(16),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          Text('Benchmark Mode', style: textTheme.titleMedium),
          const SizedBox(height: 8),
          SegmentedButton<BenchmarkMode>(
            segments: const [
              ButtonSegment(value: BenchmarkMode.quick, label: Text('Quick')),
              ButtonSegment(
                value: BenchmarkMode.standard,
                label: Text('Standard'),
              ),
              ButtonSegment(value: BenchmarkMode.stress, label: Text('Stress')),
            ],
            selected: {_mode},
            onSelectionChanged: (set) {
              setState(() {
                _mode = set.first;
              });
              widget.appState.updateConfig(_currentConfig);
            },
          ),
          const SizedBox(height: 16),
          Card(
            child: Padding(
              padding: const EdgeInsets.all(16),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text(
                    _mode == BenchmarkMode.quick
                        ? 'Quick / Informational'
                        : (_mode == BenchmarkMode.standard
                            ? 'Standard / Official'
                            : 'Stress / Informational'),
                    style: textTheme.titleSmall,
                  ),
                  const SizedBox(height: 8),
                  Text(
                    _mode == BenchmarkMode.quick
                        ? '2s warm-up, 10s single-core x1, 10s multi-core x1 per '
                            'workload. Not an official 3-run median.'
                        : (_mode == BenchmarkMode.standard
                            ? '3s warm-up, 15s single-core x3, 10s break, 30s '
                                'multi-core x3, 15s cooldown between workloads.'
                            : 'Bounded sustained load (max 15 min) reporting '
                                'throughput per interval. Manual start only.'),
                    style: textTheme.bodyMedium?.copyWith(
                      color: colors.onSurfaceVariant,
                    ),
                  ),
                ],
              ),
            ),
          ),
          if (_mode == BenchmarkMode.stress) ...[
            const SizedBox(height: 16),
            Text('Stress Workload', style: textTheme.titleMedium),
            const SizedBox(height: 8),
            SegmentedButton<WorkloadKind>(
              segments: const [
                ButtonSegment(
                  value: WorkloadKind.sieve,
                  label: Text('Sieve'),
                ),
                ButtonSegment(
                  value: WorkloadKind.matrixFp64,
                  label: Text('Matrix'),
                ),
                ButtonSegment(
                  value: WorkloadKind.sha256,
                  label: Text('SHA-256'),
                ),
              ],
              selected: {_stressWorkload},
              onSelectionChanged: (set) {
                setState(() {
                  _stressWorkload = set.first;
                });
                widget.appState.updateConfig(_currentConfig);
              },
            ),
            const SizedBox(height: 16),
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Expanded(
                  child: Text('Duration', style: textTheme.titleMedium),
                ),
                Text(
                  '$_stressMinutes min (max 15)',
                  style: AppTheme.tabularNumber,
                ),
              ],
            ),
            Slider(
              min: 1,
              max: 15,
              divisions: 14,
              value: _stressMinutes.toDouble(),
              label: '$_stressMinutes min',
              onChanged: (value) {
                setState(() {
                  _stressMinutes = value.round();
                });
                widget.appState.updateConfig(_currentConfig);
              },
            ),
          ],
          const SizedBox(height: 16),
          Card(
            child: Padding(
              padding: const EdgeInsets.all(16),
              child: Column(
                children: [
                  Row(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      const Expanded(child: Text('Multi-core Workers')),
                      const SizedBox(width: 8),
                      Expanded(
                        child: Text(
                          workers > 0
                              ? '$workers (auto logical CPUs)'
                              : 'Unavailable',
                          textAlign: TextAlign.end,
                          style: AppTheme.tabularNumber,
                        ),
                      ),
                    ],
                  ),
                  const SizedBox(height: 8),
                  Row(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      const Expanded(child: Text('Estimated Duration')),
                      const SizedBox(width: 8),
                      Expanded(
                        child: Text(
                          _formatEstimate(est),
                          textAlign: TextAlign.end,
                          style: AppTheme.tabularNumber,
                        ),
                      ),
                    ],
                  ),
                ],
              ),
            ),
          ),
          if (widget.appState.runError != null) ...[
            const SizedBox(height: 12),
            Text(
              widget.appState.runError!,
              style: TextStyle(color: colors.error),
            ),
          ],
          const SizedBox(height: 20),
          FilledButton(
            style: FilledButton.styleFrom(minimumSize: const Size.fromHeight(48)),
            onPressed: widget.appState.benchmarkRepository.isAvailable
                ? () => widget.onStartBenchmark(_currentConfig)
                : null,
            child: Text(
              _mode == BenchmarkMode.quick
                  ? 'Start Quick Test'
                  : (_mode == BenchmarkMode.standard
                      ? 'Start Standard Benchmark'
                      : 'Start Stress Test'),
            ),
          ),
        ],
      ),
    );
  }
}

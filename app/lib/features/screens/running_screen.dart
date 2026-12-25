import 'package:flutter/material.dart';

import '../../app/app_state.dart';
import '../../app/theme.dart';

class RunningScreen extends StatelessWidget {
  const RunningScreen({
    super.key,
    required this.appState,
  });

  final AppState appState;

  @override
  Widget build(BuildContext context) {
    return PopScope(
      canPop: false,
      child: Scaffold(
        appBar: AppBar(
          title: const Text('Benchmark Running'),
          automaticallyImplyLeading: false,
        ),
        body: SafeArea(
          child: AnimatedBuilder(
            animation: appState,
            builder: (context, _) {
              final status = appState.status;
              final pct = (status.progressFraction * 100).clamp(0, 100);
              final colors = Theme.of(context).colorScheme;
              final textTheme = Theme.of(context).textTheme;

              return Padding(
                padding: const EdgeInsets.all(24),
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.stretch,
                  mainAxisAlignment: MainAxisAlignment.center,
                  children: [
                    if (appState.snapshot.isThermalWarning) ...[
                      Container(
                        padding: const EdgeInsets.all(12),
                        decoration: BoxDecoration(
                          color: colors.errorContainer,
                          borderRadius: BorderRadius.circular(8),
                        ),
                        child: Text(
                          'Thermal warning (${appState.snapshot.thermalStatus}): '
                          'device policy may reduce CPU frequency. You can '
                          'continue or cancel.',
                          style: TextStyle(color: colors.onErrorContainer),
                        ),
                      ),
                      const SizedBox(height: 16),
                    ],
                    Text(
                      status.state.name,
                      style: textTheme.headlineSmall,
                      textAlign: TextAlign.center,
                    ),
                    const SizedBox(height: 8),
                    Text(
                      status.message,
                      textAlign: TextAlign.center,
                      style: TextStyle(color: colors.onSurfaceVariant),
                    ),
                    const SizedBox(height: 24),
                    LinearProgressIndicator(
                      value: status.progressFraction > 0
                          ? status.progressFraction.clamp(0.0, 1.0)
                          : null,
                      minHeight: 8,
                    ),
                    const SizedBox(height: 12),
                    Text(
                      '${pct.toStringAsFixed(0)}% | Active workers: '
                      '${status.activeWorkers}',
                      textAlign: TextAlign.center,
                      style: AppTheme.tabularNumber,
                    ),
                    const SizedBox(height: 32),
                    OutlinedButton(
                      style: OutlinedButton.styleFrom(
                        minimumSize: const Size.fromHeight(48),
                      ),
                      onPressed: appState.cancelBenchmark,
                      child: const Text('Cancel Benchmark'),
                    ),
                  ],
                ),
              );
            },
          ),
        ),
      ),
    );
  }
}

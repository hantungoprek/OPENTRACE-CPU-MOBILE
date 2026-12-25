import 'package:flutter/material.dart';

import '../../app/app_state.dart';
import 'results_screen.dart';

class HistoryScreen extends StatelessWidget {
  const HistoryScreen({
    super.key,
    required this.appState,
  });

  final AppState appState;

  @override
  Widget build(BuildContext context) {
    final colors = Theme.of(context).colorScheme;
    if (appState.historyLoading) {
      return const Center(child: CircularProgressIndicator());
    }
    if (appState.historyError != null) {
      return Center(
        child: Padding(
          padding: const EdgeInsets.all(24),
          child: Text(
            appState.historyError!,
            style: TextStyle(color: colors.error),
            textAlign: TextAlign.center,
          ),
        ),
      );
    }
    if (appState.history.isEmpty) {
      return const Center(
        child: Padding(
          padding: EdgeInsets.all(24),
          child: Text(
            'No saved benchmark reports yet. Completed runs are stored offline '
            'in local app storage.',
            textAlign: TextAlign.center,
          ),
        ),
      );
    }

    return ListView.separated(
      padding: const EdgeInsets.all(16),
      itemCount: appState.history.length,
      separatorBuilder: (_, __) => const SizedBox(height: 8),
      itemBuilder: (context, index) {
        final report = appState.history[index];
        return Card(
          child: ListTile(
            title: Text(report.modeLabel),
            subtitle: Text(
              '${report.timestampIso}\n'
              '${report.complete ? 'Complete' : 'Incomplete'} | '
              '${report.multiCoreWorkers} worker(s)',
            ),
            isThreeLine: true,
            onTap: () {
              Navigator.of(context).push(
                MaterialPageRoute<void>(
                  builder: (_) => ResultsScreen(
                    report: report,
                    appState: appState,
                  ),
                ),
              );
            },
            trailing: IconButton(
              tooltip: 'Delete report',
              icon: const Icon(Icons.delete_outline),
              onPressed: () async {
                final confirm = await showDialog<bool>(
                  context: context,
                  builder: (ctx) => AlertDialog(
                    title: const Text('Delete Report?'),
                    content: const Text(
                      'This removes the local JSON report permanently.',
                    ),
                    actions: [
                      TextButton(
                        onPressed: () => Navigator.of(ctx).pop(false),
                        child: const Text('Cancel'),
                      ),
                      FilledButton(
                        onPressed: () => Navigator.of(ctx).pop(true),
                        child: const Text('Delete'),
                      ),
                    ],
                  ),
                );
                if (confirm == true) {
                  await appState.deleteReport(report.reportId);
                }
              },
            ),
          ),
        );
      },
    );
  }
}

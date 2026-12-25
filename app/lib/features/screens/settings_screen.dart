import 'package:flutter/material.dart';

import '../../app/app_state.dart';
import 'about_screen.dart';

class SettingsScreen extends StatelessWidget {
  const SettingsScreen({
    super.key,
    required this.appState,
  });

  final AppState appState;

  @override
  Widget build(BuildContext context) {
    final textTheme = Theme.of(context).textTheme;
    return ListView(
      padding: const EdgeInsets.all(16),
      children: [
        Text('Appearance', style: textTheme.titleMedium),
        const SizedBox(height: 8),
        SegmentedButton<ThemeMode>(
          segments: const [
            ButtonSegment(value: ThemeMode.dark, label: Text('Dark')),
            ButtonSegment(value: ThemeMode.light, label: Text('Light')),
            ButtonSegment(value: ThemeMode.system, label: Text('System')),
          ],
          selected: {appState.themeMode},
          onSelectionChanged: (set) {
            appState.setThemeMode(set.first);
          },
        ),
        const SizedBox(height: 24),
        Text('Local Data', style: textTheme.titleMedium),
        const SizedBox(height: 8),
        Card(
          child: ListTile(
            title: const Text('Clear Local History'),
            subtitle: const Text('Remove all saved benchmark JSON reports.'),
            onTap: () async {
              final confirm = await showDialog<bool>(
                context: context,
                builder: (ctx) => AlertDialog(
                  title: const Text('Clear All History?'),
                  content: const Text(
                    'All locally saved reports will be permanently deleted.',
                  ),
                  actions: [
                    TextButton(
                      onPressed: () => Navigator.of(ctx).pop(false),
                      child: const Text('Cancel'),
                    ),
                    FilledButton(
                      onPressed: () => Navigator.of(ctx).pop(true),
                      child: const Text('Clear'),
                    ),
                  ],
                ),
              );
              if (confirm == true) {
                await appState.clearHistory();
              }
            },
          ),
        ),
        const SizedBox(height: 24),
        Text('Application', style: textTheme.titleMedium),
        const SizedBox(height: 8),
        Card(
          child: ListTile(
            title: const Text('About OPENTRACE CPU Mobile'),
            subtitle: const Text('Methodology, privacy, and ABI information'),
            trailing: const Icon(Icons.chevron_right),
            onTap: () {
              Navigator.of(context).push(
                MaterialPageRoute<void>(
                  builder: (_) => AboutScreen(
                    abiVersion: appState.benchmarkRepository.abiVersion,
                  ),
                ),
              );
            },
          ),
        ),
      ],
    );
  }
}

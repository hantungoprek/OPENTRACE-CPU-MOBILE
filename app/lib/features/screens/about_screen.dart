import 'package:flutter/material.dart';

class AboutScreen extends StatelessWidget {
  const AboutScreen({
    super.key,
    required this.abiVersion,
  });

  final int abiVersion;

  @override
  Widget build(BuildContext context) {
    final textTheme = Theme.of(context).textTheme;
    return Scaffold(
      appBar: AppBar(
        title: const Text('About'),
      ),
      body: SafeArea(
        child: ListView(
          padding: const EdgeInsets.all(16),
          children: [
            Text('OPENTRACE CPU Mobile', style: textTheme.headlineSmall),
            const SizedBox(height: 8),
            Text(
              'Offline CPU benchmark utility with an independent C++20 engine '
              'connected via Dart FFI (C ABI v$abiVersion).',
            ),
            const SizedBox(height: 16),
            const Card(
              child: Padding(
                padding: EdgeInsets.all(16),
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Text('Workloads'),
                    SizedBox(height: 6),
                    Text('- Sieve of Eratosthenes (limit 50,000,000)'),
                    Text('- Matrix Multiplication FP64 (512 x 512)'),
                    Text('- Portable SHA-256 (1 MiB deterministic stream)'),
                  ],
                ),
              ),
            ),
            const SizedBox(height: 12),
            const Card(
              child: Padding(
                padding: EdgeInsets.all(16),
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Text('Methodology and Privacy'),
                    SizedBox(height: 6),
                    Text('- Raw metrics only. No aggregate score.'),
                    Text('- Mobile profile: opentrace_mobile_v1 (1.0.0).'),
                    Text('- Runs offline and locally. No cloud, login, or telemetry.'),
                    Text('- Foreground execution only.'),
                  ],
                ),
              ),
            ),
          ],
        ),
      ),
    );
  }
}

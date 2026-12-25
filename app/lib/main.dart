import 'package:flutter/material.dart';

import 'app/app_state.dart';
import 'app/theme.dart';
import 'data/benchmark_repository.dart';
import 'data/report_repository.dart';
import 'features/screens/configure_screen.dart';
import 'features/screens/dashboard_screen.dart';
import 'features/screens/history_screen.dart';
import 'features/screens/results_screen.dart';
import 'features/screens/running_screen.dart';
import 'features/screens/settings_screen.dart';
import 'platform/ffi/ffi_benchmark_engine.dart';
import 'platform/platform_service.dart';

void main() {
  WidgetsFlutterBinding.ensureInitialized();
  runApp(const OpenTraceApp());
}

class OpenTraceApp extends StatefulWidget {
  const OpenTraceApp({
    super.key,
    this.appState,
  });

  final AppState? appState;

  @override
  State<OpenTraceApp> createState() => _OpenTraceAppState();
}

class _OpenTraceAppState extends State<OpenTraceApp> {
  late final AppState _appState;
  late final bool _ownsAppState;
  late final BenchmarkLifecycleGuard _lifecycleGuard;

  @override
  void initState() {
    super.initState();
    _ownsAppState = widget.appState == null;
    _appState = widget.appState ??
        AppState(
          benchmarkRepository: FfiBenchmarkRepository.tryCreate(),
          platformService: MethodChannelPlatformService(),
          reportRepository: LocalReportRepository(),
        );
    _lifecycleGuard = BenchmarkLifecycleGuard(
      onInterrupt: _appState.interruptBenchmark,
    );
    _lifecycleGuard.attach();
    _appState.initialize();
  }

  @override
  void dispose() {
    _lifecycleGuard.detach();
    if (_ownsAppState) {
      _appState.dispose();
    }
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return AnimatedBuilder(
      animation: _appState,
      builder: (context, _) {
        return MaterialApp(
          title: 'OPENTRACE CPU Mobile',
          debugShowCheckedModeBanner: false,
          themeMode: _appState.themeMode,
          theme: AppTheme.light(),
          darkTheme: AppTheme.dark(),
          home: _MainNavigationShell(appState: _appState),
        );
      },
    );
  }
}

class _MainNavigationShell extends StatefulWidget {
  const _MainNavigationShell({required this.appState});

  final AppState appState;

  @override
  State<_MainNavigationShell> createState() => _MainNavigationShellState();
}

class _MainNavigationShellState extends State<_MainNavigationShell> {
  int _selectedIndex = 0;

  static const _titles = [
    'OPENTRACE CPU Mobile',
    'Configure Benchmark',
    'History',
    'Settings',
  ];

  Future<void> _startBenchmark(BenchmarkConfig config) async {
    final navigator = Navigator.of(context);
    var runningRoutePushed = false;

    final started = await widget.appState.startBenchmark(
      config,
      onCompleted: (report) {
        if (!mounted) return;
        if (runningRoutePushed && navigator.canPop()) {
          navigator.pop();
        }
        navigator.push(
          MaterialPageRoute<void>(
            builder: (_) => ResultsScreen(
              report: report,
              appState: widget.appState,
            ),
          ),
        );
      },
    );

    if (started && mounted) {
      runningRoutePushed = true;
      await navigator.push(
        MaterialPageRoute<void>(
          builder: (_) => RunningScreen(appState: widget.appState),
        ),
      );
      runningRoutePushed = false;
    }
  }

  @override
  Widget build(BuildContext context) {
    final pages = [
      DashboardScreen(
        appState: widget.appState,
        onStartBenchmark: _startBenchmark,
        onOpenConfigure: () => setState(() => _selectedIndex = 1),
      ),
      ConfigureScreen(
        appState: widget.appState,
        onStartBenchmark: _startBenchmark,
      ),
      HistoryScreen(appState: widget.appState),
      SettingsScreen(appState: widget.appState),
    ];

    return Scaffold(
      appBar: AppBar(
        title: Text(_titles[_selectedIndex]),
      ),
      body: SafeArea(
        child: pages[_selectedIndex],
      ),
      bottomNavigationBar: NavigationBar(
        selectedIndex: _selectedIndex,
        onDestinationSelected: (idx) => setState(() => _selectedIndex = idx),
        destinations: const [
          NavigationDestination(
            icon: Icon(Icons.dashboard_outlined),
            selectedIcon: Icon(Icons.dashboard),
            label: 'Dashboard',
          ),
          NavigationDestination(
            icon: Icon(Icons.tune_outlined),
            selectedIcon: Icon(Icons.tune),
            label: 'Configure',
          ),
          NavigationDestination(
            icon: Icon(Icons.history_outlined),
            selectedIcon: Icon(Icons.history),
            label: 'History',
          ),
          NavigationDestination(
            icon: Icon(Icons.settings_outlined),
            selectedIcon: Icon(Icons.settings),
            label: 'Settings',
          ),
        ],
      ),
    );
  }
}

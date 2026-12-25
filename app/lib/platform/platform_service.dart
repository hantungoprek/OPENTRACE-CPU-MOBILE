import 'package:flutter/services.dart';
import 'package:flutter/widgets.dart';

/// Platform-agnostic system snapshot with explicit `Unavailable` fallbacks.
class PlatformSystemSnapshot {
  const PlatformSystemSnapshot({
    required this.osName,
    required this.osVersion,
    required this.deviceModel,
    required this.architecture,
    required this.cpuModel,
    required this.logicalProcessors,
    required this.totalRamBytes,
    required this.thermalStatus,
    required this.thermalSeverity,
  });

  factory PlatformSystemSnapshot.unavailable({int logicalProcessors = 0}) {
    return PlatformSystemSnapshot(
      osName: 'Unavailable',
      osVersion: 'Unavailable',
      deviceModel: 'Unavailable',
      architecture: 'Unavailable',
      cpuModel: 'Unavailable',
      logicalProcessors: logicalProcessors,
      totalRamBytes: 0,
      thermalStatus: 'Unavailable',
      thermalSeverity: -1,
    );
  }

  final String osName;
  final String osVersion;
  final String deviceModel;
  final String architecture;
  final String cpuModel;
  final int logicalProcessors;
  final int totalRamBytes;
  final String thermalStatus;
  final int thermalSeverity;

  /// True when OS thermal status is moderate (2) or higher.
  bool get isThermalWarning => thermalSeverity >= 2;
}

/// Abstract platform adapter contract so Android and future iOS stay decoupled.
abstract class PlatformService {
  Future<PlatformSystemSnapshot> getSystemSnapshot();
  Future<void> setKeepScreenOn(bool enabled);
}

class MethodChannelPlatformService implements PlatformService {
  MethodChannelPlatformService({MethodChannel? channel})
      : _channel = channel ?? defaultChannel;

  static const MethodChannel defaultChannel =
      MethodChannel('com.andrajeff.cpubenchmark/platform');

  final MethodChannel _channel;

  @override
  Future<PlatformSystemSnapshot> getSystemSnapshot() async {
    try {
      final raw =
          await _channel.invokeMapMethod<String, dynamic>('getSystemSnapshot');
      if (raw == null) {
        return PlatformSystemSnapshot.unavailable();
      }
      return PlatformSystemSnapshot(
        osName: _readString(raw['osName']),
        osVersion: _readString(raw['osVersion']),
        deviceModel: _readString(raw['deviceModel']),
        architecture: _readString(raw['architecture']),
        cpuModel: _readString(raw['cpuModel']),
        logicalProcessors: _readInt(raw['logicalProcessors']),
        totalRamBytes: _readInt(raw['totalRamBytes']),
        thermalStatus: _readString(raw['thermalStatus']),
        thermalSeverity: _readInt(raw['thermalSeverity'], fallback: -1),
      );
    } on MissingPluginException {
      return PlatformSystemSnapshot.unavailable();
    } on PlatformException {
      return PlatformSystemSnapshot.unavailable();
    }
  }

  @override
  Future<void> setKeepScreenOn(bool enabled) async {
    try {
      await _channel.invokeMethod<void>('setKeepScreenOn', {
        'enabled': enabled,
      });
    } on MissingPluginException {
      // No-op on platforms without adapter implementation.
    } on PlatformException {
      // Screen-awake failure must not crash benchmark execution.
    }
  }

  static String _readString(dynamic value) {
    if (value is String && value.trim().isNotEmpty) {
      return value;
    }
    return 'Unavailable';
  }

  static int _readInt(dynamic value, {int fallback = 0}) {
    if (value is int) {
      return value;
    }
    if (value is num) {
      return value.toInt();
    }
    return fallback;
  }
}

/// Observes foreground/background transitions and invokes [onInterrupt] when
/// the app leaves the foreground during an active benchmark.
class BenchmarkLifecycleGuard with WidgetsBindingObserver {
  BenchmarkLifecycleGuard({required this.onInterrupt});

  final VoidCallback onInterrupt;
  bool _attached = false;

  void attach() {
    if (_attached) {
      return;
    }
    _attached = true;
    WidgetsBinding.instance.addObserver(this);
  }

  void detach() {
    if (!_attached) {
      return;
    }
    _attached = false;
    WidgetsBinding.instance.removeObserver(this);
  }

  @override
  void didChangeAppLifecycleState(AppLifecycleState state) {
    if (state == AppLifecycleState.paused ||
        state == AppLifecycleState.hidden ||
        state == AppLifecycleState.detached) {
      onInterrupt();
    }
  }
}

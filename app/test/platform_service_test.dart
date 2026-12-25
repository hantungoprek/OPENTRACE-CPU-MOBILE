import 'package:cpubenchmark/platform/platform_service.dart';
import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';

void main() {
  TestWidgetsFlutterBinding.ensureInitialized();

  const channel = MethodChannel('com.andrajeff.cpubenchmark/platform');
  final messenger =
      TestDefaultBinaryMessengerBinding.instance.defaultBinaryMessenger;

  tearDown(() {
    messenger.setMockMethodCallHandler(channel, null);
  });

  test('MethodChannelPlatformService parses snapshot and thermal warning', () async {
    bool? lastKeepScreenOn;
    messenger.setMockMethodCallHandler(channel, (call) async {
      if (call.method == 'getSystemSnapshot') {
        return <String, dynamic>{
          'osName': 'Android',
          'osVersion': 'Android 14 (API 34)',
          'deviceModel': 'TestCorp X1',
          'architecture': 'arm64-v8a',
          'cpuModel': 'TestSoC',
          'logicalProcessors': 8,
          'totalRamBytes': 8589934592,
          'thermalStatus': 'moderate',
          'thermalSeverity': 2,
        };
      }
      if (call.method == 'setKeepScreenOn') {
        lastKeepScreenOn = (call.arguments as Map)['enabled'] as bool;
        return null;
      }
      return null;
    });

    final service = MethodChannelPlatformService();
    final snap = await service.getSystemSnapshot();

    expect(snap.osName, 'Android');
    expect(snap.osVersion, 'Android 14 (API 34)');
    expect(snap.logicalProcessors, 8);
    expect(snap.totalRamBytes, 8589934592);
    expect(snap.thermalStatus, 'moderate');
    expect(snap.isThermalWarning, isTrue);

    await service.setKeepScreenOn(true);
    expect(lastKeepScreenOn, isTrue);
    await service.setKeepScreenOn(false);
    expect(lastKeepScreenOn, isFalse);
  });

  test('MethodChannelPlatformService falls back to Unavailable on error', () async {
    messenger.setMockMethodCallHandler(channel, (call) async {
      throw PlatformException(code: 'UNAVAILABLE');
    });

    final service = MethodChannelPlatformService();
    final snap = await service.getSystemSnapshot();

    expect(snap.osName, 'Unavailable');
    expect(snap.cpuModel, 'Unavailable');
    expect(snap.thermalStatus, 'Unavailable');
    expect(snap.isThermalWarning, isFalse);
  });
}

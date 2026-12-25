import 'dart:ffi';
import 'dart:io';

import 'package:cpubenchmark/platform/ffi/ffi_benchmark_engine.dart';
import 'package:cpubenchmark/platform/ffi/opentrace_bindings.dart';
import 'package:flutter_test/flutter_test.dart';

DynamicLibrary? _tryOpenLocalFfiLibrary() {
  final candidates = <String>[
    '../native/build/libopentrace_ffi.dylib',
    '../native/build/libopentrace_ffi.so',
    'native/build/libopentrace_ffi.dylib',
    'native/build/libopentrace_ffi.so',
  ];
  for (final path in candidates) {
    if (File(path).existsSync()) {
      return DynamicLibrary.open(path);
    }
  }
  return null;
}

void main() {
  test('Dart FFI bindings load native library and run lifecycle checks', () async {
    final lib = _tryOpenLocalFfiLibrary();
    expect(
      lib,
      isNotNull,
      reason: 'Expected native/build/libopentrace_ffi.{dylib,so} to be built.',
    );

    final engine = FfiBenchmarkEngine(lib!);
    try {
      expect(engine.abiVersion, opentraceCAbiVersion);

      final caps = engine.getCapabilities();
      expect(caps.abiVersion, opentraceCAbiVersion);
      expect(caps.logicalProcessors, greaterThanOrEqualTo(1));
      expect(caps.supportsQuick, isTrue);
      expect(caps.supportsStandard, isTrue);
      expect(caps.supportsStress, isTrue);
      expect(caps.maxStressDurationSeconds, 900);

      final snap = engine.getSystemSnapshot();
      expect(snap.logicalProcessors, greaterThanOrEqualTo(1));
      expect(snap.osName, 'Unavailable');

      final badErr = engine.validateConfig(
        const BenchmarkConfig(
          mode: BenchmarkMode.stress,
          stressDurationSeconds: 0,
        ),
      );
      expect(badErr, isNotNull);

      const validCfg = BenchmarkConfig(
        mode: BenchmarkMode.stress,
        stressWorkload: WorkloadKind.sha256,
        stressScope: CoreScope.multiCore,
        stressDurationSeconds: 5,
        multiCoreWorkerOverride: 2,
      );
      expect(engine.validateConfig(validCfg), isNull);

      engine.start(validCfg);
      expect(
        () => engine.start(validCfg),
        throwsA(isA<FfiEngineException>().having((e) => e.statusCode, 'code', 5)),
      );

      await Future<void>.delayed(const Duration(milliseconds: 150));
      engine.cancel();

      var status = engine.getStatus();
      for (var i = 0; i < 100 && status.isRunning; i++) {
        await Future<void>.delayed(const Duration(milliseconds: 20));
        status = engine.getStatus();
      }
      expect(status.isRunning, isFalse);

      final result = engine.getResult();
      expect(result.abiVersion, opentraceCAbiVersion);
      expect(result.finalState, EngineState.cancelled);
      expect(result.complete, isFalse);
      expect(result.warnings, isNotEmpty);
    } finally {
      engine.dispose();
    }
  });
}

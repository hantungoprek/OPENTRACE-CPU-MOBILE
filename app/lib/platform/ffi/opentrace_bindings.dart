import 'dart:ffi';
import 'package:ffi/ffi.dart';

const int opentraceCAbiVersion = 1;

final class OpentraceEngineHandle extends Opaque {}

final class OpentraceEngineCapabilitiesNative extends Struct {
  @Uint32()
  external int abiVersion;

  @Uint32()
  external int logicalProcessors;

  @Uint32()
  external int supportsQuick;

  @Uint32()
  external int supportsStandard;

  @Uint32()
  external int supportsStress;

  @Uint32()
  external int maxStressDurationSeconds;
}

final class OpentraceSystemSnapshotNative extends Struct {
  @Uint32()
  external int logicalProcessors;

  @Uint64()
  external int totalRamBytes;

  @Array(64)
  external Array<Uint8> osName;

  @Array(64)
  external Array<Uint8> osVersion;

  @Array(128)
  external Array<Uint8> cpuModel;

  @Array(32)
  external Array<Uint8> thermalStatus;
}

final class OpentraceBenchmarkConfigNative extends Struct {
  @Uint32()
  external int structSize;

  @Uint32()
  external int abiVersion;

  @Int32()
  external int mode;

  @Int32()
  external int stressWorkload;

  @Int32()
  external int stressScope;

  @Uint32()
  external int stressDurationSeconds;

  @Uint32()
  external int multiCoreWorkerOverride;
}

final class OpentraceBenchmarkStatusNative extends Struct {
  @Int32()
  external int state;

  @Int32()
  external int errorCode;

  @Double()
  external double progressFraction;

  @Uint32()
  external int activeWorkers;

  @Uint32()
  external int isRunning;

  @Array(128)
  external Array<Uint8> message;
}

final class OpentraceRunResultNative extends Struct {
  @Int32()
  external int workload;

  @Int32()
  external int coreScope;

  @Uint32()
  external int workerCount;

  @Uint32()
  external int valid;

  @Uint64()
  external int elapsedNs;

  @Uint64()
  external int totalOperations;

  @Double()
  external double throughputValue;

  @Double()
  external double secondaryThroughputValue;

  @Array(32)
  external Array<Uint8> throughputUnit;

  @Array(32)
  external Array<Uint8> secondaryUnit;

  @Array(128)
  external Array<Uint8> digestOrChecksum;
}

final class OpentracePhaseSummaryNative extends Struct {
  @Int32()
  external int workload;

  @Int32()
  external int coreScope;

  @Uint32()
  external int workerCount;

  @Uint32()
  external int validRunCount;

  @Uint32()
  external int officialMedianPublished;

  @Double()
  external double medianThroughput;

  @Double()
  external double minThroughput;

  @Double()
  external double maxThroughput;

  @Double()
  external double meanThroughput;

  @Double()
  external double cvPercent;

  @Double()
  external double medianSecondaryThroughput;

  @Array(32)
  external Array<Uint8> throughputUnit;

  @Array(32)
  external Array<Uint8> secondaryUnit;

  @Uint32()
  external int runCount;

  external Pointer<OpentraceRunResultNative> runs;
}

final class OpentraceStressSampleNative extends Struct {
  @Uint32()
  external int intervalIndex;

  @Uint64()
  external int elapsedNs;

  @Double()
  external double throughputValue;

  @Uint64()
  external int operationsInInterval;

  @Array(32)
  external Array<Uint8> throughputUnit;
}

final class OpentraceBenchmarkResultNative extends Struct {
  @Uint32()
  external int abiVersion;

  @Int32()
  external int mode;

  @Int32()
  external int finalState;

  @Int32()
  external int errorCode;

  @Uint32()
  external int complete;

  @Uint32()
  external int logicalProcessors;

  @Uint32()
  external int multiCoreWorkers;

  @Uint64()
  external int totalElapsedNs;

  @Double()
  external double estimatedDurationSeconds;

  @Array(64)
  external Array<Uint8> profileId;

  @Array(32)
  external Array<Uint8> profileVersion;

  @Array(64)
  external Array<Uint8> modeLabel;

  @Array(256)
  external Array<Uint8> errorMessage;

  @Uint32()
  external int warningCount;

  external Pointer<Pointer<Utf8>> warnings;

  @Uint32()
  external int phaseCount;

  external Pointer<OpentracePhaseSummaryNative> phases;

  @Uint32()
  external int stressSampleCount;

  external Pointer<OpentraceStressSampleNative> stressSamples;
}

class OpentraceBindings {
  OpentraceBindings(DynamicLibrary lib)
      : abiVersion = lib.lookupFunction<Uint32 Function(), int Function()>(
          'opentrace_engine_abi_version',
        ),
        create = lib.lookupFunction<
          Pointer<OpentraceEngineHandle> Function(),
          Pointer<OpentraceEngineHandle> Function()
        >('opentrace_engine_create'),
        destroy = lib.lookupFunction<
          Void Function(Pointer<OpentraceEngineHandle>),
          void Function(Pointer<OpentraceEngineHandle>)
        >('opentrace_engine_destroy'),
        getCapabilities = lib.lookupFunction<
          Int32 Function(
            Pointer<OpentraceEngineHandle>,
            Pointer<OpentraceEngineCapabilitiesNative>,
          ),
          int Function(
            Pointer<OpentraceEngineHandle>,
            Pointer<OpentraceEngineCapabilitiesNative>,
          )
        >('opentrace_engine_get_capabilities'),
        getSystemSnapshot = lib.lookupFunction<
          Int32 Function(
            Pointer<OpentraceEngineHandle>,
            Pointer<OpentraceSystemSnapshotNative>,
          ),
          int Function(
            Pointer<OpentraceEngineHandle>,
            Pointer<OpentraceSystemSnapshotNative>,
          )
        >('opentrace_engine_get_system_snapshot'),
        validateConfig = lib.lookupFunction<
          Int32 Function(
            Pointer<OpentraceEngineHandle>,
            Pointer<OpentraceBenchmarkConfigNative>,
            Pointer<Utf8>,
            Size,
          ),
          int Function(
            Pointer<OpentraceEngineHandle>,
            Pointer<OpentraceBenchmarkConfigNative>,
            Pointer<Utf8>,
            int,
          )
        >('opentrace_engine_validate_config'),
        start = lib.lookupFunction<
          Int32 Function(
            Pointer<OpentraceEngineHandle>,
            Pointer<OpentraceBenchmarkConfigNative>,
          ),
          int Function(
            Pointer<OpentraceEngineHandle>,
            Pointer<OpentraceBenchmarkConfigNative>,
          )
        >('opentrace_engine_start'),
        getStatus = lib.lookupFunction<
          Int32 Function(
            Pointer<OpentraceEngineHandle>,
            Pointer<OpentraceBenchmarkStatusNative>,
          ),
          int Function(
            Pointer<OpentraceEngineHandle>,
            Pointer<OpentraceBenchmarkStatusNative>,
          )
        >('opentrace_engine_get_status'),
        getResult = lib.lookupFunction<
          Int32 Function(
            Pointer<OpentraceEngineHandle>,
            Pointer<Pointer<OpentraceBenchmarkResultNative>>,
          ),
          int Function(
            Pointer<OpentraceEngineHandle>,
            Pointer<Pointer<OpentraceBenchmarkResultNative>>,
          )
        >('opentrace_engine_get_result'),
        releaseResult = lib.lookupFunction<
          Void Function(Pointer<OpentraceBenchmarkResultNative>),
          void Function(Pointer<OpentraceBenchmarkResultNative>)
        >('opentrace_engine_release_result'),
        cancel = lib.lookupFunction<
          Int32 Function(Pointer<OpentraceEngineHandle>),
          int Function(Pointer<OpentraceEngineHandle>)
        >('opentrace_engine_cancel'),
        interrupt = lib.lookupFunction<
          Int32 Function(Pointer<OpentraceEngineHandle>),
          int Function(Pointer<OpentraceEngineHandle>)
        >('opentrace_engine_interrupt');

  final int Function() abiVersion;
  final Pointer<OpentraceEngineHandle> Function() create;
  final void Function(Pointer<OpentraceEngineHandle>) destroy;
  final int Function(
    Pointer<OpentraceEngineHandle>,
    Pointer<OpentraceEngineCapabilitiesNative>,
  ) getCapabilities;
  final int Function(
    Pointer<OpentraceEngineHandle>,
    Pointer<OpentraceSystemSnapshotNative>,
  ) getSystemSnapshot;
  final int Function(
    Pointer<OpentraceEngineHandle>,
    Pointer<OpentraceBenchmarkConfigNative>,
    Pointer<Utf8>,
    int,
  ) validateConfig;
  final int Function(
    Pointer<OpentraceEngineHandle>,
    Pointer<OpentraceBenchmarkConfigNative>,
  ) start;
  final int Function(
    Pointer<OpentraceEngineHandle>,
    Pointer<OpentraceBenchmarkStatusNative>,
  ) getStatus;
  final int Function(
    Pointer<OpentraceEngineHandle>,
    Pointer<Pointer<OpentraceBenchmarkResultNative>>,
  ) getResult;
  final void Function(Pointer<OpentraceBenchmarkResultNative>) releaseResult;
  final int Function(Pointer<OpentraceEngineHandle>) cancel;
  final int Function(Pointer<OpentraceEngineHandle>) interrupt;
}

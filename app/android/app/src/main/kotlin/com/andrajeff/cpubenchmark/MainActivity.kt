package com.andrajeff.cpubenchmark

import android.app.ActivityManager
import android.content.Context
import android.os.Build
import android.os.PowerManager
import android.view.WindowManager
import io.flutter.embedding.android.FlutterActivity
import io.flutter.embedding.engine.FlutterEngine
import io.flutter.plugin.common.MethodChannel

class MainActivity : FlutterActivity() {
    companion object {
        private const val CHANNEL_NAME = "com.andrajeff.cpubenchmark/platform"
    }

    override fun configureFlutterEngine(flutterEngine: FlutterEngine) {
        super.configureFlutterEngine(flutterEngine)
        MethodChannel(flutterEngine.dartExecutor.binaryMessenger, CHANNEL_NAME)
            .setMethodCallHandler { call, result ->
                when (call.method) {
                    "getSystemSnapshot" -> result.success(readSystemSnapshot())
                    "setKeepScreenOn" -> {
                        val enabled = call.argument<Boolean>("enabled") ?: false
                        setKeepScreenOn(enabled)
                        result.success(null)
                    }
                    else -> result.notImplemented()
                }
            }
    }

    private fun readSystemSnapshot(): Map<String, Any> {
        val osVersion = "Android ${Build.VERSION.RELEASE} (API ${Build.VERSION.SDK_INT})"
        val deviceModel = "${Build.MANUFACTURER} ${Build.MODEL}".trim().ifEmpty { "Unavailable" }
        val architecture = Build.SUPPORTED_ABIS.firstOrNull()?.ifEmpty { null } ?: "Unavailable"
        val cpuModel = readCpuModel()
        val logicalProcessors = Runtime.getRuntime().availableProcessors().coerceAtLeast(1)
        val totalRamBytes = readTotalRamBytes()
        val (thermalStatus, thermalSeverity) = readThermalStatus()

        return mapOf(
            "osName" to "Android",
            "osVersion" to osVersion,
            "deviceModel" to deviceModel,
            "architecture" to architecture,
            "cpuModel" to cpuModel,
            "logicalProcessors" to logicalProcessors,
            "totalRamBytes" to totalRamBytes,
            "thermalStatus" to thermalStatus,
            "thermalSeverity" to thermalSeverity,
        )
    }

    private fun readCpuModel(): String {
        return try {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
                val soc = Build.SOC_MODEL
                if (!soc.isNullOrBlank() && soc != Build.UNKNOWN) {
                    return soc
                }
            }
            val hardware = Build.HARDWARE
            if (!hardware.isNullOrBlank() && hardware != Build.UNKNOWN) {
                hardware
            } else {
                "Unavailable"
            }
        } catch (_: Throwable) {
            "Unavailable"
        }
    }

    private fun readTotalRamBytes(): Long {
        return try {
            val am = getSystemService(Context.ACTIVITY_SERVICE) as? ActivityManager ?: return 0L
            val info = ActivityManager.MemoryInfo()
            am.getMemoryInfo(info)
            info.totalMem.coerceAtLeast(0L)
        } catch (_: Throwable) {
            0L
        }
    }

    private fun readThermalStatus(): Pair<String, Int> {
        return try {
            val pm = getSystemService(Context.POWER_SERVICE) as? PowerManager
                ?: return Pair("Unavailable", -1)
            val status = pm.currentThermalStatus
            val label = when (status) {
                PowerManager.THERMAL_STATUS_NONE -> "none"
                PowerManager.THERMAL_STATUS_LIGHT -> "light"
                PowerManager.THERMAL_STATUS_MODERATE -> "moderate"
                PowerManager.THERMAL_STATUS_SEVERE -> "severe"
                PowerManager.THERMAL_STATUS_CRITICAL -> "critical"
                PowerManager.THERMAL_STATUS_EMERGENCY -> "emergency"
                PowerManager.THERMAL_STATUS_SHUTDOWN -> "shutdown"
                else -> "Unavailable"
            }
            val severity = if (label == "Unavailable") -1 else status
            Pair(label, severity)
        } catch (_: Throwable) {
            Pair("Unavailable", -1)
        }
    }

    private fun setKeepScreenOn(enabled: Boolean) {
        runOnUiThread {
            if (enabled) {
                window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
            } else {
                window.clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
            }
        }
    }
}

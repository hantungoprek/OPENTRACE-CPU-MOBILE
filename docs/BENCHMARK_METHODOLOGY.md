# Benchmark Methodology

**Mobile Profile ID:** `opentrace_mobile_v1`  
**Mobile Profile Version:** `1.0.0`

OPENTRACE CPU Mobile reports **raw metrics only**. It does **not** compute an aggregate or combined score across workloads, and mobile results must not be treated as directly equivalent to desktop results.

## Workloads

| Workload | Parameters | Metric | Unit | Validation |
|---|---|---|---|---|
| Sieve of Eratosthenes | Limit `50,000,000`, segmented `128 KiB` buffer | Completed iterations | `iterations/s` | Exact prime count (`3,001,134`) |
| Matrix Multiplication | FP64 (`double`), `512 x 512`, row-major, deterministic `SplitMix64` seed, `2 FLOP` convention | Floating-point throughput | `GFLOPS` | Exact dot-product spot checks (`1e-9` tolerance) + finite check |
| SHA-256 (Portable) | Pure portable C++20 FIPS 180-4, `1 MiB` deterministic stream per worker, no hardware SHA extensions | Data & digest throughput | `MB/s` and `hashes/s` | Known FIPS 180-4 vectors (`""`, `"abc"`, 448-bit) + cross-worker digest agreement |

## Modes and Schedules

### Quick Test (`Quick / Informational`)
- Warm-up: `2 s` per workload/scope
- Single-core: `10 s` x 1 run (`1` worker)
- Multi-core: `10 s` x 1 run (auto logical processors)
- Official 3-run median is **not** published.

### Standard Benchmark (`Standard / Official`)
- Warm-up: `3 s` per workload/scope
- Single-core: `15 s` x 3 runs (`1` worker)
- Break between single-core and multi-core: `10 s`
- Multi-core: `30 s` x 3 runs (auto logical processors)
- Cooldown between workloads: `15 s`
- Primary statistic: median from **3 valid runs**. Phases with fewer than 3 valid runs do **not** publish an official median.

### Stress Test (`Stress / Informational`)
- Default workload: Matrix Multiplication FP64 (selectable)
- Default and maximum duration: `15 minutes` (`900 s`)
- Manual start only; cooperative cancellation required
- Output: throughput samples per interval (`1 s`)

## Measurement Integrity
- Timing uses `std::chrono::steady_clock` (monotonic).
- Setup, allocation, warm-up, and validation are excluded from timed compute sections.
- Cancellation or lifecycle interruption marks the run incomplete/invalid.

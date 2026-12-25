#include "benchmark/benchmark_engine.hpp"
#include "benchmark/workloads/matrix_workload.hpp"
#include "benchmark/workloads/sha256_workload.hpp"
#include "benchmark/workloads/sieve_workload.hpp"

#include <cassert>
#include <cstring>
#include <iostream>
#include <string>

namespace {

void test_sieve_single_and_multi_worker() {
  opentrace::BenchmarkEngine engine;

  // Baseline 50,000,000 limit with multi-worker partitioning.
  {
    opentrace::SieveWorkload sieve;
    opentrace::BenchmarkConfig cfg;
    cfg.mode = opentrace::BenchmarkMode::Quick;
    cfg.workload = opentrace::WorkloadKind::Sieve;
    cfg.core_scope = opentrace::CoreScope::MultiCore;
    cfg.worker_count = 4;

    const auto res = engine.run_sync(cfg, sieve);
    assert(res.final_state == opentrace::EngineState::Completed);
    assert(res.valid);
    assert(res.runs.size() == 1);
    assert(res.runs[0].total_operations == 1);
    assert(res.runs[0].digest_or_checksum == "primes=3001134");
  }

  // Single-worker exact prime count check (1,000,000 -> 78,498 primes).
  {
    opentrace::SieveWorkload sieve_1m(1'000'000ULL, 78'498ULL);
    opentrace::BenchmarkConfig cfg;
    cfg.mode = opentrace::BenchmarkMode::Quick;
    cfg.workload = opentrace::WorkloadKind::Sieve;
    cfg.core_scope = opentrace::CoreScope::SingleCore;
    cfg.worker_count = 1;

    const auto res = engine.run_sync(cfg, sieve_1m);
    assert(res.final_state == opentrace::EngineState::Completed);
    assert(res.valid);
    assert(res.runs[0].digest_or_checksum == "primes=78498");
  }
}

void test_matrix_single_and_multi_worker() {
  opentrace::BenchmarkEngine engine;

  // Single-worker smaller matrix (128x128) + multi-worker baseline (512x512).
  std::string single_sum;
  {
    opentrace::MatrixWorkload mat(128U);
    opentrace::BenchmarkConfig cfg;
    cfg.mode = opentrace::BenchmarkMode::Quick;
    cfg.workload = opentrace::WorkloadKind::MatrixFp64;
    cfg.core_scope = opentrace::CoreScope::SingleCore;
    cfg.worker_count = 1;

    const auto res = engine.run_sync(cfg, mat);
    assert(res.final_state == opentrace::EngineState::Completed);
    assert(res.valid);
    assert(res.runs[0].total_operations == 2ULL * 128ULL * 128ULL * 128ULL);
    single_sum = res.runs[0].digest_or_checksum;
  }

  // Multi-worker 128x128 must match single-worker checksum deterministically.
  {
    opentrace::MatrixWorkload mat(128U);
    opentrace::BenchmarkConfig cfg;
    cfg.mode = opentrace::BenchmarkMode::Quick;
    cfg.workload = opentrace::WorkloadKind::MatrixFp64;
    cfg.core_scope = opentrace::CoreScope::MultiCore;
    cfg.worker_count = 4;

    const auto res = engine.run_sync(cfg, mat);
    assert(res.final_state == opentrace::EngineState::Completed);
    assert(res.valid);
    assert(res.runs[0].digest_or_checksum == single_sum);
  }

  // Baseline 512x512 multi-worker check.
  {
    opentrace::MatrixWorkload mat;
    opentrace::BenchmarkConfig cfg;
    cfg.mode = opentrace::BenchmarkMode::Quick;
    cfg.workload = opentrace::WorkloadKind::MatrixFp64;
    cfg.core_scope = opentrace::CoreScope::MultiCore;
    cfg.worker_count = 4;

    const auto res = engine.run_sync(cfg, mat);
    assert(res.final_state == opentrace::EngineState::Completed);
    assert(res.valid);
    assert(res.runs[0].total_operations == 2ULL * 512ULL * 512ULL * 512ULL);
    assert(res.runs[0].throughput_unit == "GFLOPS");
    assert(res.runs[0].throughput_value > 0.0);
  }
}

void test_sha256_vectors_and_workers() {
  // Verify known FIPS 180-4 test vectors directly.
  {
    const auto d_empty = opentrace::Sha256Workload::hash_bytes(nullptr, 0);
    assert(opentrace::Sha256Workload::to_hex(d_empty) ==
           "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");

    const char* abc = "abc";
    const auto d_abc = opentrace::Sha256Workload::hash_bytes(
        reinterpret_cast<const std::uint8_t*>(abc), std::strlen(abc));
    assert(opentrace::Sha256Workload::to_hex(d_abc) ==
           "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  }

  opentrace::BenchmarkEngine engine;
  std::string digest_single;
  {
    opentrace::Sha256Workload sha;
    opentrace::BenchmarkConfig cfg;
    cfg.mode = opentrace::BenchmarkMode::Quick;
    cfg.workload = opentrace::WorkloadKind::Sha256;
    cfg.core_scope = opentrace::CoreScope::SingleCore;
    cfg.worker_count = 1;

    const auto res = engine.run_sync(cfg, sha);
    assert(res.final_state == opentrace::EngineState::Completed);
    assert(res.valid);
    assert(res.runs[0].total_operations == 1024ULL * 1024ULL);
    assert(res.runs[0].throughput_unit == "MB/s");
    digest_single = res.runs[0].digest_or_checksum;
  }

  {
    opentrace::Sha256Workload sha;
    opentrace::BenchmarkConfig cfg;
    cfg.mode = opentrace::BenchmarkMode::Quick;
    cfg.workload = opentrace::WorkloadKind::Sha256;
    cfg.core_scope = opentrace::CoreScope::MultiCore;
    cfg.worker_count = 4;

    const auto res = engine.run_sync(cfg, sha);
    assert(res.final_state == opentrace::EngineState::Completed);
    assert(res.valid);
    assert(res.runs[0].total_operations == 4ULL * 1024ULL * 1024ULL);
    assert(res.runs[0].digest_or_checksum == digest_single);
  }
}

}  // namespace

int main() {
  test_sieve_single_and_multi_worker();
  test_matrix_single_and_multi_worker();
  test_sha256_vectors_and_workers();

  std::cout << "opentrace_workload_tests: all tests passed\n";
  return 0;
}

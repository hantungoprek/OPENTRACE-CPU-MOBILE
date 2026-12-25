#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "benchmark/workload.hpp"

namespace opentrace {

/// Segmented Sieve of Eratosthenes workload (default limit: 50,000,000).
class SieveWorkload final : public IWorkload {
 public:
  static constexpr std::uint64_t kDefaultLimit = 50'000'000ULL;
  static constexpr std::uint64_t kDefaultExpectedPrimes = 3'001'134ULL;

  explicit SieveWorkload(
      std::uint64_t limit = kDefaultLimit,
      std::uint64_t expected_primes = kDefaultExpectedPrimes) noexcept;

  [[nodiscard]] WorkloadKind kind() const noexcept override {
    return WorkloadKind::Sieve;
  }

  [[nodiscard]] const char* name() const noexcept override {
    return "sieve_of_eratosthenes";
  }

  [[nodiscard]] const char* throughput_unit() const noexcept override {
    return "iterations/s";
  }

  bool prepare(std::uint32_t worker_count, std::string& error_out) override;
  bool warmup(CancellationToken& token, std::string& error_out) override;
  bool run_worker(std::uint32_t worker_index,
                  CancellationToken& token,
                  WorkerRunOutput& output,
                  std::string& error_out) override;
  bool validate(const std::vector<WorkerRunOutput>& outputs,
                std::string& digest_or_checksum_out,
                std::string& error_out) override;
  void cleanup() noexcept override;

  [[nodiscard]] std::uint64_t limit() const noexcept { return limit_; }

 private:
  struct WorkerRange {
    std::uint64_t start = 0;
    std::uint64_t end = 0;
    std::vector<std::uint8_t> segment_flags;
  };

  std::uint64_t limit_;
  std::uint64_t expected_primes_;
  std::vector<std::uint32_t> base_primes_;
  std::vector<WorkerRange> worker_ranges_;
};

}  // namespace opentrace

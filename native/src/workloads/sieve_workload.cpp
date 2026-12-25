#include "benchmark/workloads/sieve_workload.hpp"

#include <algorithm>
#include <cmath>
#include <new>

namespace opentrace {

namespace {

constexpr std::uint64_t kSegmentSize = 131'072ULL;  // 128 KiB L2-friendly segment
volatile std::uint64_t g_sieve_sink = 0;

}  // namespace

SieveWorkload::SieveWorkload(std::uint64_t limit,
                             std::uint64_t expected_primes) noexcept
    : limit_(limit), expected_primes_(expected_primes) {}

bool SieveWorkload::prepare(std::uint32_t worker_count,
                            std::string& error_out) {
  cleanup();
  if (worker_count == 0 || limit_ < 2) {
    error_out = "Invalid sieve configuration.";
    return false;
  }

  try {
    const auto sqrt_limit =
        static_cast<std::uint32_t>(std::sqrt(static_cast<double>(limit_)));
    std::vector<std::uint8_t> is_prime(sqrt_limit + 1, 1);
    is_prime[0] = 0;
    is_prime[1] = 0;
    for (std::uint32_t p = 2; p * p <= sqrt_limit; ++p) {
      if (is_prime[p]) {
        for (std::uint32_t m = p * p; m <= sqrt_limit; m += p) {
          is_prime[m] = 0;
        }
      }
    }
    for (std::uint32_t p = 2; p <= sqrt_limit; ++p) {
      if (is_prime[p]) {
        base_primes_.push_back(p);
      }
    }

    worker_ranges_.resize(worker_count);
    const std::uint64_t total_span = limit_ - 2 + 1;
    const std::uint64_t chunk = total_span / worker_count;
    const std::uint64_t rem = total_span % worker_count;

    std::uint64_t cursor = 2;
    for (std::uint32_t i = 0; i < worker_count; ++i) {
      const std::uint64_t len = chunk + (i < rem ? 1ULL : 0ULL);
      worker_ranges_[i].start = cursor;
      worker_ranges_[i].end = (len > 0) ? (cursor + len - 1) : (cursor - 1);
      worker_ranges_[i].segment_flags.resize(kSegmentSize, 1);
      cursor += len;
    }
  } catch (const std::bad_alloc&) {
    cleanup();
    error_out = "Failed to allocate segmented sieve buffers.";
    return false;
  }

  return true;
}

bool SieveWorkload::warmup(CancellationToken& token,
                           std::string& /*error_out*/) {
  // Small untimed warm-up pass over 100,000 integers.
  constexpr std::uint64_t kWarmupLimit = 100'000ULL;
  std::vector<std::uint8_t> buf(kWarmupLimit + 1, 1);
  buf[0] = 0;
  buf[1] = 0;
  for (std::uint64_t p = 2; p * p <= kWarmupLimit; ++p) {
    if (token.is_stop_requested()) {
      return false;
    }
    if (buf[p]) {
      for (std::uint64_t m = p * p; m <= kWarmupLimit; m += p) {
        buf[m] = 0;
      }
    }
  }
  std::uint64_t count = 0;
  for (std::uint64_t i = 2; i <= kWarmupLimit; ++i) {
    count += buf[i];
  }
  g_sieve_sink = count;
  return !token.is_stop_requested();
}

bool SieveWorkload::run_worker(std::uint32_t worker_index,
                               CancellationToken& token,
                               WorkerRunOutput& output,
                               std::string& error_out) {
  if (worker_index >= worker_ranges_.size()) {
    error_out = "Worker index out of range for sieve.";
    return false;
  }

  auto& range = worker_ranges_[worker_index];
  output.worker_index = worker_index;
  output.operations_count = 0;
  output.checksum = 0;

  if (range.start > range.end) {
    output.operations_count = (worker_index == 0) ? 1ULL : 0ULL;
    return true;
  }

  std::uint64_t prime_count = 0;
  auto& flags = range.segment_flags;

  for (std::uint64_t low = range.start; low <= range.end;
       low += kSegmentSize) {
    if (token.is_stop_requested()) {
      return false;
    }
    const std::uint64_t high =
        std::min(range.end, low + kSegmentSize - 1);
    const std::uint64_t seg_len = high - low + 1;
    std::fill_n(flags.begin(), seg_len, static_cast<std::uint8_t>(1));

    for (const std::uint32_t p32 : base_primes_) {
      const std::uint64_t p = p32;
      const std::uint64_t p_sq = p * p;
      if (p_sq > high) {
        break;
      }
      std::uint64_t first = ((low + p - 1) / p) * p;
      if (first < p_sq) {
        first = p_sq;
      }
      for (std::uint64_t m = first; m <= high; m += p) {
        flags[m - low] = 0;
      }
    }

    for (std::uint64_t i = 0; i < seg_len; ++i) {
      prime_count += flags[i];
    }
  }

  g_sieve_sink = prime_count;
  output.operations_count = (worker_index == 0) ? 1ULL : 0ULL;
  output.checksum = prime_count;
  return true;
}

bool SieveWorkload::validate(const std::vector<WorkerRunOutput>& outputs,
                             std::string& digest_or_checksum_out,
                             std::string& error_out) {
  if (outputs.size() != worker_ranges_.size()) {
    error_out = "Sieve worker output count mismatch.";
    return false;
  }
  std::uint64_t total_primes = 0;
  for (const auto& out : outputs) {
    total_primes += out.checksum;
  }
  digest_or_checksum_out = "primes=" + std::to_string(total_primes);
  if (total_primes != expected_primes_) {
    error_out = "Sieve prime count mismatch: expected " +
                std::to_string(expected_primes_) + ", got " +
                std::to_string(total_primes);
    return false;
  }
  return true;
}

void SieveWorkload::cleanup() noexcept {
  base_primes_.clear();
  base_primes_.shrink_to_fit();
  worker_ranges_.clear();
  worker_ranges_.shrink_to_fit();
}

}  // namespace opentrace

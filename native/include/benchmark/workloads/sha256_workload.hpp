#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "benchmark/workload.hpp"

namespace opentrace {

/// Pure portable C++20 SHA-256 workload (no hardware acceleration intrinsics).
/// Default stream buffer: 1 MiB (1,048,576 bytes) deterministic synthetic input.
class Sha256Workload final : public IWorkload {
 public:
  static constexpr std::size_t kDefaultBufferBytes = 1024U * 1024U;
  using Digest = std::array<std::uint8_t, 32>;

  explicit Sha256Workload(
      std::size_t buffer_bytes = kDefaultBufferBytes) noexcept;

  [[nodiscard]] WorkloadKind kind() const noexcept override {
    return WorkloadKind::Sha256;
  }

  [[nodiscard]] const char* name() const noexcept override {
    return "sha256_portable";
  }

  [[nodiscard]] const char* throughput_unit() const noexcept override {
    return "MB/s";
  }

  [[nodiscard]] double throughput_divisor() const noexcept override {
    return 1'000'000.0;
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

  /// Pure portable FIPS 180-4 SHA-256 over an arbitrary byte buffer.
  [[nodiscard]] static Digest hash_bytes(const std::uint8_t* data,
                                         std::size_t len,
                                         CancellationToken* token = nullptr,
                                         bool* cancelled_out = nullptr);

  [[nodiscard]] static std::string to_hex(const Digest& digest);

 private:
  std::size_t buffer_bytes_;
  std::vector<std::vector<std::uint8_t>> worker_buffers_;
  std::vector<Digest> worker_digests_;
};

}  // namespace opentrace

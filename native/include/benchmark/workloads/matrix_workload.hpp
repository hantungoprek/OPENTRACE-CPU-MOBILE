#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "benchmark/workload.hpp"

namespace opentrace {

/// Row-major FP64 Matrix Multiplication workload (C = A * B, default 512x512).
/// Storage layout: row-major flat std::vector<double> of size N * N.
class MatrixWorkload final : public IWorkload {
 public:
  static constexpr std::uint32_t kDefaultDimension = 512U;

  explicit MatrixWorkload(std::uint32_t dimension = kDefaultDimension) noexcept;

  [[nodiscard]] WorkloadKind kind() const noexcept override {
    return WorkloadKind::MatrixFp64;
  }

  [[nodiscard]] const char* name() const noexcept override {
    return "matrix_multiplication_fp64";
  }

  [[nodiscard]] const char* throughput_unit() const noexcept override {
    return "GFLOPS";
  }

  [[nodiscard]] double throughput_divisor() const noexcept override {
    return 1'000'000'000.0;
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

  [[nodiscard]] std::uint32_t dimension() const noexcept { return n_; }

 private:
  std::uint32_t n_;
  std::vector<double> a_;
  std::vector<double> b_;
  std::vector<double> c_;
  std::vector<std::pair<std::uint32_t, std::uint32_t>> row_ranges_;
};

}  // namespace opentrace

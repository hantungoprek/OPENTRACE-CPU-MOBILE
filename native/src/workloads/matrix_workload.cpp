#include "benchmark/workloads/matrix_workload.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <new>
#include <sstream>

namespace opentrace {

namespace {

constexpr std::uint64_t kDeterministicSeed = 0x4F50454E54524143ULL;
volatile double g_matrix_sink = 0.0;

std::uint64_t splitmix64(std::uint64_t& state) noexcept {
  state += 0x9E3779B97F4A7C15ULL;
  std::uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
  return z ^ (z >> 31);
}

double next_unit_double(std::uint64_t& state) noexcept {
  const std::uint64_t r = splitmix64(state);
  // Map 53 bits to [-1.0, 1.0].
  const double unit =
      static_cast<double>(r >> 11) / static_cast<double>(1ULL << 53);
  return unit * 2.0 - 1.0;
}

}  // namespace

MatrixWorkload::MatrixWorkload(std::uint32_t dimension) noexcept
    : n_(dimension) {}

bool MatrixWorkload::prepare(std::uint32_t worker_count,
                             std::string& error_out) {
  cleanup();
  if (worker_count == 0 || n_ == 0) {
    error_out = "Invalid matrix configuration.";
    return false;
  }

  try {
    const std::size_t total = static_cast<std::size_t>(n_) * n_;
    a_.resize(total);
    b_.resize(total);
    c_.assign(total, 0.0);

    std::uint64_t rng = kDeterministicSeed;
    for (std::size_t i = 0; i < total; ++i) {
      a_[i] = next_unit_double(rng);
    }
    for (std::size_t i = 0; i < total; ++i) {
      b_[i] = next_unit_double(rng);
    }

    row_ranges_.resize(worker_count);
    const std::uint32_t base_rows = n_ / worker_count;
    const std::uint32_t rem = n_ % worker_count;
    std::uint32_t cursor = 0;
    for (std::uint32_t w = 0; w < worker_count; ++w) {
      const std::uint32_t rows = base_rows + (w < rem ? 1U : 0U);
      row_ranges_[w] = {cursor, cursor + rows};
      cursor += rows;
    }
  } catch (const std::bad_alloc&) {
    cleanup();
    error_out = "Failed to allocate FP64 matrix buffers.";
    return false;
  }

  return true;
}

bool MatrixWorkload::warmup(CancellationToken& token,
                            std::string& /*error_out*/) {
  // Small 64x64 untimed warm-up multiplication.
  constexpr std::uint32_t kW = 64U;
  std::vector<double> wa(kW * kW, 0.5);
  std::vector<double> wb(kW * kW, 0.25);
  std::vector<double> wc(kW * kW, 0.0);
  for (std::uint32_t i = 0; i < kW; ++i) {
    if (token.is_stop_requested()) {
      return false;
    }
    for (std::uint32_t k = 0; k < kW; ++k) {
      const double a_ik = wa[i * kW + k];
      for (std::uint32_t j = 0; j < kW; ++j) {
        wc[i * kW + j] += a_ik * wb[k * kW + j];
      }
    }
  }
  g_matrix_sink = wc[0];
  return !token.is_stop_requested();
}

bool MatrixWorkload::run_worker(std::uint32_t worker_index,
                                CancellationToken& token,
                                WorkerRunOutput& output,
                                std::string& error_out) {
  if (worker_index >= row_ranges_.size()) {
    error_out = "Worker index out of range for matrix workload.";
    return false;
  }

  const auto [row_start, row_end] = row_ranges_[worker_index];
  output.worker_index = worker_index;
  output.operations_count = 0;
  output.checksum = 0;

  if (row_start >= row_end) {
    return true;
  }

  const std::size_t n = n_;
  for (std::uint32_t i = row_start; i < row_end; ++i) {
    if (token.is_stop_requested()) {
      return false;
    }
    double* c_row = c_.data() + static_cast<std::size_t>(i) * n;
    std::fill_n(c_row, n, 0.0);
    const double* a_row = a_.data() + static_cast<std::size_t>(i) * n;
    for (std::size_t k = 0; k < n; ++k) {
      const double a_ik = a_row[k];
      const double* b_row = b_.data() + k * n;
      for (std::size_t j = 0; j < n; ++j) {
        c_row[j] += a_ik * b_row[j];
      }
    }
  }

  const std::size_t rows = row_end - row_start;
  output.operations_count =
      static_cast<std::uint64_t>(rows) * n * n * 2ULL;

  const double sample =
      c_[static_cast<std::size_t>(row_start) * n] +
      c_[static_cast<std::size_t>(row_end - 1) * n + (n - 1)];
  g_matrix_sink = sample;
  std::uint64_t bits = 0;
  std::memcpy(&bits, &sample, sizeof(bits));
  output.checksum = bits;
  return true;
}

bool MatrixWorkload::validate(const std::vector<WorkerRunOutput>& outputs,
                              std::string& digest_or_checksum_out,
                              std::string& error_out) {
  if (outputs.size() != row_ranges_.size()) {
    error_out = "Matrix worker output count mismatch.";
    return false;
  }

  const std::size_t n = n_;
  if (c_.size() != n * n) {
    error_out = "Matrix result buffer size invalid.";
    return false;
  }

  // Spot-check exact dot products against C[i, j] with numerical tolerance.
  constexpr double kTolerance = 1e-9;
  const std::uint32_t sample_coords[3][2] = {
      {0, 0},
      {n_ / 2, n_ / 2},
      {n_ - 1, n_ - 1},
  };

  for (const auto& coord : sample_coords) {
    const std::size_t row = coord[0];
    const std::size_t col = coord[1];
    double expected = 0.0;
    for (std::size_t k = 0; k < n; ++k) {
      expected += a_[row * n + k] * b_[k * n + col];
    }
    const double actual = c_[row * n + col];
    if (!std::isfinite(actual) || std::abs(actual - expected) > kTolerance) {
      error_out = "Matrix numerical validation failed at (" +
                  std::to_string(row) + "," + std::to_string(col) + ").";
      return false;
    }
  }

  double sum = 0.0;
  for (const double val : c_) {
    if (!std::isfinite(val)) {
      error_out = "Non-finite value in matrix result.";
      return false;
    }
    sum += val;
  }

  std::ostringstream oss;
  oss << "sum=" << std::fixed << std::setprecision(6) << sum;
  digest_or_checksum_out = oss.str();
  return true;
}

void MatrixWorkload::cleanup() noexcept {
  a_.clear();
  a_.shrink_to_fit();
  b_.clear();
  b_.shrink_to_fit();
  c_.clear();
  c_.shrink_to_fit();
  row_ranges_.clear();
  row_ranges_.shrink_to_fit();
}

}  // namespace opentrace

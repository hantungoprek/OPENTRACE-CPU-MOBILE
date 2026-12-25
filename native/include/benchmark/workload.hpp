#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "benchmark/cancellation_token.hpp"
#include "benchmark/types.hpp"

namespace opentrace {

/// Abstract interface implemented by all CPU benchmark workloads.
/// Preparation and validation are separated from timed compute execution.
class IWorkload {
 public:
  virtual ~IWorkload() = default;

  [[nodiscard]] virtual WorkloadKind kind() const noexcept = 0;
  [[nodiscard]] virtual const char* name() const noexcept = 0;
  [[nodiscard]] virtual const char* throughput_unit() const noexcept = 0;
  [[nodiscard]] virtual double throughput_divisor() const noexcept {
    return 1.0;
  }

  /// Allocates and initializes deterministic inputs outside the timed section.
  virtual bool prepare(std::uint32_t worker_count, std::string& error_out) = 0;

  /// Runs untimed warm-up iterations, respecting cancellation.
  virtual bool warmup(CancellationToken& token, std::string& error_out) = 0;

  /// Executes the timed compute section for a single worker index.
  virtual bool run_worker(std::uint32_t worker_index,
                          CancellationToken& token,
                          WorkerRunOutput& output,
                          std::string& error_out) = 0;

  /// Validates deterministic outputs outside the timed section.
  virtual bool validate(const std::vector<WorkerRunOutput>& outputs,
                        std::string& digest_or_checksum_out,
                        std::string& error_out) = 0;

  /// Releases workload buffers. Must be safe to call multiple times.
  virtual void cleanup() noexcept = 0;
};

}  // namespace opentrace

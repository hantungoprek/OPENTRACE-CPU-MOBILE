#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "benchmark/cancellation_token.hpp"
#include "benchmark/types.hpp"

namespace opentrace {

struct WorkerExecutionReport {
  ErrorCode error_code = ErrorCode::None;
  std::string error_message;
  std::uint64_t wall_elapsed_ns = 0;
  std::vector<WorkerRunOutput> outputs;
};

/// Launches and joins worker threads with synchronized start and safe cleanup.
class WorkerManager {
 public:
  using WorkerTask = std::function<bool(std::uint32_t worker_index,
                                        CancellationToken& token,
                                        WorkerRunOutput& output,
                                        std::string& error_out)>;

  [[nodiscard]] static std::uint32_t logical_processor_count() noexcept;

  /// Runs `worker_count` workers concurrently and joins all of them before returning.
  WorkerExecutionReport run_parallel(std::uint32_t worker_count,
                                     CancellationToken& token,
                                     const WorkerTask& task) const;
};

}  // namespace opentrace

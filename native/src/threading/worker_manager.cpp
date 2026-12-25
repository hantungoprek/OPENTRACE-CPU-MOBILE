#include "benchmark/worker_manager.hpp"

#include <algorithm>
#include <condition_variable>
#include <exception>
#include <mutex>
#include <new>
#include <system_error>
#include <thread>

#include "benchmark/monotonic_timer.hpp"

namespace opentrace {

namespace {

class StartGate {
 public:
  explicit StartGate(std::uint32_t expected_ready) noexcept
      : expected_ready_(expected_ready) {}

  void arrive_and_wait_for_go() {
    std::unique_lock<std::mutex> lock(mutex_);
    ++ready_count_;
    cv_ready_.notify_all();
    cv_go_.wait(lock, [this]() { return go_ || aborted_; });
  }

  void wait_all_ready_then_release(MonotonicTimer& timer) {
    std::unique_lock<std::mutex> lock(mutex_);
    cv_ready_.wait(lock, [this]() {
      return ready_count_ >= expected_ready_ || aborted_;
    });
    if (!aborted_) {
      timer.start();
      go_ = true;
    }
    cv_go_.notify_all();
  }

  void abort() noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    aborted_ = true;
    cv_ready_.notify_all();
    cv_go_.notify_all();
  }

  [[nodiscard]] bool was_aborted() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return aborted_;
  }

 private:
  mutable std::mutex mutex_;
  std::condition_variable cv_ready_;
  std::condition_variable cv_go_;
  std::uint32_t expected_ready_ = 0;
  std::uint32_t ready_count_ = 0;
  bool go_ = false;
  bool aborted_ = false;
};

}  // namespace

std::uint32_t WorkerManager::logical_processor_count() noexcept {
  const unsigned int count = std::thread::hardware_concurrency();
  return count == 0 ? 1U : static_cast<std::uint32_t>(count);
}

WorkerExecutionReport WorkerManager::run_parallel(
    std::uint32_t worker_count,
    CancellationToken& token,
    const WorkerTask& task) const {
  WorkerExecutionReport report;
  if (worker_count == 0 || !task) {
    report.error_code = ErrorCode::InvalidConfig;
    report.error_message = "Worker count must be >= 1 and task must be valid.";
    return report;
  }

  report.outputs.resize(worker_count);
  std::vector<ErrorCode> worker_errors(worker_count, ErrorCode::None);
  std::vector<std::string> worker_messages(worker_count);
  std::vector<std::thread> threads;
  threads.reserve(worker_count);

  StartGate gate(worker_count);
  MonotonicTimer wall_timer;

  try {
    for (std::uint32_t idx = 0; idx < worker_count; ++idx) {
      threads.emplace_back([&, idx]() {
        WorkerRunOutput local_out;
        local_out.worker_index = idx;
        std::string local_err;
        try {
          gate.arrive_and_wait_for_go();
          if (gate.was_aborted()) {
            return;
          }
          MonotonicTimer worker_timer;
          worker_timer.start();
          const bool ok = task(idx, token, local_out, local_err);
          worker_timer.stop();
          if (local_out.elapsed_ns == 0) {
            local_out.elapsed_ns = worker_timer.elapsed_ns();
          }
          local_out.completed = ok && !token.is_stop_requested();
          if (!ok && !token.is_stop_requested()) {
            worker_errors[idx] = ErrorCode::UnexpectedException;
            worker_messages[idx] =
                local_err.empty() ? "Worker execution failed." : local_err;
          }
          report.outputs[idx] = local_out;
        } catch (const std::bad_alloc& e) {
          worker_errors[idx] = ErrorCode::AllocationFailed;
          worker_messages[idx] = e.what();
          token.request_cancel();
        } catch (const std::exception& e) {
          worker_errors[idx] = ErrorCode::UnexpectedException;
          worker_messages[idx] = e.what();
          token.request_cancel();
        } catch (...) {
          worker_errors[idx] = ErrorCode::UnexpectedException;
          worker_messages[idx] = "Unknown native exception in worker thread.";
          token.request_cancel();
        }
      });
    }
  } catch (const std::system_error& e) {
    gate.abort();
    token.request_cancel();
    for (auto& t : threads) {
      if (t.joinable()) {
        t.join();
      }
    }
    report.error_code = ErrorCode::WorkerCreationFailed;
    report.error_message = e.what();
    return report;
  } catch (...) {
    gate.abort();
    token.request_cancel();
    for (auto& t : threads) {
      if (t.joinable()) {
        t.join();
      }
    }
    report.error_code = ErrorCode::WorkerCreationFailed;
    report.error_message = "Failed to spawn worker threads.";
    return report;
  }

  gate.wait_all_ready_then_release(wall_timer);

  for (auto& t : threads) {
    if (t.joinable()) {
      t.join();
    }
  }
  wall_timer.stop();
  report.wall_elapsed_ns = wall_timer.elapsed_ns();

  for (std::uint32_t idx = 0; idx < worker_count; ++idx) {
    if (worker_errors[idx] != ErrorCode::None) {
      report.error_code = worker_errors[idx];
      report.error_message = worker_messages[idx];
      break;
    }
  }

  return report;
}

}  // namespace opentrace

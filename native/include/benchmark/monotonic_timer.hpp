#pragma once

#include <chrono>
#include <cstdint>

namespace opentrace {

/// Monotonic high-resolution timer backed by std::chrono::steady_clock.
class MonotonicTimer {
 public:
  using Clock = std::chrono::steady_clock;

  static std::uint64_t now_ns() noexcept;

  void start() noexcept;
  void stop() noexcept;
  void reset() noexcept;

  [[nodiscard]] bool is_running() const noexcept { return running_; }
  [[nodiscard]] std::uint64_t elapsed_ns() const noexcept;
  [[nodiscard]] double elapsed_ms() const noexcept;
  [[nodiscard]] double elapsed_seconds() const noexcept;

 private:
  Clock::time_point start_time_{};
  Clock::time_point stop_time_{};
  bool running_ = false;
  bool has_started_ = false;
};

}  // namespace opentrace

#include "benchmark/monotonic_timer.hpp"

namespace opentrace {

std::uint64_t MonotonicTimer::now_ns() noexcept {
  const auto now = Clock::now().time_since_epoch();
  return static_cast<std::uint64_t>(
      std::chrono::duration_cast<std::chrono::nanoseconds>(now).count());
}

void MonotonicTimer::start() noexcept {
  start_time_ = Clock::now();
  stop_time_ = start_time_;
  running_ = true;
  has_started_ = true;
}

void MonotonicTimer::stop() noexcept {
  if (!has_started_ || !running_) {
    return;
  }
  stop_time_ = Clock::now();
  running_ = false;
}

void MonotonicTimer::reset() noexcept {
  start_time_ = Clock::time_point{};
  stop_time_ = Clock::time_point{};
  running_ = false;
  has_started_ = false;
}

std::uint64_t MonotonicTimer::elapsed_ns() const noexcept {
  if (!has_started_) {
    return 0;
  }
  const auto end = running_ ? Clock::now() : stop_time_;
  if (end <= start_time_) {
    return 0;
  }
  return static_cast<std::uint64_t>(
      std::chrono::duration_cast<std::chrono::nanoseconds>(end - start_time_)
          .count());
}

double MonotonicTimer::elapsed_ms() const noexcept {
  return static_cast<double>(elapsed_ns()) / 1'000'000.0;
}

double MonotonicTimer::elapsed_seconds() const noexcept {
  return static_cast<double>(elapsed_ns()) / 1'000'000'000.0;
}

}  // namespace opentrace

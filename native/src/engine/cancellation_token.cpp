#include "benchmark/cancellation_token.hpp"

namespace opentrace {

void CancellationToken::request_cancel() noexcept {
  auto expected = static_cast<std::uint8_t>(StopReason::None);
  reason_.compare_exchange_strong(
      expected, static_cast<std::uint8_t>(StopReason::Cancelled),
      std::memory_order_acq_rel);
}

void CancellationToken::request_interrupt() noexcept {
  // Lifecycle interruption takes precedence over None or Cancelled.
  reason_.store(static_cast<std::uint8_t>(StopReason::Interrupted),
                std::memory_order_release);
}

void CancellationToken::reset() noexcept {
  reason_.store(static_cast<std::uint8_t>(StopReason::None),
                std::memory_order_release);
}

bool CancellationToken::is_stop_requested() const noexcept {
  return stop_reason() != StopReason::None;
}

bool CancellationToken::is_cancelled() const noexcept {
  return stop_reason() == StopReason::Cancelled;
}

bool CancellationToken::is_interrupted() const noexcept {
  return stop_reason() == StopReason::Interrupted;
}

StopReason CancellationToken::stop_reason() const noexcept {
  return static_cast<StopReason>(reason_.load(std::memory_order_acquire));
}

}  // namespace opentrace

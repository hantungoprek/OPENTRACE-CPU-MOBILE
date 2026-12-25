#pragma once

#include <atomic>
#include <cstdint>

namespace opentrace {

enum class StopReason : std::uint8_t {
  None = 0,
  Cancelled,
  Interrupted,
};

/// Cooperative thread-safe cancellation and interruption token.
class CancellationToken {
 public:
  CancellationToken() noexcept = default;
  CancellationToken(const CancellationToken&) = delete;
  CancellationToken& operator=(const CancellationToken&) = delete;

  void request_cancel() noexcept;
  void request_interrupt() noexcept;
  void reset() noexcept;

  [[nodiscard]] bool is_stop_requested() const noexcept;
  [[nodiscard]] bool is_cancelled() const noexcept;
  [[nodiscard]] bool is_interrupted() const noexcept;
  [[nodiscard]] StopReason stop_reason() const noexcept;

 private:
  std::atomic<std::uint8_t> reason_{static_cast<std::uint8_t>(StopReason::None)};
};

}  // namespace opentrace

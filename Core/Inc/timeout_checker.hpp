#ifndef APP_TIMEOUT_CHECKER_HPP
#define APP_TIMEOUT_CHECKER_HPP

#include <limits>
#include <type_traits>

/// @brief Tracks whether a timeout, measured in ticks of a compile-time
/// selected time base, has elapsed.
///
/// The tick counter is assumed to wrap; the timeout is required to be shorter
/// than half the tick range so that wrapped elapsed values stay unambiguous.
/// @tparam kNowFn Time base: any callable returning an unsigned tick.
/// @tparam kTimeoutTicks Timeout duration in ticks of `kNowFn`; must be less
/// than half the tick range.
template <auto kNowFn, auto kTimeoutTicks>
class TimeoutChecker {
 public:
  /// @brief Restarts the timeout timer.
  void Reset() noexcept(noexcept(kNowFn())) { start_time_ = kNowFn(); }

  /// @brief Returns true if the timeout has elapsed.
  /// @pre Reset() must have been called at least once; otherwise the result is
  /// invalid.
  /// @pre Must be called before half the tick range elapses since the last
  /// `Reset()`; otherwise the wrapped elapsed value is ambiguous.
  /// @return `true` if at least `kTimeoutTicks` ticks have passed since the
  /// last `Reset()`.
  [[nodiscard]] bool IsTimedOut() const noexcept(noexcept(kNowFn())) {
    const auto elapsed = static_cast<TickType>(kNowFn() - start_time_);
    return elapsed >= kTimeout;
  }

 private:
  /// @brief Tick counter type, deduced from the time base.
  using TickType = std::decay_t<decltype(kNowFn())>;

  /// @brief Timeout expressed in `TickType`.
  static constexpr TickType kTimeout = static_cast<TickType>(kTimeoutTicks);

  static_assert(std::is_unsigned_v<TickType>, "TickType must be unsigned");
  static_assert(kTimeout <= std::numeric_limits<TickType>::max() / 2,
                "kTimeout must be less than half the tick range");

  /// @brief Tick value captured by the last `Reset()`.
  TickType start_time_ = 0;
};

#endif

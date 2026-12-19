#ifndef APP_SMOOTH_HPP_
#define APP_SMOOTH_HPP_

#include <cstdint>

#include "etl/type_traits.h"
#include "serial_tick.hpp"

namespace app {

/// @brief Smooths one uint16_t coordinate toward a target with exponential
/// decay.
/// @tparam kNowFn Clock function returning unsigned ticks.
/// @tparam kDuration The total animation time in ticks; the value snaps to the
/// target at that time.
/// @pre 12 <= kDuration <= half the tick range.
/// @pre Call Poll() as often as possible; at minimum, once per half-tick range.
template <auto kNowFn, auto kDuration>
class Smooth {
 public:
  /// Tick type returned by kNowFn
  using Tick = etl::decay_t<decltype(kNowFn())>;
  static_assert(etl::is_unsigned_v<Tick>, "kNowFn must return unsigned ticks");
  static_assert(kDuration >= 12 && kDuration <= SerialTick<Tick>::kHalf,
                "kDuration out of range");

  // Starts at `value`.
  /// @brief Initializes position and target to @p value.
  /// @param value Initial and target position.
  constexpr explicit Smooth(uint16_t value = 0) noexcept
      : value_(static_cast<uint32_t>(value) << 16),
        target_(static_cast<uint32_t>(value) << 16) {}

  /// @brief Starts an animation to @p target from the current position.
  /// @param target New target position.
  void SetTarget(uint16_t target) noexcept {
    const uint32_t to = static_cast<uint32_t>(target) << 16;
    if (to == target_) return;
    Poll();  // Advance the old animation to now.
    target_ = to;
    remaining_ = kDuration;
    last_time_ = kNowFn();
  }

  /// @brief Advances the animation to the current time.
  void Poll() noexcept {
    if (remaining_ == 0) return;
    const Tick now = kNowFn();
    const Tick elapsed = SerialTick<Tick>::Elapsed(now, last_time_);
    if (elapsed >= remaining_) {
      value_ = target_;
      remaining_ = 0;
      return;
    }
    remaining_ -= elapsed;
    last_time_ = now;
    uint32_t diff = target_ > value_ ? target_ - value_ : value_ - target_;
    for (Tick i = 0; i < elapsed; ++i) diff -= diff / kDivisor;
    value_ = target_ >= value_ ? target_ - diff : target_ + diff;
  }

  /// @brief Returns the rounded current position.
  [[nodiscard]] uint16_t Value() const noexcept {
    return static_cast<uint16_t>((value_ + 0x8000) >> 16);
  }

 private:
  /// Per-tick error multiplier is 1 - 1/kDivisor; kDivisor ≈ τ (in ticks).
  /// kDuration ≈ 6τ, so about e^-6 ≈ 0.25% of the error remains at the end.
  static constexpr Tick kDivisor = kDuration / 6;

  uint32_t value_;      ///< Q16.16 current position.
  uint32_t target_;     ///< Q16.16 target position.
  Tick remaining_ = 0;  ///< Animation ticks remaining; 0 when done.
  Tick last_time_ = 0;  ///< Time of the last poll.
};

}  // namespace app

#endif  // APP_SMOOTH_HPP_

#ifndef APP_PWM_CONFIG_CALC_HPP
#define APP_PWM_CONFIG_CALC_HPP

#include <cstdint>

#include "etl/algorithm.h"
#include "etl/ratio.h"

namespace app::pwm {

namespace internal {

// Requires: R::den > 0; R::num is far from INTMAX_MIN / INTMAX_MAX.
template <typename R>
inline constexpr intmax_t kRatioRound =
    R::num >= 0 ? (R::num + R::den / 2) / R::den
                : -((-R::num + R::den / 2) / R::den);

}  // namespace internal

// Counter clock after the prescaler: f_tick = kClockHz / (kPsc + 1).
// `kPsc` is the TIMx_PSC register value, not the division factor.
template <uint32_t kClockHz, uint16_t kPsc>
using TickHz = etl::ratio<kClockHz, kPsc + 1>;

// ARR giving the period closest to `kFreqHz`.
template <uint32_t kClockHz, uint16_t kPsc, uint32_t kFreqHz>
inline constexpr uint16_t kArrForFreqency = []() {
  static_assert(kFreqHz > 0, "frequency must be positive");
  using FreqHz = etl::ratio<kFreqHz, 1>;
  using Counts = etl::ratio_divide<TickHz<kClockHz, kPsc>, FreqHz>;
  constexpr intmax_t kArr = internal::kRatioRound<Counts> - 1;
  static_assert(kArr >= 0 && kArr <= 0xFFFF,
                "frequency out of range for this clock and prescaler");
  return static_cast<uint16_t>(kArr);
}();

// CCRx for `kDutyPermille` of the period defined by `kArr`.
template <uint16_t kArr, typename Duty>
inline constexpr uint16_t kCcrForDuty = static_cast<
    uint16_t>(etl::clamp<intmax_t>(
    internal::kRatioRound<etl::ratio_multiply<etl::ratio<kArr + 1, 1>, Duty>>,
    0, 0xFFFF));

}  // namespace app::pwm

#endif

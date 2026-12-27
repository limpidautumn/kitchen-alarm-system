#ifndef APP_PWM_HPP_
#define APP_PWM_HPP_

#include <cstdint>

#include "stm32f030x6.h"
#include "tim_channel.hpp"

namespace app {

// A simple PWM driver for one timer channel.
//
// Main-loop context only. CubeMX must configure the timer with preload enabled
// (ARPE = 1 and OCxPE = 1), PWM mode 1 (OCxM = 110), and active-high output
// polarity (CCxP = 0). CubeMX must not enable any interrupts for this timer,
// including update and capture/compare interrupts.
// kChannel: 0..3
template <uintptr_t kTimerBase, TimChannel kChannel>
class Pwm {
 public:
  struct Config {
    uint16_t arr = 1;  // Auto-reload value. Determines the PWM period.
    uint16_t ccr = 0;  // Compare value. Determines the duty cycle.
  };

  Pwm() = delete;

  // Starts the timer and forces the output low.
  static void Start() noexcept {
    Apply({});
    Tim()->EGR = TIM_EGR_UG;
    Tim()->CCER |= kCcxE;
    Tim()->CR1 |= TIM_CR1_CEN;
  }

  // Stops the timer and forces the output low.
  static void Stop() noexcept {
    Tim()->CCER &= ~kCcxE;
    Tim()->CR1 &= ~TIM_CR1_CEN;
    Ccr() = 0;
  }

  // Writes ARR and CCR; does not start the timer.
  // Changes take effect on the next timer update.
  // Start() resets both, so call Apply(cfg) after Start() to set the desired
  // period and duty cycle.
  static void Apply(const Config& cfg) noexcept {
    Tim()->ARR = cfg.arr;
    Ccr() = cfg.ccr;
  }

 private:
  static constexpr uint32_t kCcxE = 1 << (static_cast<uint32_t>(kChannel) * 4U);

  [[nodiscard]] static TIM_TypeDef* Tim() noexcept {
    return reinterpret_cast<TIM_TypeDef*>(kTimerBase);
  }

  [[nodiscard]] static volatile uint32_t& Ccr() noexcept {
    if constexpr (kChannel == TimChannel::kCh1) return Tim()->CCR1;
    if constexpr (kChannel == TimChannel::kCh2) return Tim()->CCR2;
    if constexpr (kChannel == TimChannel::kCh3) return Tim()->CCR3;
    if constexpr (kChannel == TimChannel::kCh4) return Tim()->CCR4;
  }
};

}  // namespace app

#endif

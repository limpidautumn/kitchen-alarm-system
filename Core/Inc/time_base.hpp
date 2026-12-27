#ifndef APP_TIME_BASE_HPP
#define APP_TIME_BASE_HPP

#include <cstdint>

#include "stm32f0xx.h"

namespace app {

// A free-running 16-bit microsecond clock on a general-purpose timer.
// Precondition: clock = 48 MHz, prescaler = 47, auto-reload register = 0xFFFF.
template <uintptr_t kBase>
class TimeBase {
 public:
  TimeBase() = delete;

  // The timer must already be configured (prescaler, auto-reload) by HAL.
  static void Setup() noexcept { Instance()->CR1 |= TIM_CR1_CEN; }

  // Current time in microseconds.
  [[nodiscard]] static uint16_t Now() noexcept {
    return static_cast<uint16_t>(Instance()->CNT);
  }

 private:
  static TIM_TypeDef* Instance() noexcept {
    return reinterpret_cast<TIM_TypeDef*>(kBase);
  }
};

using TimeBase16 = TimeBase<TIM16_BASE>;

}  // namespace app

#endif

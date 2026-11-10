#ifndef APP_TIME_BASE_HPP
#define APP_TIME_BASE_HPP

#include <cstdint>

#include "error.hpp"
#include "interrupt_guard.hpp"
#include "serial_tick.hpp"
#include "stm32f0xx_hal.h"
#include "tim.h"

namespace app {

// A 32-bit microsecond clock built from a 16-bit general-purpose timer.
//
// The timer runs freely with PSC = 47 (1 µs per tick) and ARR = 0xFFFF. The
// update interrupt extends the 16-bit counter to 32 bits.
class TimeBase {
 public:
  explicit TimeBase(TIM_HandleTypeDef* htim) : htim_(htim) {}

  TimeBase(const TimeBase&) = delete;
  TimeBase& operator=(const TimeBase&) = delete;

  void Setup() {
    if (HAL_TIM_Base_Start_IT(htim_) != HAL_OK) Error::Fatal();
  }

  // Returns the current 32-bit microsecond timestamp.
  // Interrupts are disabled during the read; cache the value when appropriate.
  [[nodiscard]] uint32_t Now() noexcept {
    const InterruptGuard guard;

    // Read the counter value as the lower 16 bits.
    uint16_t low = __HAL_TIM_GET_COUNTER(htim_);

    // Check for wrap-around before and after reading; ensure that 'high' and
    // 'low' belong to the same epoch.
    while (__HAL_TIM_GET_FLAG(htim_, TIM_FLAG_UPDATE)) {
      HandleUpdate();
      low = __HAL_TIM_GET_COUNTER(htim_);
    }

    return (static_cast<uint32_t>(high_) << 16) | low;
  }

  void OnPeriodElapsed(const TIM_HandleTypeDef* htim) noexcept {
    if (htim == htim_) HandleUpdate();
  }

  uint32_t Deadline(uint32_t delay_us) noexcept {
    return Tick::Deadline(Now(), delay_us);
  }

  bool HasReached(uint32_t reference_us) noexcept {
    return Tick::HasReached(Now(), reference_us);
  }

  void Delay(const uint32_t delay_us) noexcept {
    const uint32_t deadline = Deadline(delay_us);
    while (!HasReached(deadline)) continue;
  }

 private:
  void HandleUpdate() noexcept {
    __HAL_TIM_CLEAR_FLAG(htim_, TIM_FLAG_UPDATE);
    ++high_;
  }

  TIM_HandleTypeDef* const htim_;
  volatile uint16_t high_ = 0;
};

inline TimeBase time_base{&htim16};

}  // namespace app

#endif

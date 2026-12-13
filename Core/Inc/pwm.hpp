#ifndef APP_PWM_HPP
#define APP_PWM_HPP

#include <cstdint>

#include "stm32f0xx_hal.h"

namespace app {

// A simple PWM driver for one timer channel.
//
// Main-loop context only. CubeMX must configure the timer with preload enabled
// (ARPE = 1 and OCxPE = 1), PWM mode 1 (OCxM = 110), and active-high output
// polarity (CCxP = 0). CubeMX must not enable any interrupts for this timer,
// including update and capture/compare interrupts.
class Pwm {
 public:
  struct Config {
    uint16_t arr = 1;  // Auto-reload value. Determines the PWM period.
    uint16_t ccr = 0;  // Compare value. Determines the duty cycle.
  };

  Pwm(TIM_HandleTypeDef* htim, uint32_t channel)
      : htim_(htim), channel_(channel) {}

  Pwm(const Pwm&) = delete;
  Pwm& operator=(const Pwm&) = delete;

  // Starts the timer and forces the output low.
  void Start() noexcept {
    Apply({});
    HAL_TIM_GenerateEvent(htim_, TIM_EVENTSOURCE_UPDATE);
    HAL_TIM_PWM_Start(htim_, channel_);
  }

  // Stops the timer and forces the output low.
  void Stop() noexcept {
    HAL_TIM_PWM_Stop(htim_, channel_);
    __HAL_TIM_SET_COMPARE(htim_, channel_, 0);
  }

  // Writes ARR and CCR; does not start the timer.
  // Changes take effect on the next timer update.
  // Start() resets both, so call Apply(cfg) after Start() to set the desired
  // period and duty cycle.
  void Apply(const Config& cfg) noexcept {
    __HAL_TIM_SET_AUTORELOAD(htim_, cfg.arr);
    __HAL_TIM_SET_COMPARE(htim_, channel_, cfg.ccr);
  }

 private:
  TIM_HandleTypeDef* const htim_;
  const uint32_t channel_;
};

}  // namespace app

#endif

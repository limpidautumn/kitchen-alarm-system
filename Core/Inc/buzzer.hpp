#ifndef APP_BUZZER_HPP_
#define APP_BUZZER_HPP_

#include "music_player.hpp"
#include "pwm.hpp"
#include "stm32f0xx_hal.h"
#include "tim.h"

namespace app::buzzer {

namespace internal {
Pwm pwm{&htim14, TIM_CHANNEL_1};
}

MusicPlayer<HAL_GetTick, 6'000'000> player{internal::pwm};

}  // namespace app::buzzer

#endif

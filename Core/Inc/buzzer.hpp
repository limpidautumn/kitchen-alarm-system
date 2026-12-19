#ifndef APP_BUZZER_HPP_
#define APP_BUZZER_HPP_

#include "music_player.hpp"
#include "pwm.hpp"
#include "stm32f030x6.h"
#include "stm32f0xx_hal.h"
#include "tim_channel.hpp"

namespace app::buzzer {

namespace internal {
using PwmType = Pwm<TIM14_BASE, TimChannel::kCh1>;
}

inline MusicPlayer<HAL_GetTick, 6'857'143, internal::PwmType> player;

}  // namespace app::buzzer

#endif

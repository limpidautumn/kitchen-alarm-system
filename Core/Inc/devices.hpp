#ifndef APP_DEVICES_HPP_
#define APP_DEVICES_HPP_

#include "input.hpp"
#include "main.h"
#include "stm32f0xx_hal.h"

namespace app {

using WaterSensor = DebouncedDigitalInput<GPIOA_BASE, GPIO_PIN_1, 10'000>;
using SmokeSensor = DebouncedDigitalInput<GPIOA_BASE, GPIO_PIN_2, 10'000>;
using Key1 = DebouncedDigitalInput<GPIOA_BASE, GPIO_PIN_0, 10'000>;
using Key2 = DebouncedDigitalInput<GPIOA_BASE, GPIO_PIN_4, 10'000>;
using Encoder = IncrementalEncoderInput<TIM3_BASE>;

namespace devices {
void Setup() noexcept;
void Poll() noexcept;
}  // namespace devices

}  // namespace app

#endif

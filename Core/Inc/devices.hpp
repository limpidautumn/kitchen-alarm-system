#ifndef APP_DEVICES_HPP_
#define APP_DEVICES_HPP_

#include <cstddef>
#include <cstdint>

#include "input.hpp"
#include "output.hpp"
#include "stm32f030x6.h"
#include "stm32f0xx_hal.h"
#include "ui.hpp"

namespace app::devices {

using WaterSensor = DebouncedDigitalInput<GPIOA_BASE, GPIO_PIN_1, 10'000>;
using SmokeSensor = DebouncedDigitalInput<GPIOA_BASE, GPIO_PIN_2, 10'000>;
using Key1 =
    DebouncedDigitalInput<GPIOA_BASE, GPIO_PIN_0, 10'000, ui::OnKey1Changed>;
using Key2 =
    DebouncedDigitalInput<GPIOA_BASE, GPIO_PIN_4, 10'000, ui::OnKey2Changed>;
using Encoder = IncrementalEncoderInput<TIM3_BASE, ui::OnEncoderChanged>;

using IndicatorLed = WeakPushPull<GPIOA_BASE, GPIO_PIN_5>;
using Alarm = PushPull<GPIOA_BASE, GPIO_PIN_3>;

void Setup() noexcept;
void Poll() noexcept;

namespace buzzer {

/// @brief Restarts the melody; ignored while the alarm owns the buzzer.
void StartMusicPlayer() noexcept;

/// @brief Stops the music player; never touches an alarm-owned PWM.
void StopMusicPlayer() noexcept;

/// @brief Returns whether music is currently playing.
/// @return true only while the music player is playing; false when stopped or
/// when the alarm has taken over the buzzer.
[[nodiscard]] bool IsPlayingMusic() noexcept;

}  // namespace buzzer

namespace sensor {

/// @brief Electrical contact type of a sensor.
enum class ContactMode : uint8_t {
  kNo = 0,    ///< Normally open
  kNc,        ///< Normally closed
  kDisabled,  ///< Disabled
  kCount,     ///< Enum count and invalid value
};

constexpr auto kContactModeCount = static_cast<uint8_t>(ContactMode::kCount);

/// @brief Contact mode used by `Read()`.
/// @tparam T Sensor type.
template <typename T>
inline ContactMode contact_mode = ContactMode::kNo;

/// @brief Result of reading a sensor.
enum class Status : uint8_t {
  kOk = 0,    ///< OK.
  kNg,        ///< No good.
  kDisabled,  ///< Sensor disabled.
};

/// @brief Reads sensor state and maps it to `Status`.
/// @tparam Sensor Sensor type.
template <typename Sensor>
Status Read() noexcept;

}  // namespace sensor

namespace alarm {

bool IsAlarming() noexcept;
void DismissAlarm() noexcept;
bool IsFlashSyncLightOn() noexcept;

}  // namespace alarm

}  // namespace app::devices

#endif

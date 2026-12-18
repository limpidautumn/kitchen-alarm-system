#ifndef APP_DEVICES_HPP_
#define APP_DEVICES_HPP_

#include "input.hpp"
#include "stm32f0xx_hal.h"

namespace app::devices {

using WaterSensor = DebouncedDigitalInput<GPIOA_BASE, GPIO_PIN_1, 10'000>;
using SmokeSensor = DebouncedDigitalInput<GPIOA_BASE, GPIO_PIN_2, 10'000>;
using Key1 = DebouncedDigitalInput<GPIOA_BASE, GPIO_PIN_0, 10'000>;
using Key2 = DebouncedDigitalInput<GPIOA_BASE, GPIO_PIN_4, 10'000>;
using Encoder = IncrementalEncoderInput<TIM3_BASE>;

void Setup() noexcept;
void Poll() noexcept;

namespace sensor {

/// @brief Electrical contact type of a sensor.
enum class ContactMode : uint8_t {
  kNo = 0,    ///< Normally Open
  kNc,        ///< Normally Closed
  kDisabled,  ///< Disabled
};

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
Status Read() {
  switch (contact_mode<Sensor>) {
    case ContactMode::kNo:
      if (Sensor::Read() == true) return Status::kOk;
      if (Sensor::Read() == false) return Status::kNg;
    case ContactMode::kNc:
      if (Sensor::Read() == false) return Status::kOk;
      if (Sensor::Read() == true) return Status::kNg;
    case ContactMode::kDisabled:
      return Status::kDisabled;
  }
}

}  // namespace sensor

}  // namespace app::devices

#endif

#include "devices.hpp"

namespace app::devices {

void Setup() noexcept {
  WaterSensor::Setup();
  SmokeSensor::Setup();
  Key1::Setup();
  Key2::Setup();
  Encoder::Setup();
}

void Poll() noexcept {
  WaterSensor::Poll();
  SmokeSensor::Poll();
  Key1::Poll();
  Key2::Poll();
  Encoder::Poll();
}

namespace sensor {

template <typename Sensor>
Status Read() noexcept {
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

template Status Read<WaterSensor>() noexcept;
template Status Read<SmokeSensor>() noexcept;

}  // namespace sensor

}  // namespace app::devices

extern "C" void HAL_GPIO_EXTI_Callback(uint16_t pin) {
  app::devices::WaterSensor::HandleInterrupt(pin);
  app::devices::SmokeSensor::HandleInterrupt(pin);
  app::devices::Key1::HandleInterrupt(pin);
  app::devices::Key2::HandleInterrupt(pin);
}

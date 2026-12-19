#include "devices.hpp"

#include "error.hpp"
#include "midi_up_the_hill_dc97affa.hpp"

namespace app::devices {

void Setup() noexcept {
  WaterSensor::Setup();
  SmokeSensor::Setup();
  Key1::Setup();
  Key2::Setup();
  Encoder::Setup();
  buzzer.Configure<MidiUpTheHillDc97affa>(6);
}

void Poll() noexcept {
  WaterSensor::Poll();
  SmokeSensor::Poll();
  Key1::Poll();
  Key2::Poll();
  Encoder::Poll();
  buzzer.Poll();
}

namespace sensor {

template <typename Sensor>
Status Read() noexcept {
  using enum ContactMode;
  switch (contact_mode<Sensor>) {
    case kNo:
      if (Sensor::Read() == true) return Status::kOk;
      if (Sensor::Read() == false) return Status::kNg;
      __builtin_unreachable();
    case kNc:
      if (Sensor::Read() == false) return Status::kOk;
      if (Sensor::Read() == true) return Status::kNg;
      __builtin_unreachable();
    case kDisabled:
      return Status::kDisabled;
    case kCount:
      Error::Fatal();
  }
  __builtin_unreachable();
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

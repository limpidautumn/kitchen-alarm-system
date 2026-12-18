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

}  // namespace app::devices

extern "C" void HAL_GPIO_EXTI_Callback(uint16_t pin) {
  app::WaterSensor::HandleInterrupt(pin);
  app::SmokeSensor::HandleInterrupt(pin);
  app::Key1::HandleInterrupt(pin);
  app::Key2::HandleInterrupt(pin);
}

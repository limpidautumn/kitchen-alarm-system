#include "devices.hpp"

#include "error.hpp"
#include "midi_up_the_hill_dc97affa.hpp"

namespace app::devices {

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

namespace alarm {

namespace {

struct Status {
  bool is_no_good : 1 = false;
  bool is_alarming : 1 = false;
  bool is_light_on : 1 = false;
} status;

constexpr uint32_t kFlashCycleMs = 1000;
TimeoutChecker<HAL_GetTick, kFlashCycleMs / 2> timeout_checker;

}  // namespace

bool IsAlarming() noexcept { return status.is_alarming; }
void DismissAlarm() noexcept { status.is_alarming = false; }
bool IsFlashSyncLightOn() noexcept { return status.is_light_on; }

void Poll() noexcept {
  if (sensor::Read<WaterSensor>() == sensor::Status::kNg ||
      sensor::Read<SmokeSensor>() == sensor::Status::kNg) {
    if (status.is_no_good == false) {
      status.is_no_good = true;
      status.is_alarming = true;
      status.is_light_on = true;
      timeout_checker.Reset();
    }
    if (timeout_checker.IsTimedOut()) {
      status.is_light_on = !status.is_light_on;
      timeout_checker.Reset();
    }
  } else {
    status.is_no_good = false;
    status.is_alarming = false;
    status.is_light_on = false;
  }

  Alarm::Write(status.is_alarming);
}

}  // namespace alarm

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
  alarm::Poll();
  IndicatorLed::Write(alarm::IsFlashSyncLightOn());
}

}  // namespace app::devices

extern "C" void HAL_GPIO_EXTI_Callback(uint16_t pin) {
  app::devices::WaterSensor::HandleInterrupt(pin);
  app::devices::SmokeSensor::HandleInterrupt(pin);
  app::devices::Key1::HandleInterrupt(pin);
  app::devices::Key2::HandleInterrupt(pin);
}

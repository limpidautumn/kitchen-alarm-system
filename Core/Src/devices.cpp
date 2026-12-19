#include "devices.hpp"

#include "error.hpp"
#include "midi_up_the_hill_dc97affa.hpp"
#include "music_player.hpp"
#include "pwm.hpp"
#include "pwm_config_calc.hpp"
#include "tim_channel.hpp"
#include "timeout_checker.hpp"

namespace app::devices {

namespace {

/// @brief Buzzer PWM shared by MusicPlayer and the alarm; alarm has priority.
/// @note The alarm takes over on alarm onset after stopping the player, and
/// releases it on dismissal or sensor recovery. Music cannot start meanwhile;
/// when the alarm ends, music does not resume automatically.
using BuzzerPwm = Pwm<TIM14_BASE, TimChannel::kCh1>;
constinit MusicPlayer<HAL_GetTick, 6'857'143, BuzzerPwm> player;

}  // namespace

namespace buzzer {

void StartMusicPlayer() noexcept {
  if (alarm::IsAlarming()) return;
  player.Rewind();
  player.Start();
}

void StopMusicPlayer() noexcept { player.Stop(); }

[[nodiscard]] bool IsPlayingMusic() noexcept { return player.IsPlaying(); }

}  // namespace buzzer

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

// 2700 Hz, 50% duty.
constexpr uint16_t kAlarmArr = pwm::kArrForFreqency<48'000'000, 7 - 1, 2700>;
constexpr BuzzerPwm::Config kAlarmTone = {
    kAlarmArr, pwm::kCcrForDuty<kAlarmArr, etl::ratio<1, 2>>};

}  // namespace

bool IsAlarming() noexcept { return status.is_alarming; }
void DismissAlarm() noexcept {
  if (!status.is_alarming) return;
  status.is_alarming = false;
  BuzzerPwm::Stop();  // First-time alarm dismissal; stop PWM output.
}
bool IsFlashSyncLightOn() noexcept { return status.is_light_on; }

void Poll() noexcept {
  if (sensor::Read<WaterSensor>() == sensor::Status::kNg ||
      sensor::Read<SmokeSensor>() == sensor::Status::kNg) {
    if (status.is_no_good == false) {
      // Sensor NG; start the alarm.
      status.is_no_good = true;
      status.is_alarming = true;
      status.is_light_on = true;
      timeout_checker.Reset();

      // Alarm owns the buzzer; drop the melody first.
      player.Stop();
      BuzzerPwm::Start();
      BuzzerPwm::Apply(kAlarmTone);
    }
    if (timeout_checker.IsTimedOut()) {
      status.is_light_on = !status.is_light_on;
      timeout_checker.Reset();
    }
  } else {
    // The alarm has not been manually dismissed. Stop PWM output.
    if (status.is_alarming) BuzzerPwm::Stop();

    // Recover.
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
  player.Configure<MidiUpTheHillDc97affa>(6);
}

void Poll() noexcept {
  WaterSensor::Poll();
  SmokeSensor::Poll();
  Key1::Poll();
  Key2::Poll();
  Encoder::Poll();
  player.Poll();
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

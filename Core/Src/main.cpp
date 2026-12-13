#include "main.hpp"

#include <cstdint>

#include "buzzer.hpp"
#include "error.hpp"
#include "etl/string.h"
#include "etl/string_stream.h"
#include "i2c1.hpp"
#include "input.hpp"
#include "iwdg.hpp"
#include "main.h"
#include "midi_true_9503f03f.hpp"
#include "midi_up_the_hill_dc97affa.hpp"
#include "music_player.hpp"
#include "pwm.hpp"
#include "ssd1306.hpp"
#include "stm32f0xx_hal.h"
#include "stm32f0xx_hal_gpio.h"
#include "stm32f0xx_hal_i2c.h"
#include "tim.h"
#include "time_base.hpp"
#include "u8g2.h"
#include "weak_push_pull.hpp"

namespace app {

namespace {

using Key2 = DebouncedDigitalInput<GPIOA_BASE, GPIO_PIN_4, 10'000>;

bool key_2_last = 0;

void Play() {
  bool key_2_current = Key2::Read();
  if (key_2_current == key_2_last) return;

  if (key_2_current == 0) {
    buzzer::player.Start();
  } else if (key_2_current == 1) {
    buzzer::player.Pause();
  }

  key_2_last = key_2_current;
}

}  // namespace

static void Setup() {
  iwdg::Setup();
  Error::Setup();
  TimeBase16::Setup();

  Ssd1306::Init(i2c1::bus);
  Key2::Setup();
  buzzer::player.Configure<MidiUpTheHillDc97affa>(6);

  key_2_last = Key2::Read();
}

static void Loop() {
  iwdg::Refresh();

  Ssd1306::Poll([](u8g2_t& g) {
    static etl::string<64> buf;
    static etl::string_stream ss(buf);
    u8g2_SetFont(&g, u8g2_font_6x10_tr);

    u8g2_DrawStr(&g, 0, 16, "Test");

    // buf.clear();
    // ss << Key2::Read();
    // u8g2_DrawStr(&g, 0, 32, buf.data());

    buf.clear();
    ss << __HAL_TIM_GET_AUTORELOAD(&htim14);
    u8g2_DrawStr(&g, 0, 48, buf.data());
  });

  i2c1::bus.Poll();
  Key2::Poll();

  buzzer::player.Poll();

  Play();
}

}  // namespace app

void AppSetup() { app::Setup(); }

void AppLoop() { app::Loop(); }

extern "C" void HAL_GPIO_EXTI_Callback(uint16_t pin) {
  app::Key2::HandleInterrupt(pin);
}

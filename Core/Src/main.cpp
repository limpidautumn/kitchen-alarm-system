#include "main.hpp"

#include <cstdint>

#include "buzzer.hpp"
#include "devices.hpp"
#include "error.hpp"
#include "i2c1.hpp"
#include "input.hpp"
#include "iwdg.hpp"
#include "midi_true_9503f03f.hpp"
#include "midi_up_the_hill_dc97affa.hpp"
#include "music_player.hpp"
#include "pwm.hpp"
#include "ssd1306.hpp"
#include "stm32f0xx_hal.h"
#include "stm32f0xx_hal_i2c.h"
#include "time_base.hpp"
#include "u8g2.h"
#include "ui.hpp"
#include "weak_push_pull.hpp"
#include "xbm.hpp"

namespace app {

static void Setup() {
  iwdg::Setup();
  Error::Setup();
  TimeBase16::Setup();

  devices::Setup();
  Ssd1306::Init(i2c1::bus);
  buzzer::player.Configure<MidiUpTheHillDc97affa>(6);
  ui::Setup();
}

static void Loop() {
  iwdg::Refresh();

  devices::Poll();
  Ssd1306::Poll(ui::DrawUi);
  i2c1::bus.Poll();
  buzzer::player.Poll();
  ui::Poll();
}

}  // namespace app

void AppSetup() { app::Setup(); }

void AppLoop() { app::Loop(); }

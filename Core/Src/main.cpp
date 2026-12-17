#include "main.hpp"

#include <cstdint>

#include "buzzer.hpp"
#include "error.hpp"
#include "i2c1.hpp"
#include "input.hpp"
#include "iwdg.hpp"
#include "midi_true_9503f03f.hpp"
#include "music_player.hpp"
#include "pwm.hpp"
#include "ssd1306.hpp"
#include "stm32f0xx_hal.h"
#include "stm32f0xx_hal_i2c.h"
#include "time_base.hpp"
#include "u8g2.h"
#include "weak_push_pull.hpp"
#include "xbm.hpp"

namespace app {

static void Setup() {
  iwdg::Setup();
  Error::Setup();
  TimeBase16::Setup();

  Ssd1306::Init(i2c1::bus);
}

static void Loop() {
  iwdg::Refresh();

  Ssd1306::Poll([](u8g2_t&) {});
  i2c1::bus.Poll();
  buzzer::player.Poll();
}

}  // namespace app

void AppSetup() { app::Setup(); }

void AppLoop() { app::Loop(); }

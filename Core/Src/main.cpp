#include "main.hpp"

#include <cstdint>

#include "error.hpp"
#include "i2c_bus.hpp"
#include "input.hpp"
#include "iwdg.hpp"
#include "midi_true_9503f03f.hpp"
#include "pwm.hpp"
#include "stm32f0xx_hal.h"
#include "time_base.hpp"
#include "weak_push_pull.hpp"

namespace app {

static void Setup() {
  iwdg::Setup();
  Error::Setup();
  TimeBase16::Setup();
  // ...
}

static void Loop() {
  iwdg::Refresh();
  // ...
}

}  // namespace app

void AppSetup() { app::Setup(); }

void AppLoop() { app::Loop(); }

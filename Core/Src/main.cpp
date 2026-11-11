#include "main.hpp"

#include <cstdint>

#include "error.hpp"
#include "iwdg.hpp"
#include "pending.hpp"
#include "stm32f0xx_hal.h"
#include "time_base.hpp"
#include "weak_push_pull.hpp"

namespace app {

static void Setup() {
  iwdg::Setup();
  Error::Setup();
  time_base.Setup();
  // ...
}

static void Loop() {
  iwdg::Refresh();
  pending.Run();
  // ...
}

}  // namespace app

void AppSetup() { app::Setup(); }

void AppLoop() { app::Loop(); }

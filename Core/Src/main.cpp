#include "main.hpp"

#include <cstdint>

#include "error.hpp"
#include "iwdg.hpp"
#include "pending.hpp"
#include "stm32f0xx_hal.h"
#include "time_base.hpp"
#include "weak_push_pull.hpp"

namespace app {

// Long delays with 1 ms resolution (at most 596.5 h).
Pending<HAL_GetTick, 8> pending_ms;

// Short, precise delays with 1 us resolution (at most 32.7 ms).
Pending<TimeBase16::Now, 8> pending_us;

// No delay; Run() drains all queued callbacks (LIFO).
Pending<nullptr, 2> pending_asap;

static void Setup() {
  iwdg::Setup();
  Error::Setup();
  TimeBase16::Setup();
  // ...
}

static void Loop() {
  iwdg::Refresh();
  pending_ms.Run();
  pending_us.Run();
  // ...
}

}  // namespace app

void AppSetup() { app::Setup(); }

void AppLoop() { app::Loop(); }

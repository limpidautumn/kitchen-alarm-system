#include "main.hpp"

#include <cstdint>

#include "error.hpp"
#include "etl/delegate.h"
#include "iwdg.hpp"
#include "pending.hpp"
#include "stm32f0xx_hal.h"
#include "time_base.hpp"
#include "weak_push_pull.hpp"

namespace app {

namespace {

constexpr size_t kMaxPending = 64;
Pending<kMaxPending> pending;

WeakPushPull<GPIOA_BASE, GPIO_PIN_5> led_1;

void ToggleLed() {
  constexpr uint32_t kFlashPeriodUs = 100000;  // 100ms
  static bool led_on = 0;
  led_on = !led_on;
  led_1.Write(led_on);
  pending.PushWithDelay(etl::make_delegate<ToggleLed>(), kFlashPeriodUs);
}

}  // namespace

static void Setup() {
  iwdg::Setup();

  time_base.Setup();
  Error::Setup();
  // ...

  ToggleLed();
}

static void Loop() {
  iwdg::Refresh();
  pending.Run();
  // ...
}

}  // namespace app

void AppSetup() { app::Setup(); }

void AppLoop() { app::Loop(); }

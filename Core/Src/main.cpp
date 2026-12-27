#include "main.hpp"

#include <cstdint>

#include "devices.hpp"
#include "error.hpp"
#include "i2c1.hpp"
#include "iwdg.hpp"
#include "ssd1306.hpp"
#include "time_base.hpp"
#include "ui.hpp"

namespace app {

static void Setup() {
  iwdg::Setup();
  Error::Setup();
  TimeBase16::Setup();

  devices::Setup();
  Ssd1306::Init(i2c1::bus);

  ui::Setup();
}

static void Loop() {
  iwdg::Refresh();

  devices::Poll();
  Ssd1306::Poll(ui::DrawUi);
  i2c1::bus.Poll();

  ui::Poll();
}

}  // namespace app

void AppSetup() { app::Setup(); }

void AppLoop() { app::Loop(); }

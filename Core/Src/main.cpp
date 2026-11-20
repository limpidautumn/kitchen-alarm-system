#include "main.hpp"

#include <cstdint>

#include "error.hpp"
#include "i2c1.hpp"
#include "input.hpp"
#include "iwdg.hpp"
#include "pwm.hpp"
#include "ssd1306.hpp"
#include "stm32f0xx_hal.h"
#include "stm32f0xx_hal_i2c.h"
#include "time_base.hpp"
#include "u8g2.h"
#include "weak_push_pull.hpp"

namespace app {

static void Setup() {
  iwdg::Setup();
  Error::Setup();
  TimeBase16::Setup();

  Ssd1306::Init(i2c1::bus);
}

static void Loop() {
  iwdg::Refresh();

  Ssd1306::Poll([](u8g2_t& g) {
    u8g2_SetFont(&g, u8g2_font_6x10_tr);
    u8g2_DrawStr(&g, 0, 0, "Test");

    static uint8_t x1 = 0;
    u8g2_DrawFrame(&g, 0, 32, 128, 16);
    u8g2_DrawBox(&g, x1, 32, 64, 16);
    u8g2_DrawBox(&g, static_cast<uint8_t>(x1 + 128), 32, 64, 16);
    x1 += 1;

    static uint8_t x2 = 0;
    u8g2_DrawFrame(&g, 0, 48, 128, 16);
    u8g2_DrawBox(&g, x2, 48, 64, 16);
    u8g2_DrawBox(&g, static_cast<uint8_t>(x2 + 128), 32, 64, 16);
    x2 -= 1;
  });
  i2c1::bus.Poll();
}

}  // namespace app

void AppSetup() { app::Setup(); }

void AppLoop() { app::Loop(); }

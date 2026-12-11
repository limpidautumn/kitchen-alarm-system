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
    u8g2_DrawStr(&g, 0, 16, "Test");

    // ext_x in [0, 256), x = ext_x - 64.
    // w in [0, 128).
    auto draw = [&](uint8_t ext_x, uint8_t y, uint8_t w, uint8_t h) {
      const uint8_t box_x = [&]() -> uint8_t {
        if (ext_x <= 64) return 0;
        if (ext_x >= 192) return 128;
        return ext_x - 64;
      }();
      const uint8_t box_w = [&]() -> uint8_t {
        if (ext_x + w <= 64) return 0;
        if (ext_x < 64) return ext_x + w - 64;
        if (box_x + w >= 128) return 128 - box_x;
        return w;
      }();
      if (box_w == 0 || h == 0) return;
      u8g2_DrawBox(&g, box_x, y, box_w, h);
    };

    static uint8_t x1 = 0;
    u8g2_DrawFrame(&g, 0, 32, 128, 16);
    draw(x1, 32, 64, 16);
    draw(x1 + 128, 32, 64, 16);
    x1 += 1;

    static uint8_t x2 = 0;
    u8g2_DrawFrame(&g, 0, 48, 128, 16);
    draw(x2, 48, 64, 16);
    draw(x2 + 128, 48, 64, 16);
    x2 -= 1;
  });
  i2c1::bus.Poll();
}

}  // namespace app

void AppSetup() { app::Setup(); }

void AppLoop() { app::Loop(); }

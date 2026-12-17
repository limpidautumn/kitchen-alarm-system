#include "main.hpp"

#include <etl/array.h>

#include <cstdint>

#include "../Bitmap/icon_forward.xbm"
#include "../Bitmap/icon_info.xbm"
#include "../Bitmap/icon_pause.xbm"
#include "../Bitmap/icon_reset.xbm"
#include "../Bitmap/icon_settings.xbm"
#include "../Bitmap/icon_start.xbm"
#include "../Bitmap/icon_timer.xbm"
#include "buzzer.hpp"
#include "error.hpp"
#include "etl/string.h"
#include "etl/string_stream.h"
#include "etl/type_traits.h"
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
using Enc = IncrementalEncoderInput<TIM3_BASE>;
using WaterSensor = DebouncedDigitalInput<GPIOA_BASE, GPIO_PIN_1, 10'000>;

EncoderConfig enc_config{60, EncoderOverflowMethod::kWrap};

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

template <auto M, typename T>
T SubMod(T a, T b) {
  static_assert(etl::is_unsigned_v<T>);
  static_assert(M > 0);
  constexpr T m = static_cast<T>(M);
  // assert(a < m && b < m);
  const T d = a - b;
  return (a >= b) ? d : d + m;
}

template <auto M, typename T>
T AddMod(T a, T b) {
  static_assert(etl::is_unsigned_v<T>);
  static_assert(M > 0);
  constexpr T m = static_cast<T>(M);
  // assert(a < m && b < m);
  const T d = m - b;
  return (a >= d) ? a - d : a + b;
}

inline etl::array<char, 3> FormatTwoDigits(auto value) {
  return {static_cast<char>('0' + value / 10),
          static_cast<char>('0' + value % 10), '\0'};
}

constexpr uint16_t icon_back_width = icon_forward_width;
constexpr uint16_t icon_back_height = icon_forward_height;
uint8_t icon_back_bits[sizeof(icon_forward_bits)];

void FlipXbm(uint16_t width, uint16_t height, const uint8_t* src,
             uint8_t* dst) {
  // assert(src != nullptr && width > 0 && height > 0);
  const int bytes_per_row = (width + 7) / 8;
  for (uint16_t y = 0; y < height; ++y) {
    for (uint16_t x = 0; x < width; ++x) {
      const uint16_t dx = width - 1 - x;
      if ((src[y * bytes_per_row + x / 8] >> (x % 8)) & 1u) {
        dst[y * bytes_per_row + dx / 8] |= 1u << (dx % 8);
      } else {
        dst[y * bytes_per_row + dx / 8] &= ~(1u << (dx % 8));
      }
    }
  }
}

}  // namespace

static void Setup() {
  iwdg::Setup();
  Error::Setup();
  TimeBase16::Setup();

  FlipXbm(icon_forward_width, icon_forward_height, icon_forward_bits,
          icon_back_bits);

  Ssd1306::Init(i2c1::bus);
  Key2::Setup();
  WaterSensor::Setup();
  buzzer::player.Configure<MidiUpTheHillDc97affa>(6);

  key_2_last = Key2::Read();

  Enc::Setup();
  Enc::SetConfig(enc_config, 0);
}

static void Loop() {
  iwdg::Refresh();

  Ssd1306::Poll([](u8g2_t& g) {
    // Text
    static etl::string<64> buf;
    static etl::string_stream ss(buf);
    u8g2_SetFont(&g, u8g2_font_6x12_tr);

    u8g2_DrawStr(&g, 0, 16, "Test");

    buf.clear();
    ss << Key2::Read();
    u8g2_DrawStr(&g, 0, 32, buf.data());

    buf.clear();
    ss << WaterSensor::Read();
    u8g2_DrawStr(&g, 0, 48, buf.data());

    buf.clear();
    ss << Enc::GetPosition();
    u8g2_DrawStr(&g, 0, 64, buf.data());

    // Animation
    constexpr uint16_t kCharWidth = 9 + 1;
    constexpr uint16_t kCharHeight = 16;
    constexpr uint16_t kSoWidth = 40;
    constexpr uint16_t kSoHeight = 20;
    constexpr uint16_t kSoMarginX = 5;
    [[maybe_unused]] constexpr uint16_t kSoMarginY = 64 - kSoHeight * 3;
    constexpr etl::array<etl::array<uint16_t, 2>, 3> kSoPos = [] {
      etl::array<etl::array<uint16_t, 2>, 3> res;
      constexpr uint16_t kCx = 128 - kSoMarginX - (kSoWidth / 2);
      constexpr uint16_t kCy = 64 / 2;
      for (int i = 0; i < 3; ++i) {
        res[i][0] = kCx - kCharWidth;
        res[i][1] = kCy + (i - 1) * kSoHeight + kCharHeight / 2;
      }
      return res;
    }();

    u8g2_SetFont(&g, u8g2_font_logisoso16_tn);
    // u8g2_SetClipWindow(&g, 128 - kSoMarginX - kSoWidth, kSoMarginY,
    //                    128 - kSoMarginX, 64 - kSoMarginY);

    const uint16_t enc_pos = Enc::GetPosition();

    u8g2_DrawStr(&g, kSoPos[0][0], kSoPos[0][1],
                 FormatTwoDigits(SubMod<60>(enc_pos, uint16_t{1})).data());
    u8g2_DrawStr(&g, kSoPos[1][0], kSoPos[1][1],
                 FormatTwoDigits(enc_pos).data());
    u8g2_DrawStr(&g, kSoPos[2][0], kSoPos[2][1],
                 FormatTwoDigits(AddMod<60>(enc_pos, uint16_t{1})).data());

    u8g2_DrawXBM(&g, 22 + 5, 2 + 5, icon_timer_width, icon_timer_height,
                 icon_timer_bits);
    u8g2_DrawXBM(&g, 22 + 5, 22 + 5, icon_info_width, icon_info_height,
                 icon_info_bits);
    u8g2_DrawXBM(&g, 22 + 5, 42 + 5, icon_settings_width, icon_settings_height,
                 icon_settings_bits);

    u8g2_DrawXBM(&g, 42 + 5, 2 + 5, icon_forward_width, icon_forward_height,
                 icon_forward_bits);
    u8g2_DrawXBM(&g, 62 + 5, 2 + 5, icon_back_width, icon_back_height,
                 icon_back_bits);
    u8g2_DrawXBM(&g, 42 + 5, 22 + 5, icon_start_width, icon_start_height,
                 icon_start_bits);
    u8g2_DrawXBM(&g, 62 + 5, 22 + 5, icon_reset_width, icon_reset_height,
                 icon_reset_bits);
    u8g2_DrawXBM(&g, 62 + 5, 42 + 5, icon_pause_width, icon_pause_height,
                 icon_pause_bits);
  });

  i2c1::bus.Poll();
  Key2::Poll();
  WaterSensor::Poll();

  buzzer::player.Poll();
  Enc::Poll();

  Play();

  HAL_GPIO_WritePin(ALARM_TRIG_GPIO_Port, ALARM_TRIG_Pin,
                    WaterSensor::Read() ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

}  // namespace app

void AppSetup() { app::Setup(); }

void AppLoop() { app::Loop(); }

extern "C" void HAL_GPIO_EXTI_Callback(uint16_t pin) {
  app::Key2::HandleInterrupt(pin);
  app::WaterSensor::HandleInterrupt(pin);
}

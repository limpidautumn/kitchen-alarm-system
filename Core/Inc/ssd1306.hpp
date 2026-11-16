#ifndef APP_SSD1306_HPP
#define APP_SSD1306_HPP

#include <cstdint>

#include "etl/array.h"
#include "i2c_bus.hpp"
#include "stm32f0xx_hal.h"
#include "stm32f0xx_hal_i2c.h"
#include "u8g2.h"
#include "u8x8.h"

#ifndef U8X8_WITH_USER_PTR
#error "Build u8x8 with U8X8_WITH_USER_PTR."
#endif

namespace app {

template <typename Bus>
class Ssd1306 {
 public:
  Ssd1306(Bus& bus, I2cTaskXmit& task_tx, I2C_HandleTypeDef* hi2c,
          uint8_t address = 0x3C) noexcept
      : i2c_bus_(bus),
        i2c_task_tx_(task_tx),
        hi2c_(hi2c),
        address_(static_cast<uint8_t>(address << 1)) {
    u8g2_SetupDisplay(&u8g2_, u8x8_d_ssd1306_128x64_noname,
                      u8x8_cad_ssd13xx_fast_i2c, ByteCb, u8x8_dummy_cb);
    u8g2_SetupBuffer(&u8g2_, buffers_[0].pixels, 1,
                     u8g2_ll_hvline_vertical_top_lsb, U8G2_R0);
    u8g2_SetUserPtr(&u8g2_, this);
  }

  Ssd1306(const Ssd1306&) = delete;
  Ssd1306& operator=(const Ssd1306&) = delete;

  void Init() noexcept {
    HAL_Delay(100);
    u8g2_InitDisplay(&u8g2_);
    u8g2_SetPowerSave(&u8g2_, 0);
  }

  u8g2_t* Begin() noexcept {
    i2c_bus_.Poll();  // ?
    page_ = 0;
    u8g2_.tile_buf_ptr = buffers_[draw_].pixels;
    u8g2_SetBufferCurrTileRow(&u8g2_, page_);
    u8g2_ClearBuffer(&u8g2_);
    return &u8g2_;
  }

  u8g2_t* Next() noexcept {
    Send(page_++);
    draw_ ^= 1;
    if (page_ == 8) return nullptr;
    u8g2_.tile_buf_ptr = buffers_[draw_].pixels;
    u8g2_SetBufferCurrTileRow(&u8g2_, page_);
    u8g2_ClearBuffer(&u8g2_);
    return &u8g2_;
  }

  u8g2_t& gfx() noexcept { return u8g2_; }

 private:
  /// @brief One wire-format page: data control byte + 128 pixels.
  struct Frame {
    uint8_t control = 0x40;  // Co=0, D/C#=1: data stream.
    uint8_t pixels[128];
  };

  static uint8_t ByteCb(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int,
                        void* arg_ptr) noexcept {
    auto* self = static_cast<Ssd1306*>(u8x8_GetUserPtr(u8x8));
    switch (msg) {
      case U8X8_MSG_BYTE_START_TRANSFER:
        self->tx_len_ = 0;
        break;
      case U8X8_MSG_BYTE_SEND:
        if (self->tx_len_ + arg_int > sizeof(self->tx_buf_)) return 0;
        for (uint8_t i = 0; i < arg_int; ++i)
          self->tx_buf_[self->tx_len_++] = static_cast<uint8_t*>(arg_ptr)[i];
        break;
      case U8X8_MSG_BYTE_END_TRANSFER:
        self->SendSync(self->tx_buf_, self->tx_len_);
        break;
      default:
        break;
    }
    return 1;
  }

  void SendSync(uint8_t* data, uint16_t size) noexcept {
    while (i2c_task_tx_.state() == I2cTaskBase::State::kPending)
      i2c_bus_.Poll();
    i2c_task_tx_.Configure(address_, data, size);
    i2c_task_tx_.Submit();
    while (i2c_task_tx_.state() == I2cTaskBase::State::kPending)
      i2c_bus_.Poll();
  }

  void Send(uint8_t page) noexcept {
    command_[1] = static_cast<uint8_t>(0xB0 | page);
    SendSync(command_, sizeof(command_));  // ???
    i2c_task_tx_.Configure(address_, &buffers_[draw_].control, sizeof(Frame));
    i2c_task_tx_.Submit();
    i2c_bus_.Poll();  // ?
  }

  Bus& i2c_bus_;
  I2cTaskXmit& i2c_task_tx_;
  I2C_HandleTypeDef* hi2c_;
  const uint8_t address_;
  u8g2_t u8g2_{};
  etl::array<Frame, 2> buffers_{};
  uint8_t tx_buf_[4] = {};  // Init / command staging buffer.
  uint8_t tx_len_ = 0;      // Bytes in tx_buf_.
  uint8_t command_[4] = {0x00, 0xB0, 0x00, 0x10};
  uint8_t draw_ = 0;  // Page buffer being drawn or sent.
  uint8_t page_ = 0;  // Current page, 0..8.
};

}  // namespace app

#endif

// Current Changes
// - u8g2_SetUserPtr
// Todo List
// - Important
//   - `tx_buf_` reuses `buffers_`
//   - Bit-field optimization
//   - u8x8 cad layer reuse: pack and send
//   - Polling within the main loop; asynchronous operations
//   - ByteCb status code: on I2C / DMA error
//   - hi2c_ unused
// - Functional
//   - SSD1315
//   - Screen off
//   - ByteCb fallback: strict

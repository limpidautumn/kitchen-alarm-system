#ifndef APP_SSD1306_HPP_
#define APP_SSD1306_HPP_

#include <cstdint>

#include "error.hpp"
#include "etl/array.h"
#include "i2c_bus.hpp"
#include "stm32f0xx_hal.h"
#include "u8g2.h"

namespace app {

class Ssd1306 {
 private:
  // Initiate a new I2C transfer task.
  // Also serves as the DMA transfer completion callback function.
  static void QueueNextXfer() noexcept;

 public:
  using DrawFn = void (*)(u8g2_t&);

  /// @brief I2C DMA task type.
  /// @note Needs to be passed when instantiating `I2cBus`.
  using Task = I2cTaskXmit<&QueueNextXfer>;

  Ssd1306() = delete;

  /// @brief I2C DMA task object.
  /// @note Needs to be passed when instantiating `I2cBus`.
  [[nodiscard]] static Task& task() noexcept { return task_; }

  /// @brief Initializes u8g2 and sends the init sequence.
  /// @param bus Bus that owns task(); used to drain during setup only.
  template <typename Bus>
  static void Init(Bus& bus) noexcept {
    u8g2_Setup_ssd1306_128x64_noname_1(&u8g2_, U8G2_R0, ByteCb, u8x8_dummy_cb);
    u8g2_SetI2CAddress(&u8g2_, kI2cAddress);

    HAL_Delay(100);

    // Add a comment here.
    total_txns_ = 0;
    buf_size_ = 0;
    u8g2_InitDisplay(&u8g2_);
    Drain(bus);

    // Add a comment here.
    total_txns_ = 0;
    buf_size_ = 0;
    u8g2_SetPowerSave(&u8g2_, 0);
    Drain(bus);
  }

  /// @brief Draws one page and queues its transfers; returns immediately.
  /// @param draw Draws the complete screen; called eight times per frame.
  static void Poll(DrawFn draw) noexcept {
    // Whether the next page to be drawn is the first page of a frame.
    static bool is_first_page = true;

    // Need a comment here.
    if (completed_txns_ != total_txns_) return;

    // Need a comment here.
    if (is_first_page) {
      u8g2_FirstPage(&u8g2_);
    }

    // Render the current page.
    draw(u8g2_);

    // Need a comment about u8g2_NextPage & ByteCb here.
    // Need a comment about the following variable initialization here.
    total_txns_ = 0;
    buf_size_ = 0;
    // Need a comment about u8g2_NextPage here.
    // Once all pages have been sent, the next page will be the first page.
    is_first_page = u8g2_NextPage(&u8g2_) == 0;

    // Need a comment about the following variable initialization here.
    completed_txns_ = 0;
    // Queue the first transfer.
    QueueNextXfer();
  }

  [[nodiscard]] static u8g2_t& gfx() noexcept { return u8g2_; }

 private:
  // Need a comment about the following constant here.
  static constexpr uint8_t kBufferSize = 140;
  // Need a comment about the following constant here.
  static constexpr uint8_t kMaxTransactions = 16;
  // I2C address of the SSD1306 screen.
  static constexpr uint8_t kI2cAddress = 0x3D << 1;

  // u8x8 byte callback: appends one transaction to buf_.
  static uint8_t ByteCb(u8x8_t*, uint8_t msg, uint8_t arg_int,
                        void* arg_ptr) noexcept {
    switch (msg) {
      case U8X8_MSG_BYTE_SEND: {
        if (buf_size_ + arg_int > kBufferSize) return 0;
        const auto* src = static_cast<const uint8_t*>(arg_ptr);
        for (uint8_t i = 0; i < arg_int; ++i) buf_[buf_size_ + i] = src[i];
        buf_size_ += arg_int;
        break;
      }
      case U8X8_MSG_BYTE_END_TRANSFER: {
        if (total_txns_ == kMaxTransactions) return 0;
        end_[total_txns_++] = buf_size_;
        break;
      }
      default: {
        break;
      }
    }
    return 1;
  }

  // Drains the I2C transfer tasks produced by one u8g2 call; setup-only.
  template <typename Bus>
  static void Drain(Bus& bus) noexcept {
    completed_txns_ = 0;
    QueueNextXfer();
    while (completed_txns_ != total_txns_) bus.Poll();
  }

  // Total size of `buf_`.
  inline static uint8_t buf_size_ = 0;
  // Total number of transactions.
  inline static uint8_t total_txns_ = 0;
  // Number of completed transactions.
  inline static volatile uint8_t completed_txns_ = 0;
  // Need a comment here.
  inline static Task task_{};
  // Need a comment here.
  inline static u8g2_t u8g2_{};
  // Need a comment here.
  inline static etl::array<uint8_t, kBufferSize> buf_{};
  // Need a comment here.
  inline static etl::array<uint8_t, kMaxTransactions> end_{};
};

inline void Ssd1306::QueueNextXfer() noexcept {
  if (++completed_txns_ == total_txns_) return;
  const uint8_t begin = completed_txns_ == 0 ? 0 : end_[completed_txns_ - 1];
  task_.Configure(kI2cAddress, buf_.data(), end_[completed_txns_] - begin);
  task_.Submit();  // Always successful.
  return;
}

}  // namespace app

#endif

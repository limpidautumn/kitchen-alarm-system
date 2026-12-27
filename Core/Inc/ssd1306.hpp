#ifndef APP_SSD1306_HPP_
#define APP_SSD1306_HPP_

#include <cstdint>

#include "error.hpp"
#include "etl/array.h"
#include "i2c_bus.hpp"
#include "stm32f0xx_hal.h"
#include "u8g2.h"

namespace app {

/// @brief Asynchronous SSD1306/SSD1315 128x64 OLED driver.
///
/// Drives exactly one panel at the fixed I2C address. u8g2 handles drawing and
/// the controller protocol; this class streams one page at a time through the
/// project's I2C DMA task.
///
/// Usage:
/// 1. Create the `I2cBus` with `Ssd1306::task()`.
/// 2. Call `Init(bus)` once from setup, after the I2C peripheral is ready.
/// 3. Call `Poll(draw)` from the main loop.
class Ssd1306 {
 private:
  // DMA transfer completion callback: advances `completed_txns_` and submits
  // the next transfer, if any.
  static void NextXfer() noexcept;

 public:
  using DrawFn = void (*)(u8g2_t&);

  /// @brief I2C DMA task type.
  using Task = I2cTaskXmit<&NextXfer>;

  Ssd1306() = delete;

  /// @brief Returns the I2C DMA task object.
  /// @note Pass it to the `I2cBus` constructor, then pass that bus to `Init()`:
  /// \code{.cpp}
  /// I2cBus<...> bus(..., Ssd1306::task(), ...);
  /// Ssd1306::Init(bus);
  /// \endcode
  [[nodiscard]] static constexpr Task& task() noexcept { return task_; }

  /// @brief Initializes u8g2 and sends the init sequence.
  /// @param bus `I2cBus` constructed with `task()`; used only to wait for setup
  /// transfers.
  template <typename Bus>
  static void Init(Bus& bus) noexcept {
    u8g2_Setup_ssd1306_i2c_128x64_noname_1(&u8g2_, U8G2_R0, ByteCb,
                                           u8x8_dummy_cb);
    u8g2_SetI2CAddress(&u8g2_, kI2cAddress);

    // Introduce a delay to allow the panel to power up.
    HAL_Delay(100);

    ResetQueue();
    u8g2_InitDisplay(&u8g2_);
    Drain(bus);

    ResetQueue();
    u8g2_SetPowerSave(&u8g2_, 0);
    Drain(bus);
  }

  /// @brief Requests display on/off; applied at the next frame boundary.
  /// @note Main loop only.
  static void SetPowerSave(bool save) noexcept { power_save_ = save; }

  /// @brief Draws one page and queues its transfers; returns immediately.
  /// @param draw Draws the complete screen; called eight times per frame.
  /// @note Main loop only. Call `I2cBus::Poll()` separately.
  static void Poll(DrawFn draw) noexcept {
    // True when the next page starts a new frame.
    static bool is_first_page = true;

    if (completed_txns_ != total_txns_) return;
    if (power_save_ != is_power_saving_) {
      ResetQueue();
      u8g2_SetPowerSave(&u8g2_, power_save_);
      is_power_saving_ = power_save_;
      is_first_page = true;
      completed_txns_ = 0;
      if (total_txns_ != 0) SubmitXfer(0);
      return;
    }
    if (is_power_saving_) return;
    if (is_first_page) u8g2_FirstPage(&u8g2_);
    draw(u8g2_);

    ResetQueue();
    is_first_page = u8g2_NextPage(&u8g2_) == 0;
    completed_txns_ = 0;
    if (total_txns_ != 0) SubmitXfer(0);
  }

  /// @brief Returns the u8g2 context for state-only configuration.
  /// @note Use for calls that do not access the bus, such as `u8g2_SetFont()`.
  /// Sending APIs (`SendBuffer`, `ClearDisplay`, `SetPowerSave`, ...) must not
  /// be used.
  [[nodiscard]] static u8g2_t& gfx() noexcept { return u8g2_; }

 private:
  // Maximum wire bytes in one batch.
  static constexpr uint8_t kWireBufferSize = 140;
  // Maximum transfers in one batch.
  // The init sequence uses all 16; a page uses 8.
  static constexpr uint8_t kMaxTransactions = 16;
  // 7-bit I2C address of the panel.
  static constexpr uint8_t kI2cAddress = 0x3D << 1;

  // u8x8 byte callback: appends one transfer to wire_buf_ and records its end.
  static uint8_t ByteCb(u8x8_t*, uint8_t msg, uint8_t arg_int,
                        void* arg_ptr) noexcept {
    switch (msg) {
      case U8X8_MSG_BYTE_SEND: {
        if (buf_size_ + arg_int > kWireBufferSize) return 0;
        const auto* src = static_cast<const uint8_t*>(arg_ptr);
        for (uint8_t i = 0; i < arg_int; ++i) wire_buf_[buf_size_ + i] = src[i];
        buf_size_ += arg_int;
        break;
      }
      case U8X8_MSG_BYTE_END_TRANSFER: {
        if (total_txns_ == kMaxTransactions) return 0;
        xfer_end_[total_txns_++] = buf_size_;
        break;
      }
      default: {
        break;
      }
    }
    return 1;
  }

  // Clears the counters of the current batch before u8g2 fills them.
  static void ResetQueue() noexcept {
    total_txns_ = 0;
    buf_size_ = 0;
  }

  // Submits transfer `index`; its bytes are [previous end, xfer_end_[index]).
  // Precondition: index < total_txns_.
  static void SubmitXfer(uint8_t index) noexcept {
    const uint8_t begin = index == 0 ? 0 : xfer_end_[index - 1];
    task_.Configure(kI2cAddress, wire_buf_.data() + begin,
                    xfer_end_[index] - begin);
    // Compiler barrier: publish the wire bytes, end offsets and task data
    // before the task is marked pending.
    asm volatile("" ::: "memory");
    task_.Submit();
  }

  // Drains all transfers of the current batch; setup only.
  template <typename Bus>
  static void Drain(Bus& bus) noexcept {
    completed_txns_ = 0;
    if (total_txns_ != 0) SubmitXfer(0);
    while (completed_txns_ != total_txns_) bus.Poll();
  }

  // Wire bytes of the current page.
  inline static etl::array<uint8_t, kWireBufferSize> wire_buf_{};
  // Number of bytes written to `wire_buf_`.
  inline static uint8_t buf_size_ = 0;
  // Number of transfers in the current batch.
  inline static uint8_t total_txns_ = 0;
  // End offset of each transfer in `wire_buf_`.
  inline static etl::array<uint8_t, kMaxTransactions> xfer_end_{};
  // Number of transfers completed.
  inline static volatile uint8_t completed_txns_ = 0;
  // DMA task used for all display transfers.
  inline static Task task_{};
  // u8g2 drawing and controller state.
  inline static u8g2_t u8g2_{};
  // Requested display power state (true means off).
  inline static bool power_save_ = false;
  // Applied display power state (true means off).
  inline static bool is_power_saving_ = false;
};

inline void Ssd1306::NextXfer() noexcept {
  const uint8_t cplt_txns = completed_txns_ + 1;
  completed_txns_ = cplt_txns;
  if (cplt_txns == total_txns_) return;
  SubmitXfer(cplt_txns);
}

}  // namespace app

#endif

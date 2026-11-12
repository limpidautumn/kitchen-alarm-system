#ifndef APP_INPUT_HPP
#define APP_INPUT_HPP

#include <cstdint>

#include "etl/delegate.h"
#include "etl/integral_limits.h"
#include "interrupt_guard.hpp"
#include "pending.hpp"
#include "stm32f030x6.h"
#include "stm32f0xx_hal.h"
#include "stm32f0xx_hal_cortex.h"
#include "stm32f0xx_hal_gpio.h"
#include "time_base.hpp"

namespace app {

// Debounced digital input on an EXTI line.
//
// `kPortBase` is `GPIOA_BASE`, `GPIOB_BASE`, ... ; `kPin` is a single
// `GPIO_PIN_x` mask; `kDebounceUs` is the debounce window in microseconds.
//
// Call `Setup(callback)` once to store the callback and latch the initial
// level. Call `HandleInterrupt(pin)` from `HAL_GPIO_EXTI_Callback`. Call
// `Poll()` from the main loop.
//
// Contract:
// - The EXTI line and its NVIC IRQ must be enabled by CubeMX; `Setup` does not
//   enable them.
// - Call `Setup` once, after `TimeBase16` is running. It is not a
//   re-initializer. `Setup` does not cancel a pending debounce task or clear
//   `pending_`; a second call inherits whatever the previous call left behind.
template <uintptr_t kPortBase, uint16_t kPin, uint16_t kDebounceUs>
class DebouncedDigitalInput {
 public:
  static_assert(kPin != 0 && (kPin & (kPin - 1)) == 0,
                "kPin must be a single GPIO_PIN_x mask");
  static_assert(kPin <= GPIO_PIN_15, "kPin must be a port pin");
  static_assert(kDebounceUs > 0 && kDebounceUs < 0x8000,
                "debounce must fit the 16-bit microsecond time base");

  using Callback = etl::delegate<void(bool)>;

  DebouncedDigitalInput() = delete;

  // Stores callback and reads the initial level.
  static void Setup(const Callback& callback) noexcept {
    callback_ = callback;
    stable_ = RawRead();
  }

  // Most recent debounced level. True means logic high.
  [[nodiscard]] static bool Read() noexcept { return stable_; }

  // Call from the main loop, preferably before `pending_us.Run()`.
  static void Poll() noexcept {
    if (!pending_) return;
    PollPending();
  }

  // Call from `HAL_GPIO_EXTI_Callback`.
  static void HandleInterrupt(uint16_t pin) noexcept {
    if (pin != kPin) return;
    pending_ = true;
  }

 private:
  using Task = etl::delegate<void()>;

  [[gnu::noinline]] static void PollPending() noexcept {
    pending_ = false;
    pending_us.Remove(kDebounceTask);
    if (RawRead() != stable_) {
      pending_us.PushWithExecTime(kDebounceTask,
                                  TimeBase16::Now() + kDebounceUs);
    }
  }

  static void OnDebounce() noexcept {
    // No critical section: `pending_` is the only state shared with the ISR,
    // and the ISR only sets it. Sample the pin before testing `pending_`: an
    // edge before the sample is handled by the ISR before the test, so the
    // sample is discarded; an edge after the sample leaves the sample valid.
    // `stable_` and `callback_` are main-loop only.
    bool level = RawRead();

    // A newer edge has arrived; `Poll` will restart the timer.
    if (pending_) return;

    if (level == stable_) return;

    // A stable state change was recorded.
    stable_ = level;
    callback_.call_if(level);
  }

  [[nodiscard]] static bool RawRead() noexcept {
    return (reinterpret_cast<GPIO_TypeDef*>(kPortBase)->IDR & kPin) != 0;
  }

  static constexpr Task kDebounceTask{Task::create<&OnDebounce>()};

  static inline Callback callback_;
  static inline bool stable_ = false;
  static inline volatile bool pending_ = false;
};

// How encoder positions outside [0, count_limit) are handled.
enum class EncoderOverflowMethod : uint8_t {
  kWrap,  // Wrap modulo count_limit.
  kClamp  // Clamp to [0, count_limit).
};

// Configuration for IncrementalEncoderInput.
struct EncoderConfig {
  // Position range is [0, count_limit). Must be > 0.
  uint16_t count_limit = 1;
  // Overflow handling for positions outside the range.
  EncoderOverflowMethod overflow_method = EncoderOverflowMethod::kClamp;
};

// Polls an incremental encoder and maintains its absolute position. Provides
// methods for position, configuration, and callbacks.
//
// All operations must be called only from the main-loop context (app::Loop),
// except ReadPosition(), which is read-only and may be called from any context.
template <uintptr_t kTimerBase>
class IncrementalEncoderInput {
 public:
  using Callback = etl::delegate<void(uint16_t)>;

  IncrementalEncoderInput = delete;

  // Main loop only. Starts the timer.
  // Contract: the timer is fully initialized by CubeMX.
  static void Setup() noexcept { Timer()->CR1 |= TIM_CR1_CEN; }

  // Main loop only. Sets the position-change callback.
  static void SetCallback(const Callback& callback) noexcept {
    callback_ = callback;
  }

  // Main loop only. Sets the absolute position; notifies on change.
  static void SetPosition(uint16_t position) noexcept {
    HandleOverflow(position, config_.overflow_method);
    if (position_ == position) return;
    position_ = position;
    callback_.call_if();
  }

  // Main loop only. Updates the configuration and reapplies it to the current
  // position. If this changes the position, the callback is invoked.
  static void SetConfig(const EncoderConfig& config) noexcept {
    config_ = config;
    SetPosition(position_);
  }

  // Main loop only. Updates configuration and position together, avoiding an
  // intermediate callback invocation.
  static void SetConfigAndPosition(const EncoderConfig& config,
                                   uint16_t position) noexcept {
    config_ = config;
    SetPosition(position);
  }

  // Returns the current absolute position. Read-only; may be called from any
  // context.
  [[nodiscard]] static uint16_t ReadPosition() noexcept { return position_; }

  // Main loop only. Samples the timer and updates the absolute position.
  static void Poll() noexcept {
    const uint16_t count = RawRead();
    const uint16_t position = count - last_count_ + position_;
    last_count_ = count;
    SetPosition(position);
  }

 private:
  static constexpr uint16_t kHalf =
      uint16_t{1} << (etl::integral_limits<uint16_t>::bits - 1);

  [[nodiscard]] static TIM_TypeDef* Timer() noexcept {
    return reinterpret_cast<TIM_TypeDef*>(kTimerBase);
  }

  [[nodiscard]] static uint16_t RawRead() noexcept { return Timer()->CNT; }

  static void HandleOverflow(uint16_t& x, EncoderConfig method) {
    if (x < config_.count_limit) return;  // No overflow occurred.

    // [count_limit, boundary): Overflow in the positive direction.
    // [boundary, UINT16_MAX): Overflow in the negative direction.
    const uint16_t boundary = kHalf + config_.count_limit >> 1;

    if (method == EncoderOverflowMethod::kWrap) {
      if (x < boundary) {
        x -= config_.count_limit;
      } else {
        x += config_.count_limit;
      }
      if (x < config_.count_limit) return;
      [&]() [[gnu::noinline]] {
        if (x < boundary) {
          x = static_cast<uint16_t>(x % config_.count_limit);
        } else {
          const uint16_t rem = static_cast<uint16_t>(-x) % config_.count_limit;
          x = static_cast<uint16_t>(rem ? config_.count_limit - rem : 0);
        }
      }();
    } else if (method == EncoderOverflowMethod::kClamp) {
      x = (x < boundary) ? count_limit - 1 : 0;
    }
  }

  static inline uint16_t last_count_ = 0;
  static inline EncoderConfig config_ = {};
  static inline uint16_t position_ = 0;  // in [0, count_limit_)
  static inline Callback callback_ = {};
};

}  // namespace app

#endif

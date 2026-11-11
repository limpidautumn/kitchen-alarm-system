#ifndef APP_INPUT_HPP
#define APP_INPUT_HPP

#include <etl/private/delegate_cpp11.h>

#include <cstdint>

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
  using Callback = etl::delegate<void(bool)>;
  static_assert(kPin != 0 && (kPin & (kPin - 1)) == 0,
                "kPin must be a single GPIO_PIN_x mask");
  static_assert(kPin <= GPIO_PIN_15, "kPin must be a port pin");
  static_assert(kDebounceUs > 0 && kDebounceUs < 0x8000,
                "debounce must fit the 16-bit microsecond time base");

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

}  // namespace app

#endif

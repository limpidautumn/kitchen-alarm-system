#ifndef APP_OUTPUT_HPP_
#define APP_OUTPUT_HPP_

#include <cstdint>

#include "interrupt_guard.hpp"
#include "stm32f0xx_hal.h"

namespace app {

// A push-pull output emulated with the pin's internal weak pull-up and
// pull-down resistors. The pin must be configured as an input.
template <uintptr_t kPortBase, uint32_t kPin>
class WeakPushPull {
 public:
  static_assert(kPin != 0 && (kPin & (kPin - 1)) == 0,
                "kPin must be a single GPIO_PIN_x mask");
  static_assert(kPin <= GPIO_PIN_15, "kPin must be a port pin");

  // Emits the requested weak logic level on the pin.
  // `high`: true selects the weak pull-up, false the weak pull-down.
  [[gnu::always_inline]] static void Write(bool high) noexcept {
    Set(high ? kPullUp : kPullDown);
  }

 private:
  static constexpr uint32_t kShift = [] {
    uint32_t shift = 0;
    for (uint32_t pin = kPin; pin > 1; pin >>= 1) shift += 2;
    return shift;
  }();
  static constexpr uint32_t kMask = 3u << kShift;
  static constexpr uint32_t kPullUp = 1u << kShift;
  static constexpr uint32_t kPullDown = 2u << kShift;

  [[gnu::always_inline]] static GPIO_TypeDef* Port() noexcept {
    return reinterpret_cast<GPIO_TypeDef*>(kPortBase);
  }

  [[gnu::always_inline]] static void Set(uint32_t pull) noexcept {
    const InterruptGuard guard;
    GPIO_TypeDef* const port = Port();
    port->PUPDR = (port->PUPDR & ~kMask) | pull;
  }
};

// A push-pull output. The pin must be configured as an output.
template <uintptr_t kPortBase, uint32_t kPin>
class PushPull {
 public:
  static_assert(kPin != 0 && (kPin & (kPin - 1)) == 0,
                "kPin must be a single GPIO_PIN_x mask");
  static_assert(kPin <= GPIO_PIN_15, "kPin must be a port pin");

  // Sets the output level. Safe from interrupt context.
  [[gnu::always_inline]] static void Write(bool high) noexcept {
    HAL_GPIO_WritePin(Port(), kPin, high ? GPIO_PIN_SET : GPIO_PIN_RESET);
  }

 private:
  [[gnu::always_inline]] static GPIO_TypeDef* Port() noexcept {
    return reinterpret_cast<GPIO_TypeDef*>(kPortBase);
  }
};

}  // namespace app

#endif

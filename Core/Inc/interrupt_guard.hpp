#ifndef APP_INTERRUPT_GUARD_HPP
#define APP_INTERRUPT_GUARD_HPP

#include <cstdint>

#include "stm32f0xx.h"

namespace app {

// Saves PRIMASK and disables interrupts for the lifetime of the guard.
class InterruptGuard {
 public:
  InterruptGuard() : primask_(__get_PRIMASK()) { __disable_irq(); }
  ~InterruptGuard() { __set_PRIMASK(primask_); }

  InterruptGuard(const InterruptGuard&) = delete;
  InterruptGuard& operator=(const InterruptGuard&) = delete;

 private:
  const uint32_t primask_;
};

}  // namespace app

#endif

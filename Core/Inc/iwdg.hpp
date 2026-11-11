#ifndef APP_IWDG_HPP
#define APP_IWDG_HPP

#include "iwdg.h"
#include "stm32f0xx_hal.h"

namespace app::iwdg {

inline void Setup() {
#if defined(DEBUG)
  __HAL_DBGMCU_FREEZE_IWDG();
#endif
}

inline void Refresh() {
  // Refresh period is 204.7: counts to 2047 when fLSI = 40 kHz with PSC = 4.
  constexpr uint32_t kRefreshPeriodMs = 205;

  static uint32_t last_refresh_ms_ = 0;

  const uint32_t now = HAL_GetTick();
  if (now - last_refresh_ms_ < kRefreshPeriodMs) return;
  last_refresh_ms_ = now;
  IWDG->KR = IWDG_KEY_RELOAD;
}

}  // namespace app::iwdg

#endif

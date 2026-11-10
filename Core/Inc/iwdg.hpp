#ifndef APP_IWDG_HPP
#define APP_IWDG_HPP

#include "iwdg.h"
#include "stm32f0xx_hal.h"

namespace app {

class Iwdg {
 public:
  constexpr explicit Iwdg(IWDG_HandleTypeDef* hiwdg) : hiwdg_(hiwdg) {}
  Iwdg(const Iwdg&) = delete;

  void Setup() const {
#if defined(DEBUG)
    __HAL_DBGMCU_FREEZE_IWDG();
#endif
  }
  void Refresh() const { HAL_IWDG_Refresh(hiwdg_); }

 private:
  IWDG_HandleTypeDef* const hiwdg_;
};

inline constexpr Iwdg iwdg{&hiwdg};

}  // namespace app

#endif

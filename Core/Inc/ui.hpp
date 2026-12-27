#ifndef APP_APP_HPP_
#define APP_APP_HPP_

#include "stm32f0xx_hal.h"
#include "u8g2.h"

namespace app::ui {

void Setup() noexcept;
void Poll() noexcept;

void DrawUi(u8g2_t& gfx) noexcept;

// It is assumed that these methods will be called exactly once for each key
// press and release event.
void OnKey1Changed() noexcept;
void OnKey2Changed() noexcept;

// This method is assumed to be called on every encoder change event.
void OnEncoderChanged() noexcept;

}  // namespace app::ui

#endif

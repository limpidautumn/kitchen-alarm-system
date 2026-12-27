#ifndef APP_XBM_HPP_
#define APP_XBM_HPP_

#include <cstddef>
#include <cstdint>

#include "../Bitmap/icon_back.xbm"
#include "../Bitmap/icon_disabled.xbm"
#include "../Bitmap/icon_forward.xbm"
#include "../Bitmap/icon_info.xbm"
#include "../Bitmap/icon_pause.xbm"
#include "../Bitmap/icon_reset.xbm"
#include "../Bitmap/icon_settings.xbm"
#include "../Bitmap/icon_smoke_ng.xbm"
#include "../Bitmap/icon_smoke_ok.xbm"
#include "../Bitmap/icon_start.xbm"
#include "../Bitmap/icon_timer.xbm"
#include "../Bitmap/icon_water_ng.xbm"
#include "../Bitmap/icon_water_ok.xbm"
#include "etl/array.h"
#include "etl/binary.h"
#include "u8g2.h"

namespace app {

// X11 XBM view for u8g2.
template <uint16_t kWidth, uint16_t kHeight>
struct Xbm {
  const uint8_t* bits;

  void Draw(u8g2_t& gfx, uint16_t x, uint16_t y) const noexcept {
    u8g2_DrawXBM(&gfx, x, y, kWidth, kHeight, bits);
  }
};

namespace icons {

inline constexpr Xbm<icon_forward_width, icon_forward_height> kForward{
    icon_forward_bits};
inline constexpr Xbm<icon_back_width, icon_back_height> kBack{icon_back_bits};
inline constexpr Xbm<icon_timer_width, icon_timer_height> kTimer{
    icon_timer_bits};
inline constexpr Xbm<icon_start_width, icon_start_height> kStart{
    icon_start_bits};
inline constexpr Xbm<icon_pause_width, icon_pause_height> kPause{
    icon_pause_bits};
inline constexpr Xbm<icon_reset_width, icon_reset_height> kReset{
    icon_reset_bits};
inline constexpr Xbm<icon_info_width, icon_info_height> kInfo{icon_info_bits};
inline constexpr Xbm<icon_settings_width, icon_settings_height> kSettings{
    icon_settings_bits};
inline constexpr Xbm<icon_water_ok_width, icon_water_ok_height> kWaterOk{
    icon_water_ok_bits};
inline constexpr Xbm<icon_water_ng_width, icon_water_ng_height> kWaterNg{
    icon_water_ng_bits};
inline constexpr Xbm<icon_smoke_ok_width, icon_smoke_ok_height> kSmokeOk{
    icon_smoke_ok_bits};
inline constexpr Xbm<icon_smoke_ng_width, icon_smoke_ng_height> kSmokeNg{
    icon_smoke_ng_bits};
inline constexpr Xbm<icon_disabled_width, icon_disabled_height> kDisabled{
    icon_disabled_bits};

}  // namespace icons
}  // namespace app

#endif  // APP_XBM_HPP_

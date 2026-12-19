#include "ui.hpp"

#include <etl/tuple.h>

#include <cstddef>
#include <cstdint>

#include "devices.hpp"
#include "error.hpp"
#include "etl/array.h"
#include "etl/type_traits.h"
#include "etl/utility.h"
#include "font.hpp"
#include "input.hpp"
#include "serial_tick.hpp"
#include "smooth.hpp"
#include "ssd1306.hpp"
#include "stm32f0xx_hal.h"
#include "u8g2.h"
#include "xbm.hpp"

namespace app::ui {

namespace {

void TimerExpireCb() noexcept;
void OnInteraction() noexcept;
etl::tuple<EncoderConfig, uint16_t> GetEncoderConfig() noexcept;

constexpr uint16_t kScreenWidth = 128;
constexpr uint16_t kScreenHeight = 64;

constexpr uint16_t kEntryHeight = 20;
constexpr uint16_t kEntryGapY = 2;
template <auto kEntry>
constexpr uint16_t kEntryY = [] {
  constexpr auto kIndex = static_cast<uint16_t>(kEntry);
  static_assert(kIndex < 3);
  return kIndex * (kEntryHeight + kEntryGapY);
}();

constexpr uint16_t kIconWidth = 20;
constexpr uint16_t kIconGapXY = 5;

enum class Focus : uint8_t {
  kTimerForward,
  kTimerBack,
  kTimerMinutes,
  kTimerMinuteAdjust,
  kTimerSeconds,
  kTimerSecondAdjust,
  kTimerStart,
  kTimerReset,
  kRunningTimerBack,
  kRunningTimerPause,
  kInfoForward,
  kInfoBack,
  kSettingsForward,
  kSettingsBack,
  kSettingsWaterSensor,
  kSettingsWaterSensorConfigure,
  kSettingsSmokeSensor,
  kSettingsSmokeSensorConfigure,
  kCount,  ///< Used as a sentinel and invalid value.
} focus;

constexpr uint8_t kFocusCount = static_cast<uint8_t>(Focus::kCount);

enum class Page : uint8_t {
  kMenu,
  kTimer,
  kTimerMinuteAdjust,
  kTimerSecondAdjust,
  kRunningTimer,
  kInfo,
  kSettings,
  kSettingsWaterSensorConfigure,
  kSettingsSmokeSensorConfigure,
  kCount,  ///< Used as a sentinel and invalid value.
};

constexpr uint8_t kPageCount = static_cast<uint8_t>(Page::kCount);

constexpr Page PageOf(Focus f) noexcept {
  switch (f) {
    using enum Focus;
    case kTimerForward:
    case kInfoForward:
    case kSettingsForward:
      return Page::kMenu;
    case kTimerBack:
    case kTimerStart:
    case kTimerReset:
    case kTimerMinutes:
    case kTimerSeconds:
      return Page::kTimer;
    case kTimerMinuteAdjust:
      return Page::kTimerMinuteAdjust;
    case kTimerSecondAdjust:
      return Page::kTimerSecondAdjust;
    case kRunningTimerBack:
    case kRunningTimerPause:
      return Page::kRunningTimer;
    case kInfoBack:
      return Page::kInfo;
    case kSettingsBack:
    case kSettingsWaterSensor:
    case kSettingsSmokeSensor:
      return Page::kSettings;
    case kSettingsWaterSensorConfigure:
      return Page::kSettingsWaterSensorConfigure;
    case kSettingsSmokeSensorConfigure:
      return Page::kSettingsSmokeSensorConfigure;
    case kCount:
      return Page::kCount;
  }
  __builtin_unreachable();
}

constexpr auto kFocusTable = [] {
  etl::array<etl::pair<etl::array<Focus, kFocusCount>, uint8_t>, kPageCount>
      t{};
  for (uint8_t i = 0; i < kFocusCount; ++i) {
    auto f = static_cast<Focus>(i);
    auto& e = t[static_cast<uint8_t>(PageOf(f))];
    e.first[e.second++] = f;
  }
  return t;
}();

constexpr auto FocusesOf(Page p) noexcept {
  return kFocusTable[static_cast<uint8_t>(p)].first;
}

constexpr auto FocusCountOf(Page p) noexcept {
  return kFocusTable[static_cast<uint8_t>(p)].second;
}

constexpr auto kFocusIndex = [] {
  etl::array<uint8_t, kFocusCount> idx{};
  for (const auto& [a, n] : kFocusTable)
    for (uint8_t i = 0; i < n; ++i)
      idx[static_cast<uint8_t>(a[i])] = static_cast<uint8_t>(i);
  return idx;
}();

inline constexpr uint8_t FocusIndexOf(Focus f) noexcept {
  return kFocusIndex[static_cast<uint8_t>(f)];
}

namespace menu {
enum class MenuIndex : uint8_t { kTimer = 0, kInfo, kSettings };

/// @name Menu item icon and back icon
/// @{
constexpr uint16_t kMenuIconX = 0;
constexpr uint16_t kMenuIconWidth = kIconWidth;

template <auto kEntry, auto kIcon>
void DrawIcon(u8g2_t& gfx) noexcept {
  kIcon.Draw(gfx, kMenuIconX + kIconGapXY, kEntryY<kEntry> + kIconGapXY);
}
/// @}

/// @name Menu item text
/// @{
constexpr uint16_t kTextX = kMenuIconX + kMenuIconWidth + 0;
constexpr uint16_t kTextWidth = 58;
constexpr const uint8_t* kTextFont = u8g2_font_7x13_ui;
constexpr uint16_t kTextGapX = 0;  // Designed next to the icon.
constexpr uint16_t kTextGapY = (kEntryHeight - 8) / 2;

template <MenuIndex kEntry>
void DrawText(u8g2_t& gfx, const char* str) noexcept {
  u8g2_SetFont(&gfx, kTextFont);
  u8g2_DrawStr(&gfx, kTextX + kTextGapX,
               kEntryY<kEntry> + kEntryHeight - kTextGapY, str);
}
/// @}

/// @name Forward icon
/// @{
constexpr uint16_t kForwardX = kTextX + kTextWidth;
constexpr uint16_t kForwardWidth = kIconWidth;

template <MenuIndex kEntry>
void DrawForward(u8g2_t& gfx) noexcept {
  icons::kForward.Draw(gfx, kForwardX + kIconGapXY,
                       kEntryY<kEntry> + kIconGapXY);
}
/// @}

/// @name Dividing line on the right
/// @{
constexpr uint16_t kLineXOnExpand = kForwardX + kForwardWidth + 5;
constexpr uint16_t kLineXOnCollapse = kMenuIconX + kMenuIconWidth + 5;
/// @}

void DrawMenu(u8g2_t& gfx) noexcept {
  switch (PageOf(focus)) {
    using enum Page;
    case kMenu:
      // Timer
      DrawIcon<MenuIndex::kTimer, icons::kTimer>(gfx);
      DrawText<MenuIndex::kTimer>(gfx, "Timer");
      DrawForward<MenuIndex::kTimer>(gfx);
      // Info
      DrawIcon<MenuIndex::kInfo, icons::kInfo>(gfx);
      DrawText<MenuIndex::kInfo>(gfx, "Info");
      DrawForward<MenuIndex::kInfo>(gfx);
      // Settings
      DrawIcon<MenuIndex::kSettings, icons::kSettings>(gfx);
      DrawText<MenuIndex::kSettings>(gfx, "Settings");
      DrawForward<MenuIndex::kSettings>(gfx);
      // Dividing line
      u8g2_DrawVLine(&gfx, kLineXOnExpand, 0, kScreenHeight);
      break;
    case kTimer:
    case kRunningTimer:
      DrawIcon<0, icons::kTimer>(gfx);
      DrawIcon<1, icons::kBack>(gfx);
      u8g2_DrawVLine(&gfx, kLineXOnCollapse, 0, kScreenHeight);
      break;
    case kInfo:
      DrawIcon<0, icons::kInfo>(gfx);
      DrawIcon<1, icons::kBack>(gfx);
      u8g2_DrawVLine(&gfx, kLineXOnCollapse, 0, kScreenHeight);
      break;
    case kSettings:
      DrawIcon<0, icons::kSettings>(gfx);
      DrawIcon<1, icons::kBack>(gfx);
      u8g2_DrawVLine(&gfx, kLineXOnCollapse, 0, kScreenHeight);
      break;
    case kTimerMinuteAdjust:
    case kTimerSecondAdjust:
    case kSettingsWaterSensorConfigure:
    case kSettingsSmokeSensorConfigure:
      break;
    case kCount:
      Error::Fatal();
  }
}

}  // namespace menu

namespace timer {

template <auto kTimeoutCb>
class Timer {
 public:
  Timer() = default;
  Timer(const Timer&) = delete;
  Timer& operator=(const Timer&) = delete;

  bool Running() noexcept { return is_running; }

  void Start() noexcept {
    if (is_running) Error::Fatal();
    target_time =
        SerialTick<uint32_t>::Deadline(HAL_GetTick(), 1000 * remaining_time);
    is_running = true;
  }

  void Stop() noexcept {
    if (!is_running) Error::Fatal();
    is_running = false;
  }

  void Poll() noexcept {
    if (!is_running) return;
    const uint32_t now = HAL_GetTick();
    if (SerialTick<uint32_t>::HasReached(now, target_time)) {
      is_running = false;
      remaining_time = 0;  // Clear to zero to avoid remaining when stuck.
      kTimeoutCb();
      return;
    }
    remaining_time = SerialTick<uint32_t>::Elapsed(target_time, now) / 1000;
  }

  uint32_t MinutesPart() const noexcept { return remaining_time / 60; }
  uint32_t SecondsPart() const noexcept { return remaining_time % 60; }
  uint32_t Seconds() const noexcept { return remaining_time; }

  void Reset() noexcept {
    if (is_running) Error::Fatal();
    remaining_time = 0;
  }

  void SetMinutesPart(uint32_t x) noexcept {
    remaining_time = SecondsPart() + 60 * x;
  }

  void SetSecondsPart(uint32_t x) noexcept {
    remaining_time = 60 * MinutesPart() + x;
  }

 private:
  uint32_t target_time = 0;     // In milliseconds.
  uint32_t remaining_time = 0;  // In seconds. UI drawing reference.
  bool is_running = false;
};

Timer<TimerExpireCb> timer;

/// @name Time remaining
/// @{
constexpr const uint8_t* kTextFont = u8g2_font_logisoso18_tn;
constexpr uint16_t kFontWidth = 11;
constexpr uint16_t kTextWidth = kFontWidth * 2;
constexpr uint16_t kFontHeight = 18;
constexpr uint16_t kTextY = 23;
constexpr uint16_t kMinutesTextX = kIconWidth + 15;
constexpr uint16_t kColX = kMinutesTextX + kTextWidth + 6;
constexpr uint16_t kColY = kTextY + kFontHeight / 2;
constexpr uint16_t kColY1 = kColY - kFontHeight / 3;
constexpr uint16_t kColY2 = kColY + kFontHeight / 3;
constexpr uint16_t kColR = 1;
constexpr uint16_t kSecondsTextX = kColX + 6;
constexpr uint16_t kCursorGapXY = 2;

void DrawMinutes(u8g2_t& gfx) noexcept {
  constexpr uint16_t kY = kTextY + kFontHeight;
  u8g2_SetFont(&gfx, kTextFont);
  const uint32_t m = timer.MinutesPart();
  u8g2_DrawGlyph(&gfx, kMinutesTextX, kY, '0' + m / 10);
  u8g2_DrawGlyph(&gfx, kMinutesTextX + kFontWidth, kY, '0' + m % 10);
}

void DrawSeconds(u8g2_t& gfx) noexcept {
  constexpr uint16_t kY = kTextY + kFontHeight;
  u8g2_SetFont(&gfx, kTextFont);
  const uint32_t s = timer.SecondsPart();
  u8g2_DrawGlyph(&gfx, kSecondsTextX, kY, '0' + s / 10);
  u8g2_DrawGlyph(&gfx, kSecondsTextX + kFontWidth, kY, '0' + s % 10);
}

void DrawTimeRemaining(u8g2_t& gfx) noexcept {
  switch (PageOf(focus)) {
    using enum Page;
    case kTimerMinuteAdjust:
      DrawMinutes(gfx);
      break;
    case kTimerSecondAdjust:
      DrawSeconds(gfx);
      break;
    case kTimer:
    case kRunningTimer:
      DrawMinutes(gfx);
      u8g2_DrawBox(&gfx, kColX - kColR, kColY1 - kColR, 2 * kColR, 2 * kColR);
      u8g2_DrawBox(&gfx, kColX - kColR, kColY2 - kColR, 2 * kColR, 2 * kColR);
      DrawSeconds(gfx);
      break;
    case kCount:
      Error::Fatal();
    default:
      break;
  }
}
/// @}

/// @name Controls
/// @{
constexpr uint16_t kControlsY = kScreenHeight - kIconWidth;
constexpr uint16_t kPauseX = kScreenWidth / 2 - kIconWidth / 2;
constexpr uint16_t kControlsGapX = 10;
constexpr uint16_t kResetX = kScreenWidth / 2 + kControlsGapX / 2;
constexpr uint16_t kStartX = kResetX - kControlsGapX - kIconWidth;

void DrawControls(u8g2_t& gfx) noexcept {
  switch (PageOf(focus)) {
    using enum Page;
    case kTimer:
      icons::kStart.Draw(gfx, kStartX + kIconGapXY, kControlsY + kIconGapXY);
      icons::kReset.Draw(gfx, kResetX + kIconGapXY, kControlsY + kIconGapXY);
      break;
    case kRunningTimer:
      icons::kPause.Draw(gfx, kPauseX + kIconGapXY, kControlsY + kIconGapXY);
      break;
    case kCount:
      Error::Fatal();
    default:
      break;
  }
}
/// @}

/// @name Dividing line on the right
/// @{
constexpr uint16_t kLineX = kScreenWidth - kIconWidth - 5;

void DrawDividingLine(u8g2_t& gfx) noexcept {
  switch (PageOf(focus)) {
    using enum Page;
    case kTimer:
    case kRunningTimer:
      u8g2_DrawVLine(&gfx, kLineX, 0, kScreenHeight);
      break;
    case kCount:
      Error::Fatal();
    default:
      break;
  }
}
/// @}

void DrawTimer(u8g2_t& gfx) noexcept {
  DrawTimeRemaining(gfx);
  DrawControls(gfx);
  DrawDividingLine(gfx);
}

}  // namespace timer

namespace info {

enum class SensorType : uint8_t { kWater = 0, kSmoke };
enum class State : uint8_t { kExpanded, kCollapsed };

/// @name Status icon and flash indicator
/// @{
constexpr uint16_t kInfoIconXOnExpand = 30;
constexpr uint16_t kInfoIconXOnCollapse = kScreenWidth - kIconWidth;
constexpr uint16_t kInfoIconWidth = kIconWidth;

template <State kState>
constexpr uint16_t kInfoIconX = [] {
  switch (kState) {
    case State::kCollapsed:
      return kInfoIconXOnCollapse;
    case State::kExpanded:
      return kInfoIconXOnExpand;
  }
}();

template <SensorType kSensor, State kState>
void DrawFlashIndicator(u8g2_t& gfx) noexcept {
  constexpr uint16_t kX = kInfoIconX<kState>;
  constexpr uint16_t kY = kEntryY<kSensor>;
  constexpr uint16_t kWidth = kIconWidth;

  if (devices::alarm::IsFlashSyncLightOn()) {
    u8g2_SetDrawColor(&gfx, 2);
    u8g2_DrawBox(&gfx, kX, kY, kWidth, kWidth);
    u8g2_SetDrawColor(&gfx, 1);
  }
}

template <SensorType kSensor, State kState>
void DrawIcon(u8g2_t& gfx) noexcept {
  constexpr uint16_t kX = kInfoIconX<kState> + kIconGapXY;
  constexpr uint16_t kY = kEntryY<kSensor> + kIconGapXY;
  switch (kSensor) {
    using enum SensorType;
    using enum devices::sensor::Status;
    case kWater:
      switch (devices::sensor::Read<devices::WaterSensor>()) {
        case kOk:
          icons::kWaterOk.Draw(gfx, kX, kY);
          break;
        case kNg:
          icons::kWaterNg.Draw(gfx, kX, kY);
          DrawFlashIndicator<kSensor, kState>(gfx);
          break;
        case kDisabled:
          icons::kDisabled.Draw(gfx, kX, kY);
      }
      break;
    case kSmoke:
      switch (devices::sensor::Read<devices::SmokeSensor>()) {
        case kOk:
          icons::kSmokeOk.Draw(gfx, kX, kY);
          break;
        case kNg:
          icons::kSmokeNg.Draw(gfx, kX, kY);
          DrawFlashIndicator<kSensor, kState>(gfx);
          break;
        case kDisabled:
          icons::kDisabled.Draw(gfx, kX, kY);
      }
  }
}
/// @}

/// @name Status text
/// @{
constexpr uint16_t kTextX = kInfoIconXOnExpand + kInfoIconWidth;
[[gnu::unused]] constexpr uint16_t kTextWidth = 7 * 11;  // Overflow 1 pixel
constexpr const uint8_t* kTextFont = u8g2_font_7x13_ui;
constexpr uint16_t kTextGapX = 2;
constexpr uint16_t kTextGapY = (kEntryHeight - 8) / 2;

template <SensorType kSensor>
void DrawText(u8g2_t& gfx) noexcept {
  u8g2_SetFont(&gfx, kTextFont);
  constexpr uint16_t kX = kTextX + kTextGapX;
  constexpr uint16_t kY = kEntryY<kSensor> + kEntryHeight - kTextGapY;
  switch (kSensor) {
    using enum SensorType;
    using enum devices::sensor::Status;
    case kWater:
      switch (devices::sensor::Read<devices::WaterSensor>()) {
        case kOk:
          u8g2_DrawStr(&gfx, kX, kY, "Water DRY  ");
          break;
        case kNg:
          u8g2_DrawStr(&gfx, kX, kY, "Water LEAK ");
          break;
        case kDisabled:
          u8g2_DrawStr(&gfx, kX, kY, "Water DIS  ");
      }
      break;
    case kSmoke:
      switch (devices::sensor::Read<devices::SmokeSensor>()) {
        case kOk:
          u8g2_DrawStr(&gfx, kX, kY, "Smoke CLEAR");
          break;
        case kNg:
          u8g2_DrawStr(&gfx, kX, kY, "Smoke SMOKE");
          break;
        case kDisabled:
          u8g2_DrawStr(&gfx, kX, kY, "Smoke DIS  ");
      }
  }
}
/// @}

void DrawInfo(u8g2_t& gfx) noexcept {
  switch (PageOf(focus)) {
    using enum Page;
    case kInfo:
      DrawIcon<SensorType::kWater, State::kExpanded>(gfx);
      DrawText<SensorType::kWater>(gfx);
      DrawIcon<SensorType::kSmoke, State::kExpanded>(gfx);
      DrawText<SensorType::kSmoke>(gfx);
      break;
    case kMenu:
    case kTimer:
    case kRunningTimer:
      DrawIcon<SensorType::kWater, State::kCollapsed>(gfx);
      DrawIcon<SensorType::kSmoke, State::kCollapsed>(gfx);
      break;
    case kTimerMinuteAdjust:
    case kTimerSecondAdjust:
    case kSettings:
    case kSettingsWaterSensorConfigure:
    case kSettingsSmokeSensorConfigure:
      break;
    case kCount:
      Error::Fatal();
  }
}

}  // namespace info

namespace settings {

enum class Item : uint8_t { kWaterSensor = 0, kSmokeSensor };

using devices::sensor::contact_mode;
using devices::sensor::ContactMode;
using devices::sensor::kContactModeCount;

// Configurations to be applied.
template <typename T>
ContactMode contact_mode_dirty = ContactMode::kCount;

constexpr const uint8_t* kTextFont = u8g2_font_7x13_ui;
constexpr uint16_t kTextGapX = 2;
constexpr uint16_t kTextGapY = (kEntryHeight - 8) / 2;

/// @name Configuration item text
/// @{
constexpr uint16_t kItemTextX = 30;
[[gnu::unused]] constexpr uint16_t kItemTextWidth = 7 * 12;

template <Item kItem>
void DrawItem(u8g2_t& gfx) noexcept {
  u8g2_SetFont(&gfx, kTextFont);
  constexpr uint16_t kX = kItemTextX + kTextGapX;
  constexpr uint16_t kY = kEntryY<kItem> + kEntryHeight - kTextGapY;
  switch (kItem) {
    case Item::kWaterSensor:
      u8g2_DrawStr(&gfx, kX, kY, "Water Sensor");
      break;
    case Item::kSmokeSensor:
      u8g2_DrawStr(&gfx, kX, kY, "Smoke Sensor");
  }
}
/// @}

/// @name Configuration value text
/// @{
constexpr uint16_t kConfigTextWidth = 7 * 17;
constexpr uint16_t kConfigTextX =
    (kScreenWidth - kConfigTextWidth) / 2 - kTextGapX;

template <Item kItem, typename T>
void DrawConfig(u8g2_t& gfx) noexcept {
  u8g2_SetFont(&gfx, kTextFont);
  constexpr uint16_t kX = kConfigTextX + kTextGapX;
  constexpr uint16_t kY = kEntryY<kItem> + kEntryHeight - kTextGapY;
  switch (contact_mode_dirty<T>) {
    using enum ContactMode;
    case kNo:
      u8g2_DrawStr(&gfx, kX, kY, "  Normally Open  ");
      break;
    case kNc:
      u8g2_DrawStr(&gfx, kX, kY, " Normally Closed ");
      break;
    case kDisabled:
      u8g2_DrawStr(&gfx, kX, kY, "    Disabled     ");
      break;
    case kCount:
      Error::Fatal();
  }
}
/// @}

void Setup() noexcept {
  contact_mode_dirty<devices::WaterSensor> = contact_mode<devices::WaterSensor>;
  contact_mode_dirty<devices::SmokeSensor> = contact_mode<devices::SmokeSensor>;
}

void DrawSettings(u8g2_t& gfx) noexcept {
  switch (PageOf(focus)) {
    using enum Page;
    case kSettings:
      DrawItem<Item::kWaterSensor>(gfx);
      DrawItem<Item::kSmokeSensor>(gfx);
      break;
    case kSettingsWaterSensorConfigure:
      DrawConfig<Item::kWaterSensor, devices::WaterSensor>(gfx);
      break;
    case kSettingsSmokeSensorConfigure:
      DrawConfig<Item::kSmokeSensor, devices::SmokeSensor>(gfx);
      break;
    case kMenu:
    case kTimer:
    case kRunningTimer:
    case kTimerMinuteAdjust:
    case kTimerSecondAdjust:
    case kInfo:
      break;
    case kCount:
      Error::Fatal();
  }
}

// Get the current pre-adjusted configuration.
template <typename T>
uint8_t GetDirty() noexcept {
  return static_cast<uint8_t>(contact_mode_dirty<T>);
}

// Pre-adjust the configuration.
template <typename T>
void SetDirty(uint8_t index) noexcept {
  contact_mode_dirty<T> = static_cast<ContactMode>(index);
}

// Commit the configuration.
template <typename T>
void ApplySettings() noexcept {
  contact_mode<T> = contact_mode_dirty<T>;
}

}  // namespace settings

etl::tuple<EncoderConfig, uint16_t> GetEncoderConfig() noexcept {
  using enum Page;
  using enum EncoderOverflowMethod;
  switch (PageOf(focus)) {
    case kMenu:
    case kTimer:
    case kRunningTimer:
    case kInfo:
    case kSettings:
      return {{FocusCountOf(PageOf(focus)), kWrap}, FocusIndexOf(focus)};
    case kTimerMinuteAdjust:
      return {{60, kWrap}, static_cast<uint16_t>(timer::timer.MinutesPart())};
    case kTimerSecondAdjust:
      return {{60, kWrap}, static_cast<uint16_t>(timer::timer.SecondsPart())};
    case kSettingsWaterSensorConfigure:
      return {{settings::kContactModeCount, kWrap},
              settings::GetDirty<devices::WaterSensor>()};
    case kSettingsSmokeSensorConfigure:
      return {{settings::kContactModeCount, kWrap},
              settings::GetDirty<devices::SmokeSensor>()};
    case kCount:
      Error::Fatal();
  }
  __builtin_unreachable();
}

constexpr auto kCursorPosition =
    [] {
      using enum Focus;
      etl::array<etl::array<uint8_t, 4>, kFocusCount> t;
      for (uint8_t i = 0; i < kFocusCount; ++i) {
        const auto f = static_cast<Focus>(i);
        auto& x = t[i][0];
        auto& y = t[i][1];
        auto& w = t[i][2];
        auto& h = t[i][3];
        switch (f) {
          case kTimerForward:
            x = menu::kForwardX;
            y = kEntryY<menu::MenuIndex::kTimer>;
            break;
          case kInfoForward:
            x = menu::kForwardX;
            y = kEntryY<menu::MenuIndex::kInfo>;
            break;
          case kSettingsForward:
            x = menu::kForwardX;
            y = kEntryY<menu::MenuIndex::kSettings>;
            break;
          case kTimerBack:
          case kRunningTimerBack:
          case kInfoBack:
          case kSettingsBack:
            x = menu::kMenuIconX;
            y = kEntryY<1>;
            break;
          case kTimerStart:
            x = timer::kStartX;
            y = timer::kControlsY;
            break;
          case kTimerReset:
            x = timer::kResetX;
            y = timer::kControlsY;
            break;
          case kTimerMinutes:
          case kTimerMinuteAdjust:
            x = timer::kMinutesTextX - timer::kCursorGapXY;
            y = timer::kTextY - timer::kCursorGapXY;
            break;
          case kTimerSeconds:
          case kTimerSecondAdjust:
            x = timer::kSecondsTextX - timer::kCursorGapXY;
            y = timer::kTextY - timer::kCursorGapXY;
            break;
          case kRunningTimerPause:
            x = timer::kPauseX;
            y = timer::kControlsY;
            break;
          case kSettingsWaterSensor:
            x = settings::kItemTextX;
            y = kEntryY<settings::Item::kWaterSensor>;
            break;
          case kSettingsSmokeSensor:
            x = settings::kItemTextX;
            y = kEntryY<settings::Item::kSmokeSensor>;
            break;
          case kSettingsWaterSensorConfigure:
            x = settings::kConfigTextX;
            y = kEntryY<settings::Item::kWaterSensor>;
            break;
          case kSettingsSmokeSensorConfigure:
            x = settings::kConfigTextX;
            y = kEntryY<settings::Item::kSmokeSensor>;
            break;
          case kCount:
            x = 0;
            y = 0;
        }
        switch (f) {
          case kTimerForward:
          case kInfoForward:
          case kSettingsForward:
          case kTimerBack:
          case kRunningTimerBack:
          case kInfoBack:
          case kSettingsBack:
          case kTimerStart:
          case kTimerReset:
          case kRunningTimerPause:
            w = kIconWidth;
            h = kIconWidth;
            break;
          case kTimerMinutes:
          case kTimerMinuteAdjust:
          case kTimerSeconds:
          case kTimerSecondAdjust:
            w = timer::kTextWidth + 2 * timer::kCursorGapXY;
            h = timer::kFontHeight + 2 * timer::kCursorGapXY;
            break;
          case kSettingsWaterSensor:
          case kSettingsSmokeSensor:
            w = settings::kItemTextWidth + 2 * settings::kTextGapX;
            h = kEntryHeight;
            break;
          case kSettingsWaterSensorConfigure:
          case kSettingsSmokeSensorConfigure:
            w = settings::kConfigTextWidth + 2 * settings::kTextGapX;
            h = kEntryHeight;
            break;
          case kCount:
            w = 0;
            h = 0;
            break;
        }
      }
      return t;
    }  // namespace
();

namespace cursor {

constexpr auto kNowFn = HAL_GetTick;
using TickType = etl::decay_t<decltype(kNowFn())>;
constexpr TickType kAnimationDuration = 500;

constinit etl::array<Smooth<kNowFn, kAnimationDuration>, 4> cursor;

void RedirectCursor() noexcept {
  for (size_t i = 0; i < 4; ++i) {
    cursor[i].SetTarget(kCursorPosition[static_cast<uint8_t>(focus)][i]);
  }
}

void Poll() noexcept {
  for (size_t i = 0; i < 4; ++i) cursor[i].Poll();
}

void DrawCursor(u8g2_t& gfx) noexcept {
  u8g2_DrawFrame(&gfx, cursor[0].Value(), cursor[1].Value(), cursor[2].Value(),
                 cursor[3].Value());
}

}  // namespace cursor

namespace screensaver {

// Inactivity before the display turns off, in milliseconds.
constexpr uint32_t kTimeoutMs = 30'000;
TimeoutChecker<HAL_GetTick, kTimeoutMs> timeout;

void Wake() noexcept {
  timeout.Reset();
  Ssd1306::SetPowerSave(false);
}

void Poll() noexcept {
  // Wake the screen if any sensor is NG, or if the timer has expired and melody
  // is playing.
  if (devices::sensor::Read<devices::WaterSensor>() ==
          devices::sensor::Status::kNg ||
      devices::sensor::Read<devices::SmokeSensor>() ==
          devices::sensor::Status::kNg ||
      devices::buzzer::IsPlayingMusic()) {
    Wake();
  }

  // Turn off the screen when inactivity timeout expires.
  if (timeout.IsTimedOut()) Ssd1306::SetPowerSave(true);
}

}  // namespace screensaver

/// @brief Handles focus refresh; may be triggered by internal events.
void OnFocusChanged() noexcept {
  etl::apply(devices::Encoder::SetConfig, GetEncoderConfig());
  cursor::RedirectCursor();
}

/// @brief Handles user interaction via key or encoder; external events only.
void OnInteraction() noexcept {
  devices::buzzer::StopMusicPlayer();
  devices::alarm::DismissAlarm();
  screensaver::Wake();
}

void TimerExpireCb() noexcept {
  if (timer::timer.Running()) Error::Fatal();

  focus = Focus::kTimerStart;
  OnFocusChanged();

  devices::buzzer::StartMusicPlayer();
}

}  // namespace

void Setup() noexcept {
  settings::Setup();
  OnInteraction();
  OnFocusChanged();
}

void Poll() noexcept {
  cursor::Poll();
  timer::timer.Poll();
  screensaver::Poll();
}

void DrawUi(u8g2_t& gfx) noexcept {
  menu::DrawMenu(gfx);
  timer::DrawTimer(gfx);
  info::DrawInfo(gfx);
  settings::DrawSettings(gfx);
  cursor::DrawCursor(gfx);
}

void OnKey1Changed() noexcept {
  if (devices::Key1::Read() == true) return;
  // Key pressed
  OnInteraction();
}

void OnKey2Changed() noexcept {
  if (devices::Key2::Read() == true) return;
  // Key pressed
  OnInteraction();

  using enum Focus;
  switch (focus) {
    case kTimerForward:
      focus = timer::timer.Running() ? kRunningTimerBack : kTimerBack;
      break;
    case kTimerBack:
      focus = kTimerForward;
      break;
    case kTimerStart:
      // Do not start the timer when the set time is 0.
      if (timer::timer.Seconds() == 0) break;
      // Start countdown from the set time.
      timer::timer.Start();
      focus = kRunningTimerPause;
      break;
    case kTimerReset:
      timer::timer.Reset();
      break;
    case kTimerMinutes:
      focus = kTimerMinuteAdjust;
      break;
    case kTimerMinuteAdjust:
      focus = kTimerMinutes;
      break;
    case kTimerSeconds:
      focus = kTimerSecondAdjust;
      break;
    case kTimerSecondAdjust:
      focus = kTimerSeconds;
      break;
    case kRunningTimerBack:
      focus = kTimerForward;
      break;
    case kRunningTimerPause:
      timer::timer.Stop();
      focus = kTimerStart;
      break;
    case kInfoForward:
      focus = kInfoBack;
      break;
    case kInfoBack:
      focus = kInfoForward;
      break;
    case kSettingsForward:
      focus = kSettingsBack;
      break;
    case kSettingsBack:
      focus = kSettingsForward;
      break;
    case kSettingsWaterSensor:
      focus = kSettingsWaterSensorConfigure;
      break;
    case kSettingsWaterSensorConfigure:
      settings::ApplySettings<devices::WaterSensor>();
      focus = kSettingsWaterSensor;
      break;
    case kSettingsSmokeSensor:
      focus = kSettingsSmokeSensorConfigure;
      break;
    case kSettingsSmokeSensorConfigure:
      settings::ApplySettings<devices::SmokeSensor>();
      focus = kSettingsSmokeSensor;
      break;
    case kCount:
      Error::Fatal();
  }

  OnFocusChanged();
}

void OnEncoderChanged() noexcept {
  OnInteraction();
  using enum Page;
  switch (PageOf(focus)) {
    case kMenu:
    case kTimer:
    case kRunningTimer:
    case kInfo:
    case kSettings:
      focus = FocusesOf(PageOf(focus))[devices::Encoder::GetPosition()];
      OnFocusChanged();
      break;
    case kTimerMinuteAdjust:
      timer::timer.SetMinutesPart(devices::Encoder::GetPosition());
      break;
    case kTimerSecondAdjust:
      timer::timer.SetSecondsPart(devices::Encoder::GetPosition());
      break;
    case kSettingsWaterSensorConfigure:
      settings::SetDirty<devices::WaterSensor>(devices::Encoder::GetPosition());
      break;
    case kSettingsSmokeSensorConfigure:
      settings::SetDirty<devices::SmokeSensor>(devices::Encoder::GetPosition());
      break;
    case kCount:
      Error::Fatal();
  }
}

}  // namespace app::ui

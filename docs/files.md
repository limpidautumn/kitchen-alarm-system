# Contents

This index lists only hand-written source materials: 42 files, 3,591 lines, and 109,565 bytes in total. They are divided into five categories: C++ source files, C++ header files, midi2hpp tool source, driver patches, and icons.

## C++ Source Files (4 files, 1,237 lines, 33,144 B)

- [Core/Src/main.cpp](../Core/Src/main.cpp): application entry point; handles initialization and main loop orchestration.
- [Core/Src/ui.cpp](../Core/Src/ui.cpp): menus, timer, sensor info page, settings, focus cursor, and screensaver logic.
- [Core/Src/devices.cpp](../Core/Src/devices.cpp): device initialization and polling, button and encoder callbacks, sensor alarms, buzzer preemption layer, and music playback.
- [Core/Src/i2c1.cpp](../Core/Src/i2c1.cpp): binds the I2C1 bus to the SSD1306 task and forwards HAL I2C completion/error callbacks.

## C++ Header Files (22 files, 1,846 lines, 57,930 B)

### Devices & music

- [Core/Inc/devices.hpp](../Core/Inc/devices.hpp): device aliases (sensors, buttons, encoder, indicator LED, alarm output) and sensor/alarm interfaces.
- [Core/Inc/input.hpp](../Core/Inc/input.hpp): debounced digital input and incremental encoder input.
- [Core/Inc/output.hpp](../Core/Inc/output.hpp): standard push-pull output and weak push-pull output implemented with internal pull-up/pull-down resistors.
- [Core/Inc/music_player.hpp](../Core/Inc/music_player.hpp): melody player, pitch-to-PWM-period conversion, start/stop, and pause.
- [Core/Inc/pwm.hpp](../Core/Inc/pwm.hpp): single-channel PWM wrapper (start, stop, apply ARR/CCR).
- [Core/Inc/pwm_config_calc.hpp](../Core/Inc/pwm_config_calc.hpp): compile-time ARR/CCR calculation utilities.
- [Core/Inc/tim_channel.hpp](../Core/Inc/tim_channel.hpp): timer channel enum.
- [Core/Inc/time_base.hpp](../Core/Inc/time_base.hpp): TIM16 free-running 16-bit microsecond time base.
- [Core/Inc/timeout_checker.hpp](../Core/Inc/timeout_checker.hpp): generic timeout check logic.
- [Core/Inc/serial_tick.hpp](../Core/Inc/serial_tick.hpp): wrap-safe arithmetic for unsigned counters.
- [Core/Inc/smooth.hpp](../Core/Inc/smooth.hpp): exponential smoothing animation.
- [Core/Inc/pending.hpp](../Core/Inc/pending.hpp): fixed-capacity delayed callback queue (unused in this project).

### UI

- [Core/Inc/ui.hpp](../Core/Inc/ui.hpp): UI initialization, polling, drawing, and button/encoder event entry points.
- [Core/Inc/xbm.hpp](../Core/Inc/xbm.hpp): XBM icon wrapper.
- [Core/Inc/font.hpp](../Core/Inc/font.hpp): u8g2_font_7x13_ui font array wrapper.

### Display & I2C

- [Core/Inc/i2c1.hpp](../Core/Inc/i2c1.hpp): I2C1 bus type alias and object declaration.
- [Core/Inc/i2c_bus.hpp](../Core/Inc/i2c_bus.hpp): I2C DMA task scheduling, timeouts, bus recovery, and callbacks.
- [Core/Inc/ssd1306.hpp](../Core/Inc/ssd1306.hpp): SSD1306/SSD1315 128×64 OLED asynchronous driver.

### Board & app init

- [Core/Inc/main.hpp](../Core/Inc/main.hpp): C interface declarations for AppSetup / AppLoop.
- [Core/Inc/error.hpp](../Core/Inc/error.hpp): ETL error callback and fatal error path.
- [Core/Inc/iwdg.hpp](../Core/Inc/iwdg.hpp): independent watchdog configuration and periodic refresh.
- [Core/Inc/interrupt_guard.hpp](../Core/Inc/interrupt_guard.hpp): interrupt guard that saves/restores PRIMASK.

## midi2hpp Tool Source (1 file, 287 lines, 9,354 B)

- [tools/midi2hpp/midi2hpp.py](../tools/midi2hpp/midi2hpp.py): converts a single-piano-track MIDI file to a C++17 note table; generates a unique class name, include guard, and SHA-1 suffix, and checks for tick type overflow.

## Driver Patches (2 files, 143 lines, 5,604 B)

- [cmake/patches/stm32f0xx_hal_i2c.patch](../cmake/patches/stm32f0xx_hal_i2c.patch): adds a 255-byte guard to HAL I2C DMA transfers and disconnects unused interrupt/listen/sequential-transfer state machines.
- [cmake/patches/stm32f0xx_hal_tim.patch](../cmake/patches/stm32f0xx_hal_tim.patch): restricts the channel state in HAL TIM initialization to channel 1, allowing LTO to strip unused channels.

## Icon Files (13 files, 78 lines, 3,533 B)

All are XBM source files for the `UI` module, 6 lines each:

- [Core/Bitmap/icon_back.xbm](../Core/Bitmap/icon_back.xbm): Back.
- [Core/Bitmap/icon_disabled.xbm](../Core/Bitmap/icon_disabled.xbm): Disabled/Off.
- [Core/Bitmap/icon_forward.xbm](../Core/Bitmap/icon_forward.xbm): Forward.
- [Core/Bitmap/icon_info.xbm](../Core/Bitmap/icon_info.xbm): Information.
- [Core/Bitmap/icon_pause.xbm](../Core/Bitmap/icon_pause.xbm): Pause.
- [Core/Bitmap/icon_reset.xbm](../Core/Bitmap/icon_reset.xbm): Reset.
- [Core/Bitmap/icon_settings.xbm](../Core/Bitmap/icon_settings.xbm): Settings.
- [Core/Bitmap/icon_smoke_ng.xbm](../Core/Bitmap/icon_smoke_ng.xbm): Smoke abnormal.
- [Core/Bitmap/icon_smoke_ok.xbm](../Core/Bitmap/icon_smoke_ok.xbm): Smoke normal.
- [Core/Bitmap/icon_start.xbm](../Core/Bitmap/icon_start.xbm): Start.
- [Core/Bitmap/icon_timer.xbm](../Core/Bitmap/icon_timer.xbm): Timer.
- [Core/Bitmap/icon_water_ng.xbm](../Core/Bitmap/icon_water_ng.xbm): Water leak abnormal.
- [Core/Bitmap/icon_water_ok.xbm](../Core/Bitmap/icon_water_ok.xbm): Water leak normal.

## Module Summary

| Module | Files | Lines | Bytes | Byte share |
| :--- | ---: | ---: | ---: | ---: |
| Devices & music | 13 | 1,260 | 39,120 | 35.70% |
| UI | 17 | 1,190 | 34,289 | 31.30% |
| Display & I2C | 4 | 571 | 18,797 | 17.16% |
| Tools | 1 | 287 | 9,354 | 8.54% |
| Driver patches | 2 | 143 | 5,604 | 5.11% |
| Board & app init | 5 | 140 | 2,401 | 2.19% |
| **Total** | **42** | **3,591** | **109,565** | **100.00%** |

## Not Included

- Root [CMakeLists.txt](../CMakeLists.txt): 187 lines / 4,762 B.
- Generated MIDI header files:
  - [Core/Music/midi_true_9503f03f.hpp](../Core/Music/midi_true_9503f03f.hpp): 79 lines / 3,856 B.
  - [Core/Music/midi_up_the_hill_dc97affa.hpp](../Core/Music/midi_up_the_hill_dc97affa.hpp): 537 lines / 8,511 B.
- Font file [Core/Font/u8g2_font_7x13_ui.c](../Core/Font/u8g2_font_7x13_ui.c): 20 lines / 1,309 B.
- All Markdown documentation and assets.
- STM32CubeMX configuration and auto-generated C source and header files.
- STM32 HAL/LL drivers and CMSIS.
- Build/IDE configuration.
- Hardware design files.

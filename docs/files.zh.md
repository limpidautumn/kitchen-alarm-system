# 内容目录

本目录只列入手写源码材料，共 42 个文件、3,591 行、109,565 字节。按类型分为 C++ 源文件、C++ 头文件、midi2hpp 工具源码、驱动补丁和图标五类。

## C++ 源文件（4 个文件，1,237 行，33,144 B）

- [Core/Src/main.cpp](../Core/Src/main.cpp)：应用入口，负责初始化和主循环编排。
- [Core/Src/ui.cpp](../Core/Src/ui.cpp)：菜单、计时器、传感器信息页、设置、焦点光标和屏幕保护逻辑。
- [Core/Src/devices.cpp](../Core/Src/devices.cpp)：设备初始化与轮询、按键和编码器回调、传感器报警、蜂鸣器抢占中间层及音乐播放。
- [Core/Src/i2c1.cpp](../Core/Src/i2c1.cpp)：绑定 I2C1 总线与 SSD1306 任务，转发 HAL I2C 完成/错误回调。

## C++ 头文件（22 个文件，1,846 行，57,930 B）

### Devices & music

- [Core/Inc/devices.hpp](../Core/Inc/devices.hpp)：设备别名 (传感器、按键、编码器、指示灯、报警输出) 及传感器/报警接口。
- [Core/Inc/input.hpp](../Core/Inc/input.hpp)：去抖数字输入和增量编码器输入。
- [Core/Inc/output.hpp](../Core/Inc/output.hpp)：普通推挽输出和利用内部上下拉实现的弱推挽输出。
- [Core/Inc/music_player.hpp](../Core/Inc/music_player.hpp)：旋律播放器、音高到 PWM 周期换算、启停与暂停。
- [Core/Inc/pwm.hpp](../Core/Inc/pwm.hpp)：单通道 PWM 封装 (启动、停止、应用 ARR/CCR)。
- [Core/Inc/pwm_config_calc.hpp](../Core/Inc/pwm_config_calc.hpp)：编译期 ARR/CCR 计算工具。
- [Core/Inc/tim_channel.hpp](../Core/Inc/tim_channel.hpp)：定时器通道枚举。
- [Core/Inc/time_base.hpp](../Core/Inc/time_base.hpp)：TIM16 自由运行 16 位微秒时基。
- [Core/Inc/timeout_checker.hpp](../Core/Inc/timeout_checker.hpp)：通用的超时判断逻辑。
- [Core/Inc/serial_tick.hpp](../Core/Inc/serial_tick.hpp)：无符号计数器回绕安全算术。
- [Core/Inc/smooth.hpp](../Core/Inc/smooth.hpp)：指数平滑动画。
- [Core/Inc/pending.hpp](../Core/Inc/pending.hpp)：定容延时回调队列 (项目未使用)。

### UI

- [Core/Inc/ui.hpp](../Core/Inc/ui.hpp)：UI 初始化、轮询、绘制及按键/编码器事件入口。
- [Core/Inc/xbm.hpp](../Core/Inc/xbm.hpp)：XBM 图标包装。
- [Core/Inc/font.hpp](../Core/Inc/font.hpp)：u8g2_font_7x13_ui 字体数组包装。

### Display & I2C

- [Core/Inc/i2c1.hpp](../Core/Inc/i2c1.hpp)：I2C1 总线类型别名与对象声明。
- [Core/Inc/i2c_bus.hpp](../Core/Inc/i2c_bus.hpp)：I2C DMA 任务调度、超时、总线恢复与回调。
- [Core/Inc/ssd1306.hpp](../Core/Inc/ssd1306.hpp)：SSD1306/SSD1315 128×64 OLED 异步驱动。

### Board & app init

- [Core/Inc/main.hpp](../Core/Inc/main.hpp)：AppSetup / AppLoop 的 C 接口声明。
- [Core/Inc/error.hpp](../Core/Inc/error.hpp)：ETL 错误回调与致命错误路径。
- [Core/Inc/iwdg.hpp](../Core/Inc/iwdg.hpp)：独立看门狗配置与周期刷新。
- [Core/Inc/interrupt_guard.hpp](../Core/Inc/interrupt_guard.hpp)：保存/恢复 PRIMASK 的中断保护守卫。

## midi2hpp 工具源码（1 个文件，287 行，9,354 B）

- [tools/midi2hpp/midi2hpp.py](../tools/midi2hpp/midi2hpp.py)：单钢琴轨 MIDI 转 C++17 音符表；生成独立类名、include guard 和 SHA-1 后缀，并检查 tick 类型溢出。

## 驱动补丁（2 个文件，143 行，5,604 B）

- [cmake/patches/stm32f0xx_hal_i2c.patch](../cmake/patches/stm32f0xx_hal_i2c.patch)：为 HAL I2C DMA 传输增加 255 字节守卫，并断开未使用的 中断/监听/续传状态机。
- [cmake/patches/stm32f0xx_hal_tim.patch](../cmake/patches/stm32f0xx_hal_tim.patch)：将 HAL TIM 初始化的通道状态收敛到通道 1，配合 LTO 裁剪未用通道。

## 图标文件（13 个文件，78 行，3,533 B）

均为 `UI` 模块的 XBM 源文件，每个 6 行：

- [Core/Bitmap/icon_back.xbm](../Core/Bitmap/icon_back.xbm)：返回。
- [Core/Bitmap/icon_disabled.xbm](../Core/Bitmap/icon_disabled.xbm)：禁用/关闭。
- [Core/Bitmap/icon_forward.xbm](../Core/Bitmap/icon_forward.xbm)：前进。
- [Core/Bitmap/icon_info.xbm](../Core/Bitmap/icon_info.xbm)：信息。
- [Core/Bitmap/icon_pause.xbm](../Core/Bitmap/icon_pause.xbm)：暂停。
- [Core/Bitmap/icon_reset.xbm](../Core/Bitmap/icon_reset.xbm)：重置。
- [Core/Bitmap/icon_settings.xbm](../Core/Bitmap/icon_settings.xbm)：设置。
- [Core/Bitmap/icon_smoke_ng.xbm](../Core/Bitmap/icon_smoke_ng.xbm)：烟雾异常。
- [Core/Bitmap/icon_smoke_ok.xbm](../Core/Bitmap/icon_smoke_ok.xbm)：烟雾正常。
- [Core/Bitmap/icon_start.xbm](../Core/Bitmap/icon_start.xbm)：启动。
- [Core/Bitmap/icon_timer.xbm](../Core/Bitmap/icon_timer.xbm)：计时器。
- [Core/Bitmap/icon_water_ng.xbm](../Core/Bitmap/icon_water_ng.xbm)：漏水异常。
- [Core/Bitmap/icon_water_ok.xbm](../Core/Bitmap/icon_water_ok.xbm)：漏水正常。

## 模块汇总

| 模块 | 文件数 | 行数 | 字节数 | 字节占比 |
| :--- | ---: | ---: | ---: | ---: |
| Devices & music | 13 | 1,260 | 39,120 | 35.70% |
| UI | 17 | 1,190 | 34,289 | 31.30% |
| Display & I2C | 4 | 571 | 18,797 | 17.16% |
| Tools | 1 | 287 | 9,354 | 8.54% |
| Driver patches | 2 | 143 | 5,604 | 5.11% |
| Board & app init | 5 | 140 | 2,401 | 2.19% |
| **合计** | **42** | **3,591** | **109,565** | **100.00%** |

## 未计入的内容

- 主目录 [CMakeLists.txt](../CMakeLists.txt)：187 行 / 4,762 B。
- 生成的 MIDI 头文件：
  - [Core/Music/midi_true_9503f03f.hpp](../Core/Music/midi_true_9503f03f.hpp)：79 行 / 3,856 B。
  - [Core/Music/midi_up_the_hill_dc97affa.hpp](../Core/Music/midi_up_the_hill_dc97affa.hpp)：537 行 / 8,511 B。
- 字体文件 [Core/Font/u8g2_font_7x13_ui.c](../Core/Font/u8g2_font_7x13_ui.c)：20 行 / 1,309 B。
- 所有 Markdown 文档及资源。
- STM32CubeMX 配置、自动生成的 C 源文件和头文件。
- STM32 HAL/LL 驱动和 CMSIS。
- 构建/IDE 配置。
- 硬件设计文件。

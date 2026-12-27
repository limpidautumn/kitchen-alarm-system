# Kitchen Alarm System

STM32 practice project: a kitchen alarm system. It normally serves as a timer and triggers an alarm when there is a water leak or a pot burns.

[English](README.md) | [中文](README.zh.md)

<p align="center">
  <img src="docs/assets/b452957d.jpg" width="32%" />
  <img src="docs/assets/472292ad.jpg" width="32%" />
  <img src="docs/assets/2a402161.jpg" width="32%" />
</p>

## Introduction

The control board carries an MCU, one OLED screen, and one buzzer, and connects to an external water leak sensor, smoke detector, and sound-and-light alarm. In addition, the device has an illuminated button for indicating and clearing alarms, and a pressable rotary encoder for UI navigation.

When the water leak sensor or smoke detector is triggered, an internal relay closes or opens. The MCU detects the loop state change and enables the external sound-and-light alarm and the internal buzzer; it then blinks the button LED and displays the abnormal state on the screen. When the sensor recovers, the abnormal state is cleared and the alarm stops. When the user manually clears the alarm, the sound-and-light alarm and buzzer stop, while the abnormal state continues to be displayed until the sensor recovers; the alarm will not be triggered during this period. The alarm can be cleared by pressing the illuminated button or by pressing or rotating the encoder.

The control board also has a timer function; the user can set a countdown. When the countdown ends, the buzzer starts playing a musical melody. The music can be cleared in the same way as the alarm.

The display UI has 3 pages: timer control, sensor status display, and sensor configuration. Rotate the encoder to switch focus or adjust configuration; press it to trigger controls or apply configuration.

## Notes

1. Statistics and visualizations are based on the code at [commit 6b9888c](https://github.com/limpidautumn/kitchen-alarm-system/commit/6b9888c13ed71151a1449eeb5504f23a3ff472f0). The statistics were collected by an AI Agent and are for reference only.
2. This project is licensed under the MIT License. This license applies only to code originally written by the project authors and does not apply to the note tables in `Core/Music/` derived from the original songs.

## Hardware Design

### Circuit

The MCU is an **STM32F030F4P6** (ARM Cortex-M0, 48 MHz, 16 KB Flash, 4 KB SRAM), and all 20 of its pins are used.

PCB has two layers and the utilization rate is low. [EasyEDA project file](hardware/pcb/ProPrj_2609_kitchen-alarm-system_v1.2.epro2)

<p align="center">
  <img src="docs/assets/820f4468.svg" width="32%" />
  <img src="docs/assets/0b120158.svg" width="32%" />
  <img src="docs/assets/b0540d1d.png" width="32%" />
</p>

DC 12V input, isolated step-down to 5V/3.3V. Sensor inputs and alarm outputs are isolated with optocouplers. Except for the OLED screen, reset button, and SWD debug interface, all external interfaces and user interaction components have ESD protection.

### Enclosure

Assembled with four M3x28 screws and four M3 fasteners.

[Model file](hardware/mechanical/shell.3mf) | [FreeCAD project file](hardware/mechanical/shell.FCStd.xz)

### Accessories

12V sound-and-light alarm ×1, 12V water leak sensor ×1, 12V four-wire smoke detector ×1.  
R16-503 4-pin momentary illuminated switch ×1, 0.96-inch 128x64 SSD1315 OLED screen ×1, EC11 encoder knob cap ×1.

## Software Design

### Outputs

An alarm starts when either sensor is triggered. While the alarm is not cleared, the MCU turns on the sound-and-light alarm and drives the buzzer at maximum volume (as a backup alarm). While a sensor is triggered, the indicator LED blinks, and the corresponding icon on the screen blinks in sync.

When the timer reaches the set time, the buzzer plays a musical melody. A sensor-triggered alarm interrupts this melody.

The alarm can be cleared by pressing the button on the left or by rotating or pressing the encoder on the right, but the status indication is not cleared. The alarm and its cleared state are reset when the sensors reset. Therefore, resetting one sensor does not necessarily end the alarm, and triggering one sensor does not necessarily re-enable the alarm.

### Inputs

Rotate the encoder to switch focus; press it to activate.

There are three pages:
- Timer: set, view, start, stop, and reset the countdown timer.
- Info: display sensor status.
- Settings: configure sensor enabled state and relay contacts.

Interactive screen controls include:
- Page navigation, including “Forward/Enter” and “Back/Return”.
- State changes, such as “Timer Start/Resume”, “Timer Pause”, and “Timer Reset”.
- Configuration adjustments, such as “Timer Time” and “Sensor Contact State”.

Renders:

<table>
  <tr>
    <td><img src="docs/assets/3d63c836.png"/></td>
    <td><img src="docs/assets/a71e340f.png"/></td>
    <td><img src="docs/assets/2dbc280c.png"/></td>
  </tr>
  <tr>
    <td><img src="docs/assets/0a6eff9e.png"/></td>
    <td><img src="docs/assets/90596b86.png"/></td>
    <td><img src="docs/assets/e2f220ec.png"/></td>
  </tr>
</table>

On the Timer page, move focus to “Minutes”/“Seconds” and activate it to enter the time adjustment screen: rotate the encoder to increase or decrease the value, and press the encoder to apply the change. On the Settings page, the sensor relay contact state can be adjusted in a similar way.

Controls demo:

<p align="center">
  <img src="docs/assets/b1675ea7.gif" width="50%" />
</p>

Limitation: configuration is not written to Flash and is lost on power-off.

### Design Details

**1. Approach**

Bare-metal C++ on an STM32 microcontroller. The design has many, many small clever ideas, but I cannot recall them at the moment.

- Cooperative superloop: fully non-blocking, making full use of CPU resources.
- Concurrency safety: all resources have strict timing/context control.
- Modular design: modules encapsulate their implementation and expose interfaces (polling, state updates, callbacks), achieving high cohesion and low coupling.
- Screen rendering and display: paged drawing with asynchronous I2C transmission. The driver coordinates and schedules all communication.
- Static resource allocation. Page and focus tables, cursor position tables, and PWM ARR lookup tables are determined at compile time.

Unfortunately, no one will read the code carefully. [Contents](docs/files.md)

**2. Third-Party Dependencies**

- [STM32Cube](https://github.com/STMicroelectronics/STM32CubeF0)
- [ETLCPP/etl](https://github.com/ETLCPP/etl) (20.49.0)
- [olikraus/u8g2](https://github.com/olikraus/u8g2) (2.37.1)

**3. RAM/Flash Usage**

Manually pruned the HAL drivers (see [patches](docs/patches.md)) and optimized the build to squeeze in all features.

Total usage:

<p align="center">

| Region | Used | Total | %age Used |
| :--: | ---: | ---: | ---: |
| FLASH | 15988 B | 16 KB | 97.58% |
| RAM | 2896 B | 4 KB | 70.70% |

</p>

Usage analysis by module: charts and [data table](docs/assets/e5291167.csv)

<p align="center">
  <img src="docs/assets/4acaacdb.svg" width=49%>
  <img src="docs/assets/48ece97e.svg" width=49%>
</p>

**4. Source Code Statistics and Module Map**

Hand-written source code size: 42 files, 3,591 lines, 109,565 B. [Data table](docs/assets/dc06ce40.csv)

<p align="center">
  <img src="docs/assets/79b09524.svg" width=49%>
  <img src="docs/assets/1e0a1987.svg" width=49%>
</p>

## Music and Copyright

The device plays a melody when the countdown ends. I adapted and produced two melodies:

| File | Original song | Original copyright holder |
| :--: | :--: | :--: |
| [midi_true_9503f03f.hpp](Core/Music/midi_true_9503f03f.hpp) | TruE | miHoYo / HOYO-MiX |
| [midi_up_the_hill_dc97affa.hpp](Core/Music/midi_up_the_hill_dc97affa.hpp) | 上山岗 (Up the Hill) | ilem |

Scope: reuse the original melodies, with extensive truncation and time quantization, to generate note tables for buzzer playback. The original lyrics, harmony, original recordings, etc. are not included.

Use of the original melodies in this project is limited to personal, non-commercial purposes. Obtain permission from the original rights holder before using them beyond that scope. See [COPYRIGHT_TruE](Core/Music/COPYRIGHT_TruE.md) and [COPYRIGHT_Up_the_Hill](Core/Music/COPYRIGHT_Up_the_Hill.md) for details.

## File Directory

- [cmake/patches/](cmake/patches/): STM32 driver patches
- [Core/](Core/): Source code
- [docs/](docs/): Documentation
- [docs/assets/](docs/assets/): Documentation assets
- [docs/assets/analysis/](docs/assets/analysis/): Python programs made by an AI Agent for source analysis and chart rendering
- [Drivers/](Drivers/): STM32 drivers
- [hardware/](hardware/): Hardware design (PCB and enclosure)
- [tools/midi2hpp/](tools/midi2hpp/): Tool for converting MIDI files into buzzer timing tables

## Human Work, Third-Party Code, and AI Agent Work

LLM / AI Agent:

- Designed the software modules
- Implemented [tools/midi2hpp/midi2hpp.py](tools/midi2hpp/midi2hpp.py)
- Collected statistics and drew charts
- Drafted the Chinese documentation and translated it into English
- Wrote the four copyright notices under [Core/Music/](Core/Music/)

Third-party code: STM32CubeMX/CubeIDE project framework, STM32 drivers

Human:

- Hardware design: component selection, PCB layout, enclosure modeling
- Designed the software system architecture
- Audited, deeply optimized, and implemented the software modules
- Trimmed the STM32 drivers
- Designed and drew the UI icons
- Wrote the Chinese documentation and reviewed the English documentation
- Reviewed all AI work
- All other work not mentioned above

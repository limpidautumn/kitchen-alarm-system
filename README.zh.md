# 厨房报警系统

STM32 练习项目：厨房报警系统。平时作为定时器使用，漏水以及锅烧糊时会触发报警。

[English](README.md) | [中文](README.zh.md)

<p align="center">
  <img src="docs/assets/b452957d.jpg" width="32%" />
  <img src="docs/assets/472292ad.jpg" width="32%" />
  <img src="docs/assets/2a402161.jpg" width="32%" />
</p>

## 简介

控制板搭载 MCU、一张 OLED 屏幕以及一颗蜂鸣器；控制板连接外部漏水传感器、烟雾探测器和声光报警器。此外，设备搭载了一个带灯按钮用于指示和消除警报，还有一个可按下的旋转编码器用于 UI 界面导航。

漏水传感器或烟雾探测器被触发时，内部继电器吸合或断开。MCU 感应回路状态变化，使能外部声光报警器以及内部蜂鸣器进行报警；随后 MCU 控制按键灯闪烁，并在屏幕上展示异常状态。传感器恢复时，消除异常状态并停止报警。用户手动消除警报时，停止声光报警器与蜂鸣器，继续展示异常状态直至传感器恢复；在此期间，警报不会被触发。警报可通过按下带灯按钮、按下或转动编码器消除。

此外，控制板集成了定时器功能，用户可设定倒计时。到时间后，蜂鸣器开始播放音乐旋律。该音乐的消除方式与警报相同。

显示屏 UI 界面共 3 页，分别对应定时器操控、传感器状态展示和传感器配置。转动编码器以切换焦点或调整配置，按下以触发控件或应用配置。

## 说明

1. 统计信息与效果展示来自 [commit 6b9888c](https://github.com/limpidautumn/kitchen-alarm-system/commit/6b9888c13ed71151a1449eeb5504f23a3ff472f0) 的代码。统计数据由 AI Agent 收集，仅供参考。
2. 本项目采用 MIT 许可证。该许可证仅适用于本项目作者原创的代码，不适用于 `Core/Music/` 中源自原曲的音符表。

## 硬件设计

### 电路

使用 **STM32F030F4P6** (ARM Cortex-M0, 48 MHz, 16 KB Flash, 4 KB SRAM) 作为 MCU，利用其全部 20 根引脚。

两层 PCB，利用率并不高。[立创 EDA 工程文件](hardware/pcb/ProPrj_2609_kitchen-alarm-system_v1.2.epro2) <!-- Agent: 翻译时使用 EasyEDA -->

<p align="center">
  <img src="docs/assets/820f4468.svg" width="32%" />
  <img src="docs/assets/0b120158.svg" width="32%" />
  <img src="docs/assets/b0540d1d.png" width="32%" />
</p>

DC 12V 输入，隔离降压至 5V/3.3V。传感器输入及报警器输出均使用光耦进行隔离。除 OLED 屏幕、复位按键与 SWD 调试接口，所有外部接口和人体交互元件都进行了 ESD 防护。

### 外壳

四颗 M3x28 螺丝 + 四颗 M3 紧固件装配。

[模型文件](hardware/mechanical/shell.3mf) | [FreeCAD 工程文件](hardware/mechanical/shell.FCStd.xz)

### 配件

12V 声光报警器×1, 12V 水浸传感器×1, 12V 四线制烟雾探测器×1.  
R16-503 4 脚无锁带灯开关×1, 0.96 寸 128x64 SSD1315 OLED 屏×1, EC11 编码器旋帽×1.

## 软件设计

### 输出

任一传感器处于触发状态时，开始报警。警报未被消除时，主控接通声光报警器，同时控制蜂鸣器以最大音量振动 (作为备用警报方式)。传感器处于触发状态时，指示灯闪烁，屏幕上的对应图标会同步闪烁。

定时器到达设定时间，蜂鸣器会播放音乐旋律。此旋律会被传感器触发时的报警打断。

按下左侧按钮、转动或按下右侧编码器均可消除警报，但用于状态指示的信息不会消除。警报及其消除会在传感器复位时重置。因此，某一个传感器的复位不一定使警报结束，某一个传感器的触发不一定重新使能报警器。

### 输入

转动编码器以切换焦点，按下以激活。

共三个页面：
- 定时器 / Timer：用于设定、查看、启动、停止和复位倒计时器。
- 信息 / Info：用于展示传感器状态。
- 设置 / Settings：用于对传感器的启用状态及继电器触点进行配置。

可交互的屏幕控件有：
- 用于页面导航的，包括“前进/进入”、“后退/返回”。
- 用于变更状态的，例如“定时器开始/继续”、“定时器暂停”、“定时器复位”。
- 用于调整配置的，例如“定时器时间”、“传感器触点状态”。

渲染图：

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

定时器界面中，焦点调整至“分钟”/“秒”并激活，可进入时间调整界面：转动编码器以增加/减少数值，按下编码器以应用更改。设置界面可以调整传感器继电器触点状态，方法类似。

操控演示：

<p align="center">
  <img src="docs/assets/b1675ea7.gif" width="50%" />
</p>

局限性：配置不写入 Flash，断电后丢失。

### 设计细节

**1. 思路**

STM32 单片机裸机 C++。设计上有很多、很多小巧思，但一时间竟想不起来。

- 协作式超级主循环：全非阻塞，完整利用 CPU 资源。
- 并发安全：所有资源均有严格时序/上下文控制。
- 模块化设计：模块封装实现，对外提供接口 (轮询、状态更新、回调)，实现了高内聚、低耦合。
- 屏幕渲染与显示：分页绘制，I2C 异步发送。通信由驱动统一编排调度。
- 资源静态分配。编译期确定页与焦点表、光标位置表、PWM ARR 对照表。

可惜没有人会细读代码。[内容目录](docs/files.zh.md)

**2. 第三方依赖**

- [STM32Cube](https://github.com/STMicroelectronics/STM32CubeF0)
- [ETLCPP/etl](https://github.com/ETLCPP/etl) (20.49.0)
- [olikraus/u8g2](https://github.com/olikraus/u8g2) (2.37.1)

**3. RAM/Flash 占用**

手动裁剪 HAL 驱动 (见 [补丁](docs/patches.zh.md))、做构建优化，极限塞下所有功能。

总占用：

<p align="center">

| Region | Used | Total | %age Used |
| :--: | ---: | ---: | ---: |
| FLASH | 15988 B | 16 KB | 97.58% |
| RAM | 2896 B | 4 KB | 70.70% |

</p>

各模块占用分析：图表 及 [数据表](docs/assets/e5291167.csv)

<p align="center">
  <img src="docs/assets/4acaacdb.svg" width=49%>
  <img src="docs/assets/48ece97e.svg" width=49%>
</p>

**4. 源代码统计与模块地图**

手写源代码规模: 42 个文件, 3591 行, 109,565 B. [数据表](docs/assets/dc06ce40.csv)

<p align="center">
  <img src="docs/assets/79b09524.svg" width=49%>
  <img src="docs/assets/1e0a1987.svg" width=49%>
</p>

## 音乐与版权

设备在倒计时结束时会播放一段旋律。我改编并制作了两份旋律：

| 文件 | 原曲 | 原曲版权方 |
| :--: | :--: | :--: |
| [midi_true_9503f03f.hpp](Core/Music/midi_true_9503f03f.hpp) | TruE | 米哈游 (miHoYo) / HOYO-MiX |
| [midi_up_the_hill_dc97affa.hpp](Core/Music/midi_up_the_hill_dc97affa.hpp) | 上山岗 | ilem |

<!-- Agent: 翻译时，需额外保留《上山岗》的中文名称。 -->

范围：复用原曲旋律，并进行大范围删减与时间量化，以生成蜂鸣器播放用的音符表。不包含原曲的歌词、和声、原曲录音等。

本项目对原曲旋律的使用仅限个人的非商业用途。超出该范围使用前，请先取得原权利人的许可。详见 [COPYRIGHT_TruE](Core/Music/COPYRIGHT_TruE.zh.md)，[COPYRIGHT_Up_the_Hill](Core/Music/COPYRIGHT_Up_the_Hill.zh.md)。

## 文件目录

- [cmake/patches/](cmake/patches/): STM32 驱动补丁
- [Core/](Core/): 源代码
- [docs/](docs/): 文档
- [docs/assets/](docs/assets/): 文档资源
- [docs/assets/analysis/](docs/assets/analysis/): AI Agent 制作的源码分析与图表渲染 Python 程序
- [Drivers/](Drivers/): STM32 驱动
- [hardware/](hardware/): 硬件设计 (PCB 与外壳)
- [tools/midi2hpp/](tools/midi2hpp/): 将 MIDI 文件转换为蜂鸣器时序表的工具

## 人工工作, 第三方代码 与 AI Agent 工作

LLM / AI Agent：

- 设计软件模块
- 实现 [tools/midi2hpp/midi2hpp.py](tools/midi2hpp/midi2hpp.py)
- 数据统计与图表绘制
- 草拟中文文档、翻译英文文档
- 撰写 [Core/Music/](Core/Music/) 下的四份版权提醒

第三方代码：STM32CubeMX/CubeIDE 工程框架, STM32 驱动

人工：

- 硬件设计：元件选型、PCB 绘制、外壳建模
- 设计软件系统架构
- 软件模块的审计、深度优化与实现
- 裁剪 STM32 驱动
- 绘制 UI 图标设计与
- 撰写中文文档、审查英文文档
- 审查全部 AI 工作
- 所有未提及的其他工作

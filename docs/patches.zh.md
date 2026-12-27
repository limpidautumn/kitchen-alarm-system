# 补丁注释

## HAL I2C 驱动补丁

[cmake/patches/stm32f0xx_hal_i2c.patch](../cmake/patches/stm32f0xx_hal_i2c.patch)

### 应用条件

I2C 仅用于主机 DMA 发送：每次一笔 1~255 字节的独立事务，硬件自动产生 STOP；不涉及接收、从机、监听、寄存器地址访问、多段续传或中断驱动传输等工作模式。

### 补丁内容

- `HAL_I2C_Master_Transmit_DMA()`：添加 `Size <= 255` 守卫；将短传输 `XferISR` 由 `I2C_Master_ISR_IT` 改为 `I2C_Master_ISR_DMA`，断开 IT 状态机引用。
- `I2C_Master_ISR_DMA()`：删除 RELOAD 和 Sequential Transfer 对应的 TCR、TC 分支。
- `I2C_ITError()`：删除 LISTEN 分支和 RX DMA abort 分支。
- `I2C_DMAMasterTransmitCplt()`：删除 RELOAD 模式的 DMA 分块续传分支。
- `I2C_Enable_IRQ()`：删除 Slave/Mem DMA 引用；关闭 TC、TXI 中断。

作用：断开对其他状态机的引用，使 LTO 丢弃未使用的 I2C 代码，约节省 2 KB Flash。

## HAL TIM 驱动补丁

[cmake/patches/stm32f0xx_hal_tim.patch](../cmake/patches/stm32f0xx_hal_tim.patch)

### 应用条件

- HAL_TIM_Base_Init() 及 HAL_TIM_PWM_Init() 初始化的句柄，仅使用普通通道 1，且不使用互补通道。

### 补丁内容

- `HAL_TIM_Base_Init()` 与 `HAL_TIM_PWM_Init()`：仅初始化普通通道 1。

作用：让编译器看到其余通道状态恒为初始值，配合 LTO 删除未使用通道相关代码。节省约 132 B Flash。

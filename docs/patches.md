# Patch Notes

## HAL I2C Driver Patch

[cmake/patches/stm32f0xx_hal_i2c.patch](../cmake/patches/stm32f0xx_hal_i2c.patch)

### Applicability

I2C is used only for master DMA transmission: each transaction is an independent 1–255-byte transfer, and hardware generates STOP automatically. Receive, slave, listen, register-address access, multi-part sequential transfer, and interrupt-driven transfer modes are not used.

### Patch Contents

- `HAL_I2C_Master_Transmit_DMA()`: adds a `Size <= 255` guard; changes `XferISR` for short transfers from `I2C_Master_ISR_IT` to `I2C_Master_ISR_DMA`, disconnecting the IT state machine reference.
- `I2C_Master_ISR_DMA()`: removes the TCR and TC branches for RELOAD and Sequential Transfer.
- `I2C_ITError()`: removes the LISTEN branch and the RX DMA abort branch.
- `I2C_DMAMasterTransmitCplt()`: removes the DMA chunked-transfer continuation branch for RELOAD mode.
- `I2C_Enable_IRQ()`: removes Slave/Mem DMA references; disables TC and TXI interrupts.

Effect: disconnects references to other state machines so LTO discards unused I2C code, saving about 2 KB of Flash.

## HAL TIM Driver Patch

[cmake/patches/stm32f0xx_hal_tim.patch](../cmake/patches/stm32f0xx_hal_tim.patch)

### Applicability

- Handles initialized by HAL_TIM_Base_Init() and HAL_TIM_PWM_Init() use only normal channel 1 and no complementary channels.

### Patch Contents

- `HAL_TIM_Base_Init()` and `HAL_TIM_PWM_Init()`: initialize only normal channel 1.

Effect: lets the compiler see that the remaining channel states always stay at their initial values, allowing LTO to remove code for unused channels. Saves about 132 B of Flash.

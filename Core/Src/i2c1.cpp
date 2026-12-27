#include "i2c1.hpp"

namespace app::i2c1 {

namespace {

static void OnI2cEvent(I2C_HandleTypeDef* hi2c) {
  if (hi2c == &hi2c1) app::i2c1::bus.PollFromIsr();
}

}  // namespace

constinit Bus bus{&hi2c1, Ssd1306::task()};

}  // namespace app::i2c1

extern "C" void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef* hi2c) {
  app::i2c1::OnI2cEvent(hi2c);
}

extern "C" void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef* hi2c) {
  app::i2c1::OnI2cEvent(hi2c);
}

extern "C" void HAL_I2C_ErrorCallback(I2C_HandleTypeDef* hi2c) {
  app::i2c1::OnI2cEvent(hi2c);
}

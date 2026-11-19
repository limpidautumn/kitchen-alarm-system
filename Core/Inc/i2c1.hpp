#ifndef APP_I2C1_HPP_
#define APP_I2C1_HPP_

#include "i2c.h"
#include "i2c_bus.hpp"
#include "ssd1306.hpp"

namespace app::i2c1 {

using Bus = I2cBus<Ssd1306::Task>;

extern Bus bus;

}  // namespace app::i2c1

#endif

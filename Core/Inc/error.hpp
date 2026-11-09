#ifndef APP_ERROR_HPP
#define APP_ERROR_HPP

#include <etl/error_handler.h>

#include "stm32f0xx_hal.h"

namespace app {

// Fatal error path. Kept independent of the time base.
class Error {
 public:
  static void Setup() {
#if defined(ETL_LOG_ERRORS) || defined(ETL_IN_UNIT_TEST)
    etl::error_handler::set_callback<&OnError>();
#endif
  }

  [[noreturn]] static void Fatal() noexcept {
    __disable_irq();
    HAL_NVIC_SystemReset();
    for (;;) continue;
  }

 private:
  static void OnError(const etl::exception&) { Fatal(); }
};

}  // namespace app

#endif

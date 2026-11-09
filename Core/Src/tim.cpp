#include "time_base.hpp"

extern "C" void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef* htim) {
  app::time_base.OnPeriodElapsed(htim);
}

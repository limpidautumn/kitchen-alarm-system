/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f0xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define KEY_1_Pin GPIO_PIN_0
#define KEY_1_GPIO_Port GPIOA
#define KEY_1_EXTI_IRQn EXTI0_1_IRQn
#define SENSOR_WATER_IN_Pin GPIO_PIN_1
#define SENSOR_WATER_IN_GPIO_Port GPIOA
#define SENSOR_WATER_IN_EXTI_IRQn EXTI0_1_IRQn
#define SENSOR_SMOKE_IN_Pin GPIO_PIN_2
#define SENSOR_SMOKE_IN_GPIO_Port GPIOA
#define SENSOR_SMOKE_IN_EXTI_IRQn EXTI2_3_IRQn
#define ALARM_TRIG_Pin GPIO_PIN_3
#define ALARM_TRIG_GPIO_Port GPIOA
#define KEY_2_Pin GPIO_PIN_4
#define KEY_2_GPIO_Port GPIOA
#define KEY_2_EXTI_IRQn EXTI4_15_IRQn
#define LED_1_Pin GPIO_PIN_5
#define LED_1_GPIO_Port GPIOA
#define ENC_B_Pin GPIO_PIN_6
#define ENC_B_GPIO_Port GPIOA
#define ENC_A_Pin GPIO_PIN_7
#define ENC_A_GPIO_Port GPIOA
#define BUZZER_PWM_Pin GPIO_PIN_1
#define BUZZER_PWM_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

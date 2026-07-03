/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "stm32f4xx_hal.h"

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
#define DRCTL_Pin GPIO_PIN_12
#define DRCTL_GPIO_Port GPIOD
#define OSK_Pin GPIO_PIN_13
#define OSK_GPIO_Port GPIOD
#define CS_Pin GPIO_PIN_14
#define CS_GPIO_Port GPIOD
#define PROFILE2_Pin GPIO_PIN_6
#define PROFILE2_GPIO_Port GPIOC
#define PROFILE3_Pin GPIO_PIN_7
#define PROFILE3_GPIO_Port GPIOC
#define MAS_REST_Pin GPIO_PIN_8
#define MAS_REST_GPIO_Port GPIOC
#define SCLK_Pin GPIO_PIN_9
#define SCLK_GPIO_Port GPIOC
#define PWR_Pin GPIO_PIN_8
#define PWR_GPIO_Port GPIOA
#define SDIO_Pin GPIO_PIN_9
#define SDIO_GPIO_Port GPIOA
#define DRHOLD_Pin GPIO_PIN_10
#define DRHOLD_GPIO_Port GPIOA
#define DROVER_Pin GPIO_PIN_11
#define DROVER_GPIO_Port GPIOA
#define UP_DAT_Pin GPIO_PIN_12
#define UP_DAT_GPIO_Port GPIOA
#define PROFILE1_Pin GPIO_PIN_15
#define PROFILE1_GPIO_Port GPIOA

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

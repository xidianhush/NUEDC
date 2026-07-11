/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f4xx_it.c
  * @brief   Interrupt Service Routines.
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

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_it.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "calculation.h"
#include "dma.h"
#include "adc.h"
#include "tim.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
#define LUT_SIZE 64
#define SAMPLE_COUNT 2048
extern uint16_t sine_table[LUT_SIZE];
extern uint16_t sine_index; // 当前索引
extern uint32_t freq_index;
extern uint16_t adc_buffer[SAMPLE_COUNT]; // DMA目标地址

extern uint8_t AdcConvEnd;//引入外部变量
extern uint16_t mode; 
uint16_t presscount_15 = 0; // 按键按下计数
uint16_t presscount_8 = 0; // 按键按下计数
uint16_t presscount_9 = 0; // 按键按下计数

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/
extern DMA_HandleTypeDef hdma_adc1;
extern TIM_HandleTypeDef htim2;
/* USER CODE BEGIN EV */

/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M4 Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */
   while (1)
  {
  }
  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */

  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Memory management fault.
  */
void MemManage_Handler(void)
{
  /* USER CODE BEGIN MemoryManagement_IRQn 0 */

  /* USER CODE END MemoryManagement_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_MemoryManagement_IRQn 0 */
    /* USER CODE END W1_MemoryManagement_IRQn 0 */
  }
}

/**
  * @brief This function handles Pre-fetch fault, memory access fault.
  */
void BusFault_Handler(void)
{
  /* USER CODE BEGIN BusFault_IRQn 0 */

  /* USER CODE END BusFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_BusFault_IRQn 0 */
    /* USER CODE END W1_BusFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Undefined instruction or illegal state.
  */
void UsageFault_Handler(void)
{
  /* USER CODE BEGIN UsageFault_IRQn 0 */

  /* USER CODE END UsageFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_UsageFault_IRQn 0 */
    /* USER CODE END W1_UsageFault_IRQn 0 */
  }
}

/**
  * @brief This function handles System service call via SWI instruction.
  */
void SVC_Handler(void)
{
  /* USER CODE BEGIN SVCall_IRQn 0 */

  /* USER CODE END SVCall_IRQn 0 */
  /* USER CODE BEGIN SVCall_IRQn 1 */

  /* USER CODE END SVCall_IRQn 1 */
}

/**
  * @brief This function handles Debug monitor.
  */
void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}

/**
  * @brief This function handles Pendable request for system service.
  */
void PendSV_Handler(void)
{
  /* USER CODE BEGIN PendSV_IRQn 0 */

  /* USER CODE END PendSV_IRQn 0 */
  /* USER CODE BEGIN PendSV_IRQn 1 */

  /* USER CODE END PendSV_IRQn 1 */
}

/**
  * @brief This function handles System tick timer.
  */
void SysTick_Handler(void)
{
  /* USER CODE BEGIN SysTick_IRQn 0 */

  /* USER CODE END SysTick_IRQn 0 */
  HAL_IncTick();
  /* USER CODE BEGIN SysTick_IRQn 1 */

  /* USER CODE END SysTick_IRQn 1 */
}

/******************************************************************************/
/* STM32F4xx Peripheral Interrupt Handlers                                    */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file (startup_stm32f4xx.s).                    */
/******************************************************************************/

/**
  * @brief This function handles PVD interrupt through EXTI line 16.
  */
void PVD_IRQHandler(void)
{
  /* USER CODE BEGIN PVD_IRQn 0 */

  /* USER CODE END PVD_IRQn 0 */
  HAL_PWR_PVD_IRQHandler();
  /* USER CODE BEGIN PVD_IRQn 1 */

  /* USER CODE END PVD_IRQn 1 */
}

/**
  * @brief This function handles EXTI line[9:5] interrupts.
  */
void EXTI9_5_IRQHandler(void)
{
  /* USER CODE BEGIN EXTI9_5_IRQn 0 */

  //这个按钮是输出单次扫频的
  if(__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_8))
  {
    HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_6); //切换LED灯的状态
    presscount_8++;
    
    if(presscount_8 <= 100)
    {
      //开启
      HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);  //启动TIM1的PWM输出
      HAL_TIM_Base_Start_IT(&htim2);  //启动TIM2的定时器中断
      HAL_TIM_Base_Start(&htim3); //启动TIM3的定时器来触发adc1采集
      HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buffer, SAMPLE_COUNT); //让ADC1去采集200个数，存放到adc_buff数组里
      mode = 1;
    }
    else
    {
      //停止
      HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);  //停止TIM1的PWM输出
      HAL_TIM_Base_Stop_IT(&htim2);  //停止TIM2的定时器中断
      HAL_TIM_Base_Stop(&htim3); //停止TIM3的定时器
      HAL_ADC_Stop_DMA(&hadc1); //停止ADC1的DMA采集
      presscount_8 = 0; // 重置按键计数器
      freq_index = 0; // 重置频率索引
      mode = 0;

    } 
    // 清除 GPIO_PIN_8 的中断标志
    __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_8);
  }

  //这个是显示波形的
  if(__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_9))
  {
    HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_6); //切换LED灯的状态
    presscount_9 = ~presscount_9;
    if(presscount_9)
    {
      //开启
      HAL_TIM_Base_Start(&htim3); //启动TIM3的定时器来触发adc1采集
      HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buffer, SAMPLE_COUNT); //让ADC1去采集200个数，存放到adc_buff数组里
      mode = 3;

    }
    else
    {
      //停止
      HAL_TIM_Base_Stop(&htim3); //停止TIM3的定时器
      HAL_ADC_Stop_DMA(&hadc1); //停止ADC1的DMA采集
      mode = 0;

    } 
    // 清除 GPIO_PIN_8 的中断标志
    __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_9);
  }
  

  /* USER CODE END EXTI9_5_IRQn 0 */
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_8);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_9);
  /* USER CODE BEGIN EXTI9_5_IRQn 1 */
  
  /* USER CODE END EXTI9_5_IRQn 1 */
}

/**
  * @brief This function handles TIM2 global interrupt.
  */
void TIM2_IRQHandler(void)
{
  /* USER CODE BEGIN TIM2_IRQn 0 */

  /* USER CODE END TIM2_IRQn 0 */
  HAL_TIM_IRQHandler(&htim2);
  /* USER CODE BEGIN TIM2_IRQn 1 */

  
  // 计算下一个占空比，例如：
  uint16_t next_cmp = sine_table[sine_index++];
  if (sine_index >= LUT_SIZE) sine_index = 0;
  // 更新 TIM1 的 CCR1
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, next_cmp);
  
  /* USER CODE END TIM2_IRQn 1 */
}

/**
  * @brief This function handles EXTI line[15:10] interrupts.
  */
void EXTI15_10_IRQHandler(void)
{
  /* USER CODE BEGIN EXTI15_10_IRQn 0 */

  //这个按钮是输出连续扫频的
  HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_6); //切换LED灯的状态
  presscount_15 = ~presscount_15;
  if(presscount_15)
  {
    //开启
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);  //启动TIM1的PWM输出
    HAL_TIM_Base_Start_IT(&htim2);  //启动TIM2的定时器中断
    HAL_TIM_Base_Start(&htim3); //启动TIM3的定时器来触发adc1采集
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buffer, SAMPLE_COUNT); //让ADC1去采集200个数，存放到adc_buff数组里
    mode = 2;
  }
  else
  {
    //停止
  
    HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);  //停止TIM1的PWM输出
    HAL_TIM_Base_Stop_IT(&htim2);  //停止TIM2的定时器中断0
    HAL_TIM_Base_Stop(&htim3); //停止TIM3的定时器
    HAL_ADC_Stop_DMA(&hadc1); //停止ADC1的DMA采集

    
    freq_index = 0; // 重置频率索引
    mode = 0;
    
  } 
  /* USER CODE END EXTI15_10_IRQn 0 */
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_15);
  /* USER CODE BEGIN EXTI15_10_IRQn 1 */

  /* USER CODE END EXTI15_10_IRQn 1 */
}

/**
  * @brief This function handles DMA2 stream0 global interrupt.
  */
void DMA2_Stream0_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Stream0_IRQn 0 */

  /* USER CODE END DMA2_Stream0_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_adc1);
  /* USER CODE BEGIN DMA2_Stream0_IRQn 1 */
  AdcConvEnd = 1;

  /* USER CODE END DMA2_Stream0_IRQn 1 */
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

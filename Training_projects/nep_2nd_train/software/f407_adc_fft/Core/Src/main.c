/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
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
#include "adc.h"
#include "dma.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include "arm_math.h"
#include "arm_const_structs.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

// 基础功能 ADC 相关参数的定义
#define adc_SIZE 4096*2 // ADC 采样大小的定义
uint16_t adcConvertValue[adc_SIZE];// 存放 ADC 采样数据的数组
__IO uint8_t AdcConvEnd = 0; // AdcConvEnd用来检测ADC是否采集完毕，0：没有采集完毕1：采集完毕，在stm32f1xx_it里的DMA完成中断进行修改


// 基础功能 FFT分析 相关参数的定义
#define FFT_SIZE 4096
#define FFT_LEN FFT_SIZE 
uint32_t SAMPLING_FREQUENCY = 100000;
float32_t inputSignal[FFT_SIZE*2];// FFT 输入信号数组
float32_t fftOutput[FFT_SIZE];// FFT 输出数组
uint32_t index_;// 存放 FFT 输出中最大值的索引
float32_t frequency = 100000;// 用于存放计算结果的频率变量
uint16_t min, max;// 用于存放最大最小值

// 提升功能 定义水平灵敏度(采样频率)
#define BUTTON_PIN GPIO_PIN_15
#define BUTTON_PORT GPIOB

volatile uint8_t buttonPressCount1 = 0;
volatile uint32_t arr_values[] = {600 - 1, 60 - 1, 6 - 1};
volatile uint32_t currentArrIndex1 = 0;
volatile uint32_t samplingFrequencies[] = {100000, 1000000, 10000000};

// 提升功能 定义垂直灵敏度参数
#define BUTTON_PIN GPIO_PIN_8
#define BUTTON_PORT GPIOD

volatile uint8_t buttonPressCount2 = 0;
volatile uint32_t max_pixel_values[] = {264, 1320};
volatile uint32_t currentArrIndex2 = 0;
volatile uint16_t max_pixel = 264;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
uint8_t map_adc_to_8bit(uint16_t adc_value)
{
  // 将ADC值从0-4095映射到0-max_pixel
  return (uint8_t)((adc_value * max_pixel) / 4095);
}

void findMinMax(uint16_t *array, uint32_t size, uint16_t *min, uint16_t *max) {
    if (size == 0) {
        *min = 0;
        *max = 0;
        return;
    }

    *min = array[0];
    *max = array[0];

    for (uint32_t i = 1; i < size; i++) {
        if (array[i] < *min) {
            *min = array[i];
        }
        if (array[i] > *max) {
            *max = array[i];
        }
    }
}
void fftCalculate(void)// FFT 计算函数
{
    arm_cfft_f32(&arm_cfft_sR_f32_len4096, inputSignal, 0, 1);// 执行 FFT 计算
    arm_cmplx_mag_f32(inputSignal, fftOutput, FFT_LEN);// 计算 FFT 输出的幅度
    index_ = 0;// 查找 FFT 输出中的最大值
    float32_t maxValue = fftOutput[1];
    for (uint32_t i = 1; i < FFT_LEN/2; i++)
    {
        if (fftOutput[i] > maxValue)
        {
            maxValue = fftOutput[i];
            index_ = i;
        }
    }
		//arm_max_f32(&fftOutput[1], FFT_LEN, &maxValue, &index_); // 使用 arm_max_f32 函数快速找到 FFT 输出中的最大值及其索引
    frequency = (float32_t)index_ * (float32_t)SAMPLING_FREQUENCY / (float32_t)FFT_SIZE;// 根据最大值的索引计算信号的频率

}


// void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
//   if (GPIO_Pin == BUTTON_PIN) {
//       buttonPressCount++;
//       if (buttonPressCount >= 3) {
//           buttonPressCount = 0;
//       }
//       currentArrIndex = buttonPressCount;
//       __HAL_TIM_SET_AUTORELOAD(&htim3, arr_values[currentArrIndex]);
//       __HAL_TIM_RELOAD_COUNTER(&htim3);
//   }
// }

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */

  HAL_UART_Transmit(&huart1, (uint8_t *)"Start ADC DMA\n", 13, HAL_MAX_DELAY);
  HAL_TIM_Base_Start(&htim3);
  HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adcConvertValue, adc_SIZE);//启动ADC的DMA传输，采2*2048点
  
  // 等待转换完毕
  while (!AdcConvEnd)                                   
  {
  }
  
  // //打印adcConvertValue的值
  // for (int i = 0; i < adc_SIZE; i++)
  // {
  //   printf("%d\n", adcConvertValue[i]);
  // }

  printf("Start FFT\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    if (AdcConvEnd == 1)
    {
      for(int j=0;j<FFT_SIZE;j++)//采样数据转换
      {
        inputSignal[j*2]=(adcConvertValue[j])*3.3f/4095.0f;//12位采样数字值对应为0-3.3伏
        inputSignal[j*2+1]=0;//交替插零，添加数据的虚部
      }

      fftCalculate();

      findMinMax(adcConvertValue, FFT_SIZE, &min, &max);
      
      //把采样率传到串口屏上
      printf("page0.t0.txt=\"%.1fKHz\"\xff\xff\xff", (float)SAMPLING_FREQUENCY / 1000.0f);
    
      //把垂直分辨率传到串口屏上
      printf("page0.t5.txt=\"%.2d\"\xff\xff\xff", max_pixel_values[currentArrIndex2]);
      // 把频率传到串口屏上
      printf("page0.t4.txt=\"f:%.1fHz\"\xff\xff\xff", frequency);
      // 把最大值传到串口屏上
      printf("page0.t1.txt=\"Max:%.2fV\"\xff\xff\xff", max * 3.3f / 4095.0f);
      // 把最小值传到串口屏上
      printf("page0.t2.txt=\"Min:%.2fV\"\xff\xff\xff", min * 3.3f / 4095.0f);
      // 把波形传到串口屏上
      //for (int i = 0; i < adc_SIZE / 2; i++)
      { // 有200个数据点
        //uint8_t mapped_value = map_adc_to_8bit(adcConvertValue[i]);
        // // 向曲线s0的通道0传输1个数据, add指令不支持跨页面
        // printf("add s0.id,0,%d\xff\xff\xff", mapped_value);
      }

      //向曲线s0的通道0透传400个数据,addt指令不支持跨页面
      printf("addt s0.id,0,400\xff\xff\xff");

      //等待适量时间
      HAL_Delay(300);

      for(int i =0;i<400;i++)
      {
        uint8_t mapped_value = map_adc_to_8bit(adcConvertValue[i]);
        printf("%c", mapped_value);
      }

      //确保透传结束，以免影响下一条指令
      printf("\x01\xff\xff\xff");

      

      // 重置标志位，以便下次采集处理
      AdcConvEnd = 0;

      // 重新开启接收
      HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adcConvertValue, adc_SIZE);
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 60;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

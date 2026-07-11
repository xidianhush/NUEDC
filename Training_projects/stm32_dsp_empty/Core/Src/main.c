/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "adc.h"
#include "dac.h"
#include "dma.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include "arm_math.h"
#include "arm_const_structs.h"
#include "calculation.h"
#include "serial.h"
#include "sampling.h"
#include "fpga.h"
#include "ad9959.h"
#include "ads.h"   
//#include "serial.h"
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
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim == (&htim9))
    {
      HAL_GPIO_TogglePin(GPIOA,GPIO_PIN_6);
      
    }
}

// 模式相关参数
__IO uint16_t mode  = 0;

// ADC采集数据
#define ADC_SIZE 2048 // ADC 采样大小的定义
uint16_t adc_buff[ADC_SIZE];// 存放 ADC 采样数据的数组
__IO uint8_t AdcConvEnd = 0; // AdcConvEnd用来检测ADC是否采集完毕，0：没有采集完毕1：采集完毕，在stm32f1xx_it里的DMA完成中断进行修改

// 与串口屏通信相关参数
uint8_t usart1_data[30];
uint8_t send_data[8] = {0x91, 0x20, 0x10, 0x03, 0x00, 0x00, 0x00, 0x00}; // 发送数据

// 与fpga的串口通信
#define RX_BUFFER_SIZE 16
uint8_t usart2_data[16];
extern uint64_t value;


// 算30M 处衰减的参数
float avg = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_USART2_UART_Init();
  MX_USART1_UART_Init();
  MX_USART3_UART_Init();
  MX_SPI1_Init();
  MX_TIM9_Init();
  MX_TIM1_Init();
  MX_DAC_Init();
  /* USER CODE BEGIN 2 */
  printf("page0.t0.txt=\"not work\"\xff\xff\xff");
  ad9959_init();
  ad9959_write_amplitude(AD9959_CHANNEL_0,2047);
  ad9959_write_frequency(AD9959_CHANNEL_0,30000000);
  
  /*1.输出固定电压值*/
	//设置DAC电压值
	HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 1117);
	//启动DAC输出
	HAL_DAC_Start(&hdac,DAC_CHANNEL_1);
  

  // 初始化串口屏接收
  HAL_UARTEx_ReceiveToIdle_DMA(&huart1, usart1_data, sizeof(usart1_data)); //用这个扩展函数开启USART1的接收，第一个参数是串口指针，第二哥参数是要接受的变量数组的指针，第三个变量是一次能接收的最大数据长度
  //HAL_UARTEx_ReceiveToIdle_DMA(&huart2, usart2_data, sizeof(usart2_data)); //用这个扩展函数开启USART2的接收，第一个参数是串口指针，第二哥参数是要接受的变量数组的指针，第三个变量是一次能接收的最大数据长度

  HAL_Delay(20);

  HAL_TIM_Base_Start(&htim3); //开启定时器3
  HAL_TIM_Base_Start_IT(&htim9);   
  //HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buff, ADC_SIZE); //让ADC1去采集ADC_SIZE个数，存放到adc_buff数组里
  //while (!AdcConvEnd); 
  

  

  
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    if(mode == 1){
      // 双端
      CableType(); // 判断线对关系
      Test_UTP_or_SFTP();	 // 判断UTP或SFTP
      Calculate_Loss(); // 计算交流衰减
      Calculate_Resistor(); // 计算电阻
      HAL_Delay(500);
      mode = 0;
      printf("page0.t0.txt=\"not work\"\xff\xff\xff");
    }
    else if(mode == 2){
      // 单端
		
      //电容法测测长度
      HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buff, ADC_SIZE); //让ADC1去采集ADC_SIZE个数，存放到adc_buff数组里
      while (!AdcConvEnd); 

      //process
      // // 发送串口调试
      // for(int i = 0; i < ADC_SIZE; i++) {
      //     printf("%.2f\n", adc_buff[i] * 3.3 / 4095); // 打印ADC采集到的数据
      // }

      AdcConvEnd = 0;
      Measure_Length(); 



      // HAL_GPIO_WritePin(mux0_GPIO_Port, mux0_Pin, GPIO_PIN_SET);
      // HAL_UARTEx_ReceiveToIdle_DMA(&huart2, usart2_data, sizeof(usart2_data)); //用这个扩展函数开启USART2的接收，第一个参数是串口指针，第二哥参数是要接受的变量数组的指针，第三个变量是一次能接收的最大数据长度7
      // HAL_GPIO_WritePin(mux0_GPIO_Port, mux0_Pin, GPIO_PIN_RESET); 
      HAL_Delay(500);
      mode = 0;
      printf("page0.t0.txt=\"not work\"\xff\xff\xff");
    }
    
    // if(AdcConvEnd){
    //   // // 发送串口调试
    //   // for(int i = 0; i < ADC_SIZE; i++) {
    //   //   printf("%.2f\n", adc_buff[i] * 3.3 / 4095); // 打印ADC采集到的数据
    //   // }

    //   //process
	  //   //Calculate_Average_Test(adc_buff,ADC_SIZE, avg); // 计算平均值																				
      

    //   // 重置标志位，然年重新开始采集
    //   AdcConvEnd = 0; // 重置AdcConvEnd
    //   HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buff, ADC_SIZE); //让ADC1去采集ADC_SIZE个数，存放到adc_buff数组里
    // }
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
  RCC_OscInitStruct.PLL.PLLN = 72;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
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
#ifdef USE_FULL_ASSERT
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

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
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include "arm_math.h"
#include "arm_const_structs.h"
#include "AD9910.h"
#include "calculation.h"
#include "serial.h"
#include "sampling.h"
#include "wave.h"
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
// ADC�ɼ��ع�����
#define ADC_SIZE 1024 // ADC ������С�Ķ���
uint16_t adc_buff[ADC_SIZE];// ���? ADC �������ݵ�����
__IO uint8_t AdcConvEnd = 0; // AdcConvEnd�������ADC�Ƿ�ɼ���ϣ�0��û�вɼ����?1���ɼ���ϣ���stm32f1xx_it���DMA����жϽ����޸�?

/* Ƶ��/��ֵ���� */
#define WINDOW_SIZE 5
#define HARMONICS_TO_ANALYZE 5  // ������г������
extern uint32_t maxIndex_A;
extern uint32_t maxIndex_B;

extern int16_t Spectrum_Index_A[HARMONICS_TO_ANALYZE];
extern float32_t correctedFreq_A[HARMONICS_TO_ANALYZE];
extern float32_t correctedMag_A[HARMONICS_TO_ANALYZE];

extern int16_t Spectrum_Index_B[HARMONICS_TO_ANALYZE];
extern float32_t correctedFreq_B[HARMONICS_TO_ANALYZE];
extern float32_t correctedMag_B[HARMONICS_TO_ANALYZE];

// DAC
#define LUT_SIZE 100
extern uint16_t sine_table[LUT_SIZE];
uint32_t arr;

// �봮����ͨ����ز���?
uint8_t receiveData[30];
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
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  MX_ADC2_Init();
  MX_ADC3_Init();
  MX_DAC_Init();
  MX_TIM4_Init();
  MX_TIM5_Init();
  /* USER CODE BEGIN 2 */
  initSineTableFromValue(0.1, 2.1);
  AD9910_Init();

  /*�ɵ�Ƶ�ʡ����ȡ���λ�����Ҳ�*/
  AD9910_FreWrite(10000); //д���Ƶ��?1KHz����Χ��0~420000000����ӦƵ��0Hz~420MHz
  AD9910_AmpWrite(16383); //д���������󡣷�Χ��0~16383��Ӧ����?0mv~800mv(����)

  // ��ʼ������������
  HAL_UARTEx_ReceiveToIdle_DMA(&huart1, receiveData, sizeof(receiveData)); //�������չ��������USART2�Ľ��գ���һ�������Ǵ���ָ�룬�ڶ���������?���ܵı��������ָ��?������������һ���ܽ��յ�������ݳ���?

  HAL_Delay(20);

  HAL_TIM_Base_Start(&htim3); //������ʱ��3
  HAL_TIM_Base_Start(&htim4);                           //开启定时器2
  HAL_TIM_Base_Start(&htim5);                           //开启定时器3
  //HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buff, ADC_SIZE); //��ADC1ȥ�ɼ�ADC_SIZE��������ŵ�adc_buff������
  HAL_DAC_Start_DMA(&hdac, DAC_CHANNEL_1,  (uint32_t*)sine_table, LUT_SIZE, DAC_ALIGN_12B_R); 
  
  while (!AdcConvEnd); 
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    
    if(AdcConvEnd){
      // // ���ʹ��ڵ���
      for(int i = 0; i < ADC_SIZE; i++) {
        printf("%.2f\n", adc_buff[i] * 3.3 / 4095); // ��ӡADC�ɼ���������
      }

      // process
      FFT_Process();
      Calculate_Base_Freq();

       // 取第一个谐波的频率作为基准频率
      
      arr = (72000000 / 100) / (uint32_t)(correctedFreq_A[0]) - 1; //计算arr的值,先将基频转换为整数
      __HAL_TIM_SET_AUTORELOAD(&htim4, 37); 
      HAL_DAC_Start_DMA(&hdac, DAC_CHANNEL_1,  (uint32_t*)sine_table, LUT_SIZE, DAC_ALIGN_12B_R); //开启DAC1的DMA传输，将正弦波的占空比数据送入DAC1
	  
      

      // ���ñ�־λ��Ȼ�����¿�ʼ�ɼ�
      AdcConvEnd = 0; // ����AdcConvEnd
      HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buff, ADC_SIZE); //��ADC1ȥ�ɼ�ADC_SIZE��������ŵ�adc_buff������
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

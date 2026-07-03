#ifndef __AD9910_H__
#define __AD9910_H__

#include "stm32f4xx_hal.h" 
#include "gpio.h" 

#define uchar unsigned char
#define uint unsigned int
#define ulong unsigned long
#define u32 uint32_t
#define u16 uint16_t

#define AD9910_PWR(set) \
  HAL_GPIO_WritePin(PWR_GPIO_Port, PWR_Pin, (set ? GPIO_PIN_SET : GPIO_PIN_RESET))

#define AD9910_SDIO(set) \
  HAL_GPIO_WritePin(SDIO_GPIO_Port, SDIO_Pin, (set ? GPIO_PIN_SET : GPIO_PIN_RESET))

#define AD9910_DRHOLD(set) \
  HAL_GPIO_WritePin(DRHOLD_GPIO_Port, DRHOLD_Pin, (set ? GPIO_PIN_SET : GPIO_PIN_RESET))

#define AD9910_DROVER(set) \
  HAL_GPIO_WritePin(DROVER_GPIO_Port, DROVER_Pin, (set ? GPIO_PIN_SET : GPIO_PIN_RESET))

#define AD9910_UP_DAT(set) \
  HAL_GPIO_WritePin(UP_DAT_GPIO_Port, UP_DAT_Pin, (set ? GPIO_PIN_SET : GPIO_PIN_RESET))

#define AD9910_PROFILE1(set) \
  HAL_GPIO_WritePin(PROFILE1_GPIO_Port, PROFILE1_Pin, (set ? GPIO_PIN_SET : GPIO_PIN_RESET))

#define AD9910_PROFILE2(set) \
  HAL_GPIO_WritePin(PROFILE2_GPIO_Port, PROFILE2_Pin, (set ? GPIO_PIN_SET : GPIO_PIN_RESET))

#define AD9910_PROFILE3(set) \
  HAL_GPIO_WritePin(PROFILE3_GPIO_Port, PROFILE3_Pin, (set ? GPIO_PIN_SET : GPIO_PIN_RESET))

#define AD9910_MAS_REST(set) \
  HAL_GPIO_WritePin(MAS_REST_GPIO_Port, MAS_REST_Pin, (set ? GPIO_PIN_SET : GPIO_PIN_RESET))

#define AD9910_SCLK(set) \
  HAL_GPIO_WritePin(SCLK_GPIO_Port, SCLK_Pin, (set ? GPIO_PIN_SET : GPIO_PIN_RESET))

#define AD9910_DRCTL(set) \
  HAL_GPIO_WritePin(DRCTL_GPIO_Port, DRCTL_Pin, (set ? GPIO_PIN_SET : GPIO_PIN_RESET))

#define AD9910_OSK(set) \
  HAL_GPIO_WritePin(OSK_GPIO_Port, OSK_Pin, (set ? GPIO_PIN_SET : GPIO_PIN_RESET))

#define AD9910_CS(set) \
  HAL_GPIO_WritePin(CS_GPIO_Port, CS_Pin, (set ? GPIO_PIN_SET : GPIO_PIN_RESET))




typedef enum {
  TRIG_WAVE = 0,
  SQUARE_WAVE,
  SINC_WAVE,
} AD9910_WAVE_ENUM;

void AD9910_Init();
void AD9910_FreWrite(ulong Freq);
void AD9910_AmpWrite(uint16_t Amp);
void AD9910_PhaseWrite(float Phase);
void Set_RAM_Wave_Frequency(uint32_t freq);
void AD9910_RAM_WAVE_Set(AD9910_WAVE_ENUM wave);
void AD9910_DRG_AMP_Init(void);
void AD9910_DRG_FreInit_AutoSet(uint16_t autoSweepEn);
void AD9910_DRG_FrePara_Set(u32 lowFre, u32 upFre, u32 posStep, u32 negStep,
                            u16 posRate, u16 negRate);

#endif
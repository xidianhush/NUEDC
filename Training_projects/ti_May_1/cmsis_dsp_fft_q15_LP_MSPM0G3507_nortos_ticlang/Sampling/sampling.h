
#ifndef SAMPLING_H_
#define SAMPLING_H_

#include "arm_const_structs.h"
#include "arm_math.h"
#include "ti_msp_dl_config.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief 初始化采样系统（可选）
 */
void Sampling_Init(void);

/**
 * @brief 启用等效采样模式（比如提高定时器触发频率）
 */
void Sampling_EnableEquivalentMode(void);

/**
 * @brief 禁用等效采样，恢复普通采样模式
 */
void Sampling_DisableEquivalentMode(void);

/**
 * @brief 设置定时器周期（单位：微秒）
 * @param ns 纳秒值（如 10 表示 10ns）
 */
void Sampling_SetPeriod_ns(float32_t ns);

/**
 * @brief 查询是否已启用等效采样
 */
bool Sampling_IsEquivalentMode(void);

#endif


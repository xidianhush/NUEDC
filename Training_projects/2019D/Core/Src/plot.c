#include "stdio.h"
#include "math.h"
#include "stm32f4xx_hal.h"
#include "swap.h" // 包含 A 数组和 freq_min, freq_max, step 的定义
#include "serial.h"

extern float_t A[]; // 定义在 swap.c 文件中
uint32_t y_display[299]; // 用于存储 dB 值

/**
 * @brief  将电压幅值转换为 dB
 * @param voltage 实际电压值 (假设参考电压为 1V)
 * @retval 返回对应的 dB 值
 */
float_t toDecibel(float_t voltage) {
    if (voltage <= 0.0f) return -INFINITY;
    return 20.0f * log10f(voltage);
}

/**
 * @brief  绘制波特图的幅频特性
 * @note   这个函数只是一个伪代码框架，实际绘图需调用图形库如 u8g2、TFT LCD 库等
 */
void baudPlot(void) {
    uint32_t freq_min = 1000;
    uint32_t freq_max = 300000;
    uint32_t step = 1000;
    uint16_t target = (freq_max - freq_min) / step;

    for (int i = 0; i <= target && i < 299; i++) {
        float_t frequency = (float_t)(freq_min + i * step); // 当前频率
        float_t magnitude = A[i];                        // 从数组中取出幅值
        float_t dbValue = toDecibel(magnitude);          // 转换为 dB
        y_display[i] = (uint32_t)dbValue;        // 存储 dB 值
    }
    HMI_Wave_Clear("s0.id", 0);
    HMI_Wave_Fast("s0.id", 0, target, y_display); // 发送数据到串口屏
}
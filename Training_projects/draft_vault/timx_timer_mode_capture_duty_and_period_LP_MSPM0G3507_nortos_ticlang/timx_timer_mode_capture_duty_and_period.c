/*
 * Copyright (c) 2020, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "ti_msp_dl_config.h"

volatile uint32_t gRisingEdgeTick = 0;
volatile uint32_t gPrevRisingEdgeTick = 0;
volatile uint32_t gFallingEdgeTick = 0;

volatile uint32_t gPWMPeriod = 0;
volatile uint32_t gPWMDuty = 0;

int main(void)
{
    volatile static uint32_t pwmPeriod;
    __attribute__((unused)) volatile static uint32_t pwmDuty;

    SYSCFG_DL_init();


    /*
     * Forcing timers to halt immediately to prevent timers getting out of sync
     * when code is halted
     */
    DL_TimerG_setCoreHaltBehavior(
        CAPTURE_0_INST, DL_TIMER_CORE_HALT_IMMEDIATE);
    DL_TimerG_setCoreHaltBehavior(PWM_0_INST, DL_TIMER_CORE_HALT_IMMEDIATE); //

    NVIC_EnableIRQ(CAPTURE_0_INST_INT_IRQN);
    DL_TimerG_startCounter(CAPTURE_0_INST);
    DL_TimerG_startCounter(PWM_0_INST);

    while (1) {
    
    }
}

void CAPTURE_0_INST_IRQHandler(void)
{
    uint32_t status = DL_TimerG_getPendingInterrupt(CAPTURE_0_INST);

    switch (status) {
        case DL_TIMERG_IIDX_CC1_DN:  // 上升沿：记录周期
            gPrevRisingEdgeTick = gRisingEdgeTick;
            gRisingEdgeTick = DL_TimerG_getCaptureCompareValue(
                CAPTURE_0_INST, DL_TIMER_CC_0_INDEX);

            // 有上一个上升沿才计算周期
            if (gPrevRisingEdgeTick != 0) {
                gPWMPeriod = gPrevRisingEdgeTick - gRisingEdgeTick;  // 向下计数
            }
            break;

        case DL_TIMERG_IIDX_CC0_UP:  // 下降沿：记录高电平结束
            gFallingEdgeTick = DL_TimerG_getCaptureCompareValue(
                CAPTURE_0_INST, DL_TIMER_CC_1_INDEX);

            if (gPWMPeriod != 0) {
                uint32_t highTime = gRisingEdgeTick - gFallingEdgeTick;
                gPWMDuty = (highTime * 100) / gPWMPeriod;
            }

            break;

        case DL_TIMERG_IIDX_ZERO:  // 溢出，丢弃数据
            gPWMPeriod = 0;
            gPWMDuty = 0;
            gRisingEdgeTick = 0;
            gPrevRisingEdgeTick = 0;
            break;

        default:
            break;
    }
}
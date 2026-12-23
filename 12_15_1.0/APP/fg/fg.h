/**
 * @file    fg.h
 * @brief   函数发生器（Function Generator）对外接口声明
 * @author  wzw
 * @date    2026-12-23
 * @version 1.0
 *
 * @details
 *   配套实现见 fg.c；模块使用 PA4(DAC_OUT1)、TIM7(TRGO)、DMA2_Channel3。
 */

#ifndef OSC_FG_H
#define OSC_FG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------ 头文件依赖 ------------------------------ */
#include "main.h"

/* ------------------------------ 宏与常量 ------------------------------- */
#define FG_WAVE_POINTS      256U       /* 单个周期采样点数 */
#define FG_VREF_V           3.3f      /* 实测 VDDA；改动后需按公式重算波形表 */
#define FG_PA4_ZERO_V       1.0f      /* 使 TP1 输出 0V 的 PA4 电压（后级减 1V） */
#define FG_PA4_MAX_V        2.0f      /* 后级允许的 PA4 上限（对应 TP1 = +2V） */
#define FG_DAC_ZERO_CODE    1241U     /* 1.0V / 3.3V * 4095，TP1 过零点 */
#define FG_DAC_MAX_CODE     2482U     /* 2.0V / 3.3V * 4095，TP1 正峰 */

/* ------------------------------ 类型定义 ------------------------------- */
/* 波形类型枚举：正弦 / 方波 / 三角波 */

/* ---------------------------- 全局变量声明 ----------------------------- */
/* 外设句柄由 main.c 定义，本模块使用 */
extern DAC_HandleTypeDef hdac;
extern DMA_HandleTypeDef hdma_dac_ch1;
extern TIM_HandleTypeDef htim7;

/* ---------------------------- 函数接口声明 ----------------------------- */

/**
 * @brief   启动 DAC 正弦波输出
 * @param   None
 * @retval  None
 * @note    调用前必须完成 MX_DMA_Init()、MX_DAC_Init() 和 MX_TIM7_Init()。
 *          启动失败时进入 Error_Handler()。
 */
void DAC_DMA_Init(void);
#ifdef __cplusplus
}
#endif

#endif /* OSC_FG_H */

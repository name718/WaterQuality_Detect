/**
  ******************************************************************************
  * @file    adc.h
  * @brief   STM32F103 ADC1 的 PA0/PA1 模拟输入底层驱动头文件
  ******************************************************************************
  */

#ifndef __ADC_H
#define __ADC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx.h"

/**
 * @brief 初始化 PA0 模拟输入、ADC1 时钟和自校准
 */
void ADC_PA0_Init(void);

/**
 * @brief 启动一次 ADC1 通道 0 转换并阻塞等待结果
 * @retval 12 位 ADC 原始值，范围为 0～4095
 */
uint16_t ADC_PA0_Read(void);

/**
 * @brief 初始化 PA1 模拟输入、ADC1 时钟和自校准
 */
void ADC_PA1_Init(void);

/**
 * @brief 启动一次 ADC1 通道 1 转换并阻塞等待结果
 * @retval 12 位 ADC 原始值，范围为 0～4095
 */
uint16_t ADC_PA1_Read(void);

#ifdef __cplusplus
}
#endif

#endif /* __ADC_H */

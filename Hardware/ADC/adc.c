/**
  ******************************************************************************
  * @file    adc.c
  * @brief   STM32F103 ADC1 的 PA0/PA1 寄存器级驱动实现
  * @note    本层只负责 ADC 硬件配置与单次采样，不处理滤波和物理量换算
  ******************************************************************************
  */

#include "adc.h"

static void ADC1_CommonInit(void)
{
    volatile uint32_t startup_delay;

    /* 开启 GPIOA 和 ADC1 外设时钟。 */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_ADC1EN;

    /* ADC 时钟为 PCLK2 72MHz / 6 = 12MHz，不超过手册规定的 14MHz。 */
    RCC->CFGR &= ~RCC_CFGR_ADCPRE;
    RCC->CFGR |= RCC_CFGR_ADCPRE_DIV6;

    /* 规则序列长度为 1，通道 0 和通道 1 均采用最长采样时间。 */
    ADC1->SQR1 &= ~ADC_SQR1_L;
    ADC1->SMPR2 = (ADC1->SMPR2 & ~ADC_SMPR2_SMP0) | ADC_SMPR2_SMP0;
    ADC1->SMPR2 = (ADC1->SMPR2 & ~ADC_SMPR2_SMP1) | ADC_SMPR2_SMP1;

    /* 选择软件触发，开启 ADC 后等待内部电路稳定。 */
    ADC1->CR2 = ADC_CR2_EXTTRIG | ADC_CR2_EXTSEL;
    ADC1->CR2 |= ADC_CR2_ADON;
    for (startup_delay = 0; startup_delay < 1000U; startup_delay++)
    {
        __NOP();
    }

    /* 按参考手册要求依次执行校准复位和自校准。 */
    ADC1->CR2 |= ADC_CR2_RSTCAL;
    while (ADC1->CR2 & ADC_CR2_RSTCAL);

    ADC1->CR2 |= ADC_CR2_CAL;
    while (ADC1->CR2 & ADC_CR2_CAL);
}

/**
 * @brief 初始化 PA0 和 ADC1，并执行复位校准与自校准
 */
void ADC_PA0_Init(void)
{
    ADC1_CommonInit();
    GPIOA->CRL &= ~(GPIO_CRL_MODE0 | GPIO_CRL_CNF0);
}

/**
 * @brief 初始化 PA1 和 ADC1，并执行复位校准与自校准
 */
void ADC_PA1_Init(void)
{
    ADC1_CommonInit();
    GPIOA->CRL &= ~(GPIO_CRL_MODE1 | GPIO_CRL_CNF1);
}

/**
 * @brief 执行一次阻塞式 ADC 转换
 * @retval PA0 的 12 位 ADC 原始值
 */
uint16_t ADC_PA0_Read(void)
{
    /* 软件启动转换，等待转换完成标志后读取数据寄存器。 */
    ADC1->SQR3 = 0U;
    ADC1->CR2 |= ADC_CR2_SWSTART;
    while (!(ADC1->SR & ADC_SR_EOC));
    return (uint16_t)ADC1->DR;
}

/**
 * @brief 执行一次阻塞式 ADC 转换
 * @retval PA1 的 12 位 ADC 原始值
 */
uint16_t ADC_PA1_Read(void)
{
    ADC1->SQR3 = 1U;
    ADC1->CR2 |= ADC_CR2_SWSTART;
    while (!(ADC1->SR & ADC_SR_EOC));
    return (uint16_t)ADC1->DR;
}

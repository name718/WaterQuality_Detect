/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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

/* USER CODE BEGIN Includes */
#include "stm32f10x.h"   // 寄存器操作核心头文件
/* USER CODE END Includes */

/* USER CODE BEGIN PFP */
void RCC_HSE_72M_Init(void);   // 寄存器时钟初始化函数声明
/* USER CODE END PFP */

/* USER CODE BEGIN 0 */
/**
 * @brief 寄存器方式配置HSE 8MHz → SYSCLK=72MHz
 */
void RCC_HSE_72M_Init(void)
{
    RCC->CR |= RCC_CR_HSEON;
    while(!(RCC->CR & RCC_CR_HSERDY));        // 等待外部晶振稳定

    RCC->CFGR &= ~RCC_CFGR_PLLSRC;
    RCC->CFGR |= RCC_CFGR_PLLSRC;             // PLL时钟源选择HSE
    RCC->CFGR &= ~RCC_CFGR_PLLMULL;
    RCC->CFGR |= RCC_CFGR_PLLMULL9;           // 8M ×9 =72M

    RCC->CR |= RCC_CR_PLLON;
    while(!(RCC->CR & RCC_CR_PLLRDY));        // 等待PLL锁定

    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_1;               // 系统时钟切换到PLL
    while((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_1);

    RCC->CFGR |= RCC_CFGR_PPRE1_2;            // APB1二分频，最高36MHz
}
/* USER CODE END 0 */

int main(void)
{
    RCC_HSE_72M_Init();   // 初始化系统72MHz时钟

    // ====================
    // 后续在这里添加：GPIO / ADC / 软件I2C / USART 寄存器初始化
    // ====================

    while (1)
    {
        // 主循环：pH采集、OLED刷新、串口输出
    }
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */

  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

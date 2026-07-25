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
#include "i2c_sw.h"
#include "oled.h"
/* USER CODE END Includes */

/* USER CODE BEGIN PFP */
void RCC_HSE_72M_Init(void);   // 寄存器时钟初始化函数声明
/* USER CODE END PFP */

/* USER CODE BEGIN 0 */
/**
 * @brief 寄存器方式配置 HSE 8MHz → SYSCLK = 72MHz, AHB = 72MHz, APB1 = 36MHz, APB2 = 72MHz
 */
void RCC_HSE_72M_Init(void)
{
    // 1. 开启 HSE 并等待稳定
    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY));

    // 2. 设置 Flash 等待周期为 2 (72MHz必需) 并开启预取缓冲区
    FLASH->ACR |= FLASH_ACR_PRFTBE;
    FLASH->ACR &= ~FLASH_ACR_LATENCY;
    FLASH->ACR |= FLASH_ACR_LATENCY_2;

    // 3. 设置 AHB (HCLK) = SYSCLK, APB2 (PCLK2) = HCLK, APB1 (PCLK1) = HCLK / 2 (36MHz max)
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE2 | RCC_CFGR_PPRE1);
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;

    // 4. 配置 PLL: HSE 作为输入, 倍频 9 (8M × 9 = 72M)
    RCC->CFGR &= ~(RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE | RCC_CFGR_PLLMULL);
    RCC->CFGR |= (RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9);

    // 5. 开启 PLL 并等待锁定
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));

    // 6. 切换系统时钟源到 PLL 并等待切换完成
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}
/* USER CODE END 0 */

int main(void)
{
    RCC_HSE_72M_Init();   // 初始化系统 72MHz 主频

    // 配置 PC13 板载指示灯 (用于运行状态心跳指示)
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
    GPIOC->CRH &= ~(0x0FUL << 20); // 清零 PC13 配置位
    GPIOC->CRH |=  (0x03UL << 20); // 配置 PC13 为通用推挽输出 50MHz

    I2C_SW_Init();        // 初始化软件 I2C (PB6: SCL, PB7: SDA)
    OLED_Init();          // 初始化 OLED 屏幕 (自动探测 0x78/0x7A 地址并清屏)

    // OLED 屏幕测试界面显示
    OLED_ShowString(1, 1, "Water Quality");
    OLED_ShowString(2, 1, "Detect System");
    OLED_ShowString(3, 1, "pH : 7.20");
    OLED_ShowString(4, 1, "TDS: 150 ppm");

    while (1)
    {
        // PC13 闪烁心跳：证明 CPU 与主循环正常运转无卡死
        GPIOC->ODR ^= GPIO_ODR_ODR13;
        Delay_us(500000); // 500ms 翻转一次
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

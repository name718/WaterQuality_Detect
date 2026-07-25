/**
  ******************************************************************************
  * @file    i2c_sw.h
  * @brief   基于 STM32F103 寄存器的软件模拟 I2C (Bit-Banging I2C) 驱动头文件
  * @note    引脚分配: SCL -> PB6, SDA -> PB7
  ******************************************************************************
  */

#ifndef __I2C_SW_H
#define __I2C_SW_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx.h"

/* 硬件引脚与总线定义 --------------------------------------------------------*/
#define I2C_GPIO_PORT           GPIOB                              // 使用 GPIOB 组
#define I2C_RCC_CLK_ENABLE()    (RCC->APB2ENR |= RCC_APB2ENR_IOPBEN) // 使能 GPIOB 外设时钟

#define I2C_SCL_PIN             GPIO_BSRR_BS6                      // PB6 置位掩码
#define I2C_SDA_PIN             GPIO_BSRR_BS7                      // PB7 置位掩码

/* 寄存器配置掩码与偏移量宏定义 (替代魔数) ------------------------------------*/
#define GPIO_CR_MASK_4BIT       (0x0FUL)                           // 4位清零掩码 (0b1111)
#define GPIO_CR_OUT_OD_50MHZ    (0x05UL)                           // 4位配置值：MODE=11(50MHz输出), CNF=01(通用开漏)
#define GPIO_CR_OUT_PP_50MHZ    (0x03UL)                           // 4位配置值：MODE=11(50MHz输出), CNF=00(通用推挽，强上拉)

#define I2C_SCL_PIN_OFFSET      (6 * 4)                            // PB6 在 CRL 寄存器中的起始位偏移量 (bit 24)
#define I2C_SDA_PIN_OFFSET      (7 * 4)                            // PB7 在 CRL 寄存器中的起始位偏移量 (bit 28)

/* 寄存器级高速引脚电平控制宏 (使用 BSRR / BRR 保证写操作原子性) -------------*/
#define I2C_SCL_HIGH()          (I2C_GPIO_PORT->BSRR = GPIO_BSRR_BS6)   // SCL 置高电平 (3.3V)
#define I2C_SCL_LOW()           (I2C_GPIO_PORT->BRR  = GPIO_BRR_BR6)    // SCL 置低电平 (0V)

#define I2C_SDA_HIGH()          (I2C_GPIO_PORT->BSRR = GPIO_BSRR_BS7)   // SDA 释放/置高电平 (3.3V)
#define I2C_SDA_LOW()           (I2C_GPIO_PORT->BRR  = GPIO_BRR_BR7)    // SDA 拉低电平 (0V)

#define I2C_SDA_READ()          ((I2C_GPIO_PORT->IDR & GPIO_IDR_IDR7) != 0) // 读取 SDA 输入电平 (1:高, 0:低)

/* 应答标志与设备地址常量 ----------------------------------------------------*/
#define I2C_ACK                 0                                  // 成功应答 (低电平 0)
#define I2C_NACK                1                                  // 非应答 (高电平 1)

#define OLED_I2C_ADDR_8BIT      0x78                               // 0.96寸 OLED (SSD1306) 默认 8位写地址

/* 函数声明 ------------------------------------------------------------------*/

/**
  * @brief 微秒级软件延时函数 (针对 72MHz 主频优化)
  * @param us 延时微秒数
  */
void Delay_us(uint32_t us);

/**
  * @brief 初始化软件 I2C 使用的 GPIO 引脚 (PB6: SCL, PB7: SDA 配置为开漏输出)
  */
void I2C_SW_Init(void);

/**
  * @brief 产生 I2C 起始条件 (Start Condition)
  * @note  SCL 高电平时，SDA 产生下降沿
  */
void I2C_SW_Start(void);

/**
  * @brief 产生 I2C 停止条件 (Stop Condition)
  * @note  SCL 高电平时，SDA 产生上升沿
  */
void I2C_SW_Stop(void);

/**
  * @brief 等待从机产生应答信号 (Wait ACK)
  * @retval 0: 接收到 ACK, 1: 接收到 NACK (超时/无应答)
  */
uint8_t I2C_SW_WaitAck(void);

/**
  * @brief 主机发送应答或非应答信号 (Send ACK / NACK)
  * @param ack 0: 发送 ACK, 1: 发送 NACK
  */
void I2C_SW_SendAck(uint8_t ack);

/**
  * @brief 通过 I2C 总线发送单字节数据 (MSB 在前)
  * @param data 要发送的 8 位字节
  */
void I2C_SW_WriteByte(uint8_t data);

/**
  * @brief 从 I2C 总线接收单字节数据 (MSB 在前)
  * @param ack 接收完成后要回复的应答 (0: ACK, 1: NACK)
  * @retval 读取到的 8 位字节数据
  */
uint8_t I2C_SW_ReadByte(uint8_t ack);

/**
  * @brief 向指定 I2C 从机设备的指定寄存器写入一个字节
  * @param dev_addr 从机 7 位或 8 位设备地址 (如 0x78)
  * @param reg_addr 寄存器/命令地址 (如 0x00 命令, 0x40 数据)
  * @param data 写入的数据字节
  * @retval 0: 成功, 1: 失败 (无应答)
  */
uint8_t I2C_SW_WriteReg(uint8_t dev_addr, uint8_t reg_addr, uint8_t data);

/**
  * @brief 从指定 I2C 从机设备的指定寄存器读取一个字节
  * @param dev_addr 从机设备地址
  * @param reg_addr 寄存器地址
  * @param pdata 接收读取数据的指针
  * @retval 0: 成功, 1: 失败
  */
uint8_t I2C_SW_ReadReg(uint8_t dev_addr, uint8_t reg_addr, uint8_t *pdata);

/**
  * @brief I2C 总线设备扫描函数 (轮询 0x02~0xFE 地址，自动寻找在线从机)
  * @retval 找到的第一个设备 8 位地址 (若未找到则返回 0)
  */
uint8_t I2C_SW_Scan(void);

#ifdef __cplusplus
}
#endif

#endif /* __I2C_SW_H */

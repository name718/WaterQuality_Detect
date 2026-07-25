/**
  ******************************************************************************
  * @file    oled.h
  * @brief   0.96寸 OLED (SSD1306) 屏幕驱动头文件
  * @note    界面划分为 4 行 16 列（每字符 8x16 像素）
  ******************************************************************************
  */

#ifndef __OLED_H
#define __OLED_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx.h"
#include "i2c_sw.h"

/* OLED I2C 传输控制常量 -----------------------------------------------------*/
#define OLED_I2C_ADDR_78        0x78                // 8位写地址 (SA0 接 GND 时: 写 0x78, 读 0x79)
#define OLED_I2C_ADDR_7A        0x7A                // 8位写地址 (SA0 接 VCC 时: 写 0x7A, 读 0x7B，对应你模块背板丝印)

#define OLED_I2C_ADDR           OLED_I2C_ADDR_7A    // 默认选用丝印标注的 0x7A
#define OLED_CONTROL_CMD        0x00                // 控制字节：指示后续字节为命令
#define OLED_CONTROL_DATA       0x40                // 控制字节：指示后续字节为显存点阵数据

/* 函数声明 ------------------------------------------------------------------*/

/**
  * @brief  向 OLED 写入 1 个命令字节
  * @param  command 待发送指令
  */
void OLED_WriteCommand(uint8_t command);

/**
  * @brief  向 OLED 写入 1 个数据字节（图像点阵）
  * @param  data 待发送数据
  */
void OLED_WriteData(uint8_t data);

/**
  * @brief  设置 OLED 显存光标点阵物理位置
  * @param  Y 页地址 (0 ~ 7)
  * @param  X 列地址 (0 ~ 127)
  */
void OLED_SetCursor(uint8_t Y, uint8_t X);

/**
  * @brief  初始化 OLED 屏幕 (发送 SSD1306 官方初始化命令序列并开屏)
  */
void OLED_Init(void);

/**
  * @brief  OLED 清屏 (所有页写 0x00，熄灭屏幕所有像素)
  */
void OLED_Clear(void);

/**
  * @brief  在指定位置显示 1 个 ASCII 字符 (8x16 点阵)
  * @param  Line 行位置 (1 ~ 4)
  * @param  Column 列位置 (1 ~ 16)
  * @param  Char 要显示的字符
  */
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char);

/**
  * @brief  在指定位置显示字符串
  * @param  Line 起始行位置 (1 ~ 4)
  * @param  Column 起始列位置 (1 ~ 16)
  * @param  String 字符串指针 (以 '\0' 结尾)
  */
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String);

/**
  * @brief  在指定位置显示无符号十进制数字
  * @param  Line 行位置 (1 ~ 4)
  * @param  Column 列位置 (1 ~ 16)
  * @param  Number 要显示的数字 (0 ~ 4294967295)
  * @param  Length 显示数字的位数宽度 (1 ~ 10)
  */
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);

/**
  * @brief  在指定位置显示带符号十进制数字
  * @param  Line 行位置 (1 ~ 4)
  * @param  Column 列位置 (1 ~ 16)
  * @param  Number 带符号数字 (-2147483648 ~ 2147483647)
  * @param  Length 数字宽度 (不含符号位)
  */
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length);

/**
  * @brief  在指定位置显示十六进制数字 (如 0x78)
  * @param  Line 行位置 (1 ~ 4)
  * @param  Column 列位置 (1 ~ 16)
  * @param  Number 要显示的十六进制数值
  * @param  Length 显示宽度 (如 2 表示 0xXX)
  */
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);

#ifdef __cplusplus
}
#endif

#endif /* __OLED_H */

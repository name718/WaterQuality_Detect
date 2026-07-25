/**
  ******************************************************************************
  * @file    oled_font.h
  * @brief   OLED 屏幕 ASCII 字符点阵字模库
  * @note    包含 8x16 像素与 6x8 像素的标准 ASCII 字模数据 (从 ' ' 到 '~')
  ******************************************************************************
  */

#ifndef __OLED_FONT_H
#define __OLED_FONT_H

#include <stdint.h>

/* 8x16 像素 ASCII 点阵字模库 (高 16 像素，宽 8 像素，共 16 字节) ------------*/
extern const uint8_t OLED_F8x16[][16];

/* 6x8 像素 ASCII 点阵字模库 (高 8 像素，宽 6 像素，共 6 字节) --------------*/
extern const uint8_t OLED_F6x8[][6];

#endif /* __OLED_FONT_H */

/**
  ******************************************************************************
  * @file    oled.c
  * @brief   0.96寸 OLED (SSD1306) 屏幕驱动实现文件
  ******************************************************************************
  */

#include "oled.h"
#include "oled_font.h"

static uint8_t s_oled_addr = OLED_I2C_ADDR;

/**
  * @brief  向 OLED 写入 1 个命令字节
  * @param  command 待发送指令
  */
void OLED_WriteCommand(uint8_t command)
{
    I2C_SW_WriteReg(s_oled_addr, OLED_CONTROL_CMD, command);
}

/**
  * @brief  向 OLED 写入 1 个数据字节 (像素点阵)
  * @param  data 待发送显存点阵数据
  */
void OLED_WriteData(uint8_t data)
{
    I2C_SW_WriteReg(s_oled_addr, OLED_CONTROL_DATA, data);
}

/**
  * @brief  设置 OLED 显存光标位置
  * @param  Y 页地址 (0 ~ 7)
  * @param  X 列地址 (0 ~ 127)
  */
void OLED_SetCursor(uint8_t Y, uint8_t X)
{
    OLED_WriteCommand(0xB0 | (Y & 0x07));               // 设置页地址 (0xB0 ~ 0xB7)
    OLED_WriteCommand(0x00 | (X & 0x0F));               // 设置列地址低 4 位
    OLED_WriteCommand(0x10 | ((X & 0xF0) >> 4));        // 设置列地址高 4 位
}

/**
  * @brief  OLED 清屏 (所有页写 0x00，熄灭屏幕所有像素)
  */
void OLED_Clear(void)
{
    uint8_t i, j;
    for (j = 0; j < 8; j++)
    {
        OLED_SetCursor(j, 0);
        for (i = 0; i < 128; i++)
        {
            OLED_WriteData(0x00);
        }
    }
}

/**
  * @brief  初始化 OLED 屏幕 (发送 SSD1306 官方标准的命令序列并开屏)
  */
void OLED_Init(void)
{
    Delay_us(50000); // 上电延时 50ms，待屏幕内部电源泵与供电彻底稳定

    // 根据背板丝印优先匹配 0x7A (对应写 0x7A / 读 0x7B)
    if (I2C_SW_WriteReg(OLED_I2C_ADDR_7A, OLED_CONTROL_CMD, 0xAE) == 0)
    {
        s_oled_addr = OLED_I2C_ADDR_7A;
    }
    else if (I2C_SW_WriteReg(OLED_I2C_ADDR_78, OLED_CONTROL_CMD, 0xAE) == 0)
    {
        s_oled_addr = OLED_I2C_ADDR_78;
    }
    else
    {
        s_oled_addr = OLED_I2C_ADDR_7A; // 默认 0x7A
    }

    OLED_WriteCommand(0xAE); // 关显示 (Display OFF)

    OLED_WriteCommand(0xD5); // 设置显示时钟分频比/振荡器频率
    OLED_WriteCommand(0x80);

    OLED_WriteCommand(0xA8); // 设置多路复用率 (Multiplex Ratio)
    OLED_WriteCommand(0x3F);

    OLED_WriteCommand(0xD3); // 设置显示偏移 (Display Offset)
    OLED_WriteCommand(0x00);

    OLED_WriteCommand(0x40); // 设置显示开始行 (Set Display Start Line)

    OLED_WriteCommand(0x8D); // 开启电荷泵 (Charge Pump)
    OLED_WriteCommand(0x14);

    OLED_WriteCommand(0x20); // 设置内存寻址模式 (页寻址模式 Page Addressing Mode)
    OLED_WriteCommand(0x02);

    OLED_WriteCommand(0xA1); // 段重映射 (Segment Re-map: 左右翻转方向)
    OLED_WriteCommand(0xC8); // 行扫描方向 (COM Scan Direction: 上下翻转方向)

    OLED_WriteCommand(0xDA); // 设置 COM 引脚硬件配置
    OLED_WriteCommand(0x12);

    OLED_WriteCommand(0x81); // 设置对比度控制 (Contrast Control)
    OLED_WriteCommand(0xCF);

    OLED_WriteCommand(0xD9); // 设置预充电周期 (Pre-charge Period)
    OLED_WriteCommand(0xF1);

    OLED_WriteCommand(0xDB); // 设置 VCOMH 脱扣电平
    OLED_WriteCommand(0x30);

    OLED_WriteCommand(0xA4); // 全屏开启 (Resume to RAM content)
    OLED_WriteCommand(0xA6); // 正常显示 (A6: 正常, A7: 反色)

    OLED_WriteCommand(0xAF); // 开启显示 (Display ON)

    OLED_Clear();            // 清屏空显
}

/**
  * @brief  在指定位置显示 1 个 ASCII 字符 (8x16 像素点阵)
  * @param  Line 行位置 (1 ~ 4)
  * @param  Column 列位置 (1 ~ 16)
  * @param  Char 要显示的 ASCII 字符
  */
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char)
{
    uint8_t i;
    // 限制范围
    if (Line < 1) Line = 1;
    if (Line > 4) Line = 4;
    if (Column < 1) Column = 1;
    if (Column > 16) Column = 16;

    // 偏移索引：ASCII 从 0x20 (' ') 开始
    uint8_t char_idx = (uint8_t)Char - ' ';

    // 显示上半部分 (8x8 像素)
    OLED_SetCursor((Line - 1) * 2, (Column - 1) * 8);
    for (i = 0; i < 8; i++)
    {
        OLED_WriteData(OLED_F8x16[char_idx][i]);
    }

    // 显示下半部分 (8x8 像素)
    OLED_SetCursor((Line - 1) * 2 + 1, (Column - 1) * 8);
    for (i = 0; i < 8; i++)
    {
        OLED_WriteData(OLED_F8x16[char_idx][i + 8]);
    }
}

/**
  * @brief  在指定位置显示字符串
  * @param  Line 起始行位置 (1 ~ 4)
  * @param  Column 起始列位置 (1 ~ 16)
  * @param  String 字符串指针
  */
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String)
{
    uint8_t i = 0;
    while (String[i] != '\0')
    {
        OLED_ShowChar(Line, Column + i, String[i]);
        i++;
    }
}

/**
  * @brief  快速计算 10 的 pow 次方
  */
static uint32_t OLED_Pow(uint32_t X, uint32_t Y)
{
    uint32_t Result = 1;
    while (Y--)
    {
        Result *= X;
    }
    return Result;
}

/**
  * @brief  在指定位置显示无符号十进制数字
  * @param  Line 行位置 (1 ~ 4)
  * @param  Column 列位置 (1 ~ 16)
  * @param  Number 要显示的无符号数字
  * @param  Length 显示位数宽度
  */
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
    uint8_t i;
    for (i = 0; i < Length; i++)
    {
        uint8_t single_digit = (Number / OLED_Pow(10, Length - i - 1)) % 10;
        OLED_ShowChar(Line, Column + i, single_digit + '0');
    }
}

/**
  * @brief  在指定位置显示带符号十进制数字
  * @param  Line 行位置 (1 ~ 4)
  * @param  Column 列位置 (1 ~ 16)
  * @param  Number 带符号数字
  * @param  Length 显示数字宽度 (不含符号)
  */
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length)
{
    uint32_t Number1;
    if (Number >= 0)
    {
        OLED_ShowChar(Line, Column, '+');
        Number1 = Number;
    }
    else
    {
        OLED_ShowChar(Line, Column, '-');
        Number1 = -Number;
    }
    OLED_ShowNum(Line, Column + 1, Number1, Length);
}

/**
  * @brief  在指定位置显示十六进制数字
  * @param  Line 行位置 (1 ~ 4)
  * @param  Column 列位置 (1 ~ 16)
  * @param  Number 十六进制数值
  * @param  Length 显示宽度
  */
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
    uint8_t i, single_hex;
    for (i = 0; i < Length; i++)
    {
        single_hex = (Number / OLED_Pow(16, Length - i - 1)) % 16;
        if (single_hex < 10)
        {
            OLED_ShowChar(Line, Column + i, single_hex + '0');
        }
        else
        {
            OLED_ShowChar(Line, Column + i, single_hex - 10 + 'A');
        }
    }
}

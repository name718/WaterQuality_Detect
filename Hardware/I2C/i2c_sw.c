/**
  ******************************************************************************
  * @file    i2c_sw.c
  * @brief   基于 STM32F103 寄存器的软件模拟 I2C 驱动实现文件
  * @note    SCL -> PB6, SDA -> PB7
  ******************************************************************************
  */

#include "i2c_sw.h"

/**
  * @brief  微秒级软件延时函数
  * @param  us 延时微秒数 (针对 72MHz 系统主频优化)
  * @retval None
  */
void Delay_us(uint32_t us)
{
    uint32_t count = us * 12;
    while (count--)
    {
        __NOP();
    }
}

/**
  * @brief  初始化软件 I2C 引脚 (PB6: SCL, PB7: SDA)
  * @note   配置为通用 50MHz 开漏输出 (Open-Drain Output)
  *         开漏模式下，写 1 释放总线为高电平，写 0 拉低总线；同时随时可读取 IDR 输入状态
  * @retval None
  */
void I2C_SW_Init(void)
{
    // 1. 开启 GPIOB 外设时钟
    I2C_RCC_CLK_ENABLE();

    // 2. 配置 PB6 (SCL) 和 PB7 (SDA) 引脚模式
    // 第一步：清零 PB6 和 PB7 的 4 位配置区间 (对应 bit[27:24] 和 bit[31:28])
    GPIOB->CRL &= ~((GPIO_CR_MASK_4BIT << I2C_SCL_PIN_OFFSET) | 
                    (GPIO_CR_MASK_4BIT << I2C_SDA_PIN_OFFSET));

    // 第二步：写入配置值 (0x05: MODE=11 [50MHz输出], CNF=01 [通用开漏输出])
    GPIOB->CRL |=  ((GPIO_CR_OUT_OD_50MHZ << I2C_SCL_PIN_OFFSET) | 
                    (GPIO_CR_OUT_OD_50MHZ << I2C_SDA_PIN_OFFSET));

    // 3. 初始状态总线空闲：SCL 和 SDA 均拉高
    I2C_SCL_HIGH();
    I2C_SDA_HIGH();
}

/**
  * @brief  产生 I2C 起始信号 (Start Condition)
  * @note   时序：SCL 为高电平时，SDA 产生下降沿
  * @retval None
  */
void I2C_SW_Start(void)
{
    I2C_SDA_HIGH();
    I2C_SCL_HIGH();
    Delay_us(4);

    I2C_SDA_LOW();   // SCL 高电平期间拉低 SDA (产生 Start 条件)
    Delay_us(4);

    I2C_SCL_LOW();   // 钳住 SCL，准备开始发送或接收数据
    Delay_us(2);
}

/**
  * @brief  产生 I2C 停止信号 (Stop Condition)
  * @note   时序：SCL 为高电平时，SDA 产生上升沿
  * @retval None
  */
void I2C_SW_Stop(void)
{
    I2C_SDA_LOW();
    I2C_SCL_LOW();
    Delay_us(2);

    I2C_SCL_HIGH();
    Delay_us(4);

    I2C_SDA_HIGH();  // SCL 高电平期间拉高 SDA (产生 Stop 条件)
    Delay_us(4);
}

/**
  * @brief  等待从机产生应答信号 (Wait ACK)
  * @note   主机释放 SDA 变为高电平，然后拉高 SCL，读取从机是否将 SDA 拉低
  * @retval 0: 收到应答 (ACK)
  *         1: 无应答/超时 (NACK)
  */
uint8_t I2C_SW_WaitAck(void)
{
    uint8_t time_out = 0;

    I2C_SDA_HIGH();  // 主机释放 SDA 总线
    Delay_us(2);

    I2C_SCL_HIGH();  // 拉高 SCL，读取 SDA 状态
    Delay_us(2);

    while (I2C_SDA_READ())
    {
        time_out++;
        if (time_out > 250)
        {
            I2C_SW_Stop(); // 从机超过设定时间未响应，终止传输
            return 1;
        }
    }

    I2C_SCL_LOW();   // 结束应答采样，拉低 SCL
    Delay_us(2);
    return 0;        // 成功读取到从机拉低的 ACK 信号
}

/**
  * @brief  主机发送应答/非应答信号 (Send ACK / NACK)
  * @param  ack 0: 发送 ACK (低电平), 1: 发送 NACK (高电平)
  * @retval None
  */
void I2C_SW_SendAck(uint8_t ack)
{
    I2C_SCL_LOW();
    Delay_us(2);

    if (ack == I2C_ACK)
    {
        I2C_SDA_LOW();  // ACK: 拉低 SDA
    }
    else
    {
        I2C_SDA_HIGH(); // NACK: 释放/拉高 SDA
    }
    Delay_us(2);

    I2C_SCL_HIGH();     // 产生一个 SCL 高电平脉冲供从机读取应答
    Delay_us(4);

    I2C_SCL_LOW();      // 结束脉冲
    Delay_us(2);
}

/**
  * @brief  通过 I2C 总线发送 1 字节数据 (MSB 在前)
  * @param  data 要发送的 8 位字节数据
  * @retval None
  */
void I2C_SW_WriteByte(uint8_t data)
{
    uint8_t i;

    for (i = 0; i < 8; i++)
    {
        I2C_SCL_LOW();  // SCL 为低电平时允许改变 SDA 数据
        Delay_us(2);

        if (data & 0x80)
        {
            I2C_SDA_HIGH();
        }
        else
        {
            I2C_SDA_LOW();
        }
        data <<= 1;
        Delay_us(2);

        I2C_SCL_HIGH(); // SCL 保持高电平供从机采样数据
        Delay_us(4);
    }
    I2C_SCL_LOW();      // 完成 8 位发送，拉低 SCL 准备接收 ACK
    Delay_us(2);
}

/**
  * @brief  从 I2C 总线接收 1 字节数据 (MSB 在前)
  * @param  ack 接收完成后主机要发送的应答 (0: ACK, 1: NACK)
  * @retval 读取到的 8 位字节数据
  */
uint8_t I2C_SW_ReadByte(uint8_t ack)
{
    uint8_t i, receive = 0;

    I2C_SDA_HIGH(); // 主机释放 SDA，交由从机驱动电平

    for (i = 0; i < 8; i++)
    {
        I2C_SCL_LOW();
        Delay_us(2);

        I2C_SCL_HIGH(); // SCL 拉高，读取 SDA 电平
        receive <<= 1;

        if (I2C_SDA_READ())
        {
            receive |= 0x01;
        }
        Delay_us(2);
    }

    I2C_SCL_LOW();
    I2C_SW_SendAck(ack); // 发送应答/非应答
    return receive;
}

/**
  * @brief  向从机设备的指定寄存器写入 1 个字节
  * @param  dev_addr 从机设备 8 位地址 (如 0x78)
  * @param  reg_addr 目标寄存器/控制命令字节 (如 0x00 / 0x40)
  * @param  data 待写入数据
  * @retval 0: 成功, 1: 失败 (无应答)
  */
uint8_t I2C_SW_WriteReg(uint8_t dev_addr, uint8_t reg_addr, uint8_t data)
{
    I2C_SW_Start();

    // 1. 发送从机地址 (写模式：最低位为 0)
    I2C_SW_WriteByte(dev_addr & 0xFE);
    if (I2C_SW_WaitAck())
    {
        I2C_SW_Stop();
        return 1;
    }

    // 2. 发送目标寄存器地址
    I2C_SW_WriteByte(reg_addr);
    if (I2C_SW_WaitAck())
    {
        I2C_SW_Stop();
        return 1;
    }

    // 3. 发送数据字节
    I2C_SW_WriteByte(data);
    if (I2C_SW_WaitAck())
    {
        I2C_SW_Stop();
        return 1;
    }

    I2C_SW_Stop();
    return 0; // 成功
}

/**
  * @brief  从从机设备的指定寄存器读取 1 个字节
  * @param  dev_addr 从机设备 8 位地址 (如 0x78)
  * @param  reg_addr 目标寄存器地址
  * @param  pdata 读取数据的存放指针
  * @retval 0: 成功, 1: 失败 (无应答)
  */
uint8_t I2C_SW_ReadReg(uint8_t dev_addr, uint8_t reg_addr, uint8_t *pdata)
{
    I2C_SW_Start();

    // 1. 发送写模式地址定位寄存器
    I2C_SW_WriteByte(dev_addr & 0xFE);
    if (I2C_SW_WaitAck())
    {
        I2C_SW_Stop();
        return 1;
    }

    I2C_SW_WriteByte(reg_addr);
    if (I2C_SW_WaitAck())
    {
        I2C_SW_Stop();
        return 1;
    }

    // 2. 重复起始条件 (Re-Start)，发送读模式地址 (最低位为 1)
    I2C_SW_Start();
    I2C_SW_WriteByte(dev_addr | 0x01);
    if (I2C_SW_WaitAck())
    {
        I2C_SW_Stop();
        return 1;
    }

    // 3. 读取 1 字节并回复 NACK
    *pdata = I2C_SW_ReadByte(I2C_NACK);
    I2C_SW_Stop();
    return 0; // 成功
}

/**
  * @brief  I2C 总线设备扫描例程
  * @note   遍历轮询地址 0x02~0xFE，打印/检测在总线上响应 ACK 的从机地址
  * @retval 找到的第一个响应设备 8 位地址 (如 0x78)，若未找到返回 0
  */
uint8_t I2C_SW_Scan(void)
{
    uint8_t addr;
    uint8_t found_addr = 0;

    for (addr = 0x02; addr < 0xFE; addr += 2)
    {
        I2C_SW_Start();
        I2C_SW_WriteByte(addr);

        if (I2C_SW_WaitAck() == 0)
        {
            found_addr = addr;
            I2C_SW_Stop();
            break; // 找到响应设备
        }
        I2C_SW_Stop();
        Delay_us(100);
    }

    return found_addr;
}

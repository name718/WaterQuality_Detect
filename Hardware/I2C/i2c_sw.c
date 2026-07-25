/**
  ******************************************************************************
  * @file    i2c_sw.c
  * @brief   基于 STM32F103 寄存器的软件模拟 I2C 驱动实现文件
  * @note    SCL -> PB6, SDA -> PB7
  *          针对最小系统板无外部上拉电阻的情况，采用“推挽输出 + 动态方向切换”
  ******************************************************************************
  */

#include "i2c_sw.h"

/**
  * @brief  设置 SDA (PB7) 为 50MHz 推挽输出模式 (主动输出 3.3V/0V)
  */
static inline void SDA_SET_OUTPUT(void)
{
    GPIOB->CRL &= ~(GPIO_CR_MASK_4BIT << I2C_SDA_PIN_OFFSET);
    GPIOB->CRL |=  (GPIO_CR_OUT_PP_50MHZ << I2C_SDA_PIN_OFFSET);
}

/**
  * @brief  设置 SDA (PB7) 为上拉输入模式 (用于接收从机 ACK/数据)
  */
static inline void SDA_SET_INPUT(void)
{
    GPIOB->CRL &= ~(GPIO_CR_MASK_4BIT << I2C_SDA_PIN_OFFSET);
    GPIOB->CRL |=  (0x08UL << I2C_SDA_PIN_OFFSET); // 上拉/下拉输入模式
    GPIOB->ODR |=  GPIO_ODR_ODR7;                  // 使能内部上拉电阻
}

/**
  * @brief  微秒级软件延时函数
  * @param  us 延时微秒数 (针对 72MHz 系统主频优化)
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
  * @note   配置为通用 50MHz 推挽输出，主动提供强上拉驱动 3.3V
  */
void I2C_SW_Init(void)
{
    // 1. 开启 GPIOB 外设时钟
    I2C_RCC_CLK_ENABLE();

    // 2. 配置 PB6 (SCL) 和 PB7 (SDA) 为 50MHz 推挽输出 (0x03)
    // 解决 STM32F103 最小系统板 PB6/PB7 无外部上拉电阻时，开漏输出无法拉高到 3.3V 的问题
    GPIOB->CRL &= ~((GPIO_CR_MASK_4BIT << I2C_SCL_PIN_OFFSET) | 
                    (GPIO_CR_MASK_4BIT << I2C_SDA_PIN_OFFSET));
    GPIOB->CRL |=  ((GPIO_CR_OUT_PP_50MHZ << I2C_SCL_PIN_OFFSET) | 
                    (GPIO_CR_OUT_PP_50MHZ << I2C_SDA_PIN_OFFSET));

    // 3. 初始状态总线空闲：SCL 和 SDA 均拉高
    I2C_SCL_HIGH();
    I2C_SDA_HIGH();
}

/**
  * @brief  产生 I2C 起始信号 (Start Condition)
  * @note   时序：SCL 为高电平时，SDA 产生下降沿
  */
void I2C_SW_Start(void)
{
    SDA_SET_OUTPUT();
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
  */
void I2C_SW_Stop(void)
{
    SDA_SET_OUTPUT();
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
  * @retval 0: 收到应答 (ACK), 1: 无应答/超时 (NACK)
  */
uint8_t I2C_SW_WaitAck(void)
{
    uint8_t time_out = 0;

    SDA_SET_INPUT(); // 动态切换 SDA 为上拉输入模式接收从机应答
    Delay_us(2);

    I2C_SCL_HIGH();  // 拉高 SCL，读取 SDA 状态
    Delay_us(2);

    while (I2C_SDA_READ())
    {
        time_out++;
        if (time_out > 250)
        {
            SDA_SET_OUTPUT();
            I2C_SW_Stop();
            return 1;
        }
    }

    I2C_SCL_LOW();   // 结束应答采样，拉低 SCL
    Delay_us(2);
    SDA_SET_OUTPUT(); // 恢复 SDA 为推挽输出模式
    return 0;
}

/**
  * @brief  主机发送应答/非应答信号 (Send ACK / NACK)
  * @param  ack 0: 发送 ACK (低电平), 1: 发送 NACK (高电平)
  */
void I2C_SW_SendAck(uint8_t ack)
{
    SDA_SET_OUTPUT();
    I2C_SCL_LOW();
    Delay_us(2);

    if (ack == I2C_ACK)
    {
        I2C_SDA_LOW();  // ACK: 拉低 SDA
    }
    else
    {
        I2C_SDA_HIGH(); // NACK: 拉高 SDA
    }
    Delay_us(2);

    I2C_SCL_HIGH();     // 产生 SCL 脉冲供从机读取应答
    Delay_us(4);

    I2C_SCL_LOW();      // 结束脉冲
    Delay_us(2);
}

/**
  * @brief  通过 I2C 总线发送 1 字节数据 (MSB 在前)
  * @param  data 要发送的 8 位字节数据
  */
void I2C_SW_WriteByte(uint8_t data)
{
    uint8_t i;
    SDA_SET_OUTPUT();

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

    SDA_SET_INPUT(); // 切换 SDA 为输入模式接收数据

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
    SDA_SET_OUTPUT();    // 恢复输出模式发送应答
    I2C_SW_SendAck(ack);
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
  * @note   轮询 0x78 和 0x7A 常用 OLED 地址
  * @retval 找到的第一个响应设备 8 位地址 (如 0x78)，若未找到返回 0
  */
uint8_t I2C_SW_Scan(void)
{
    // 优先检测 OLED 最常见的 0x78 和 0x7A 地址
    uint8_t test_addrs[] = {0x78, 0x7A, 0x3C, 0x3D};
    uint8_t i;

    for (i = 0; i < sizeof(test_addrs); i++)
    {
        I2C_SW_Start();
        I2C_SW_WriteByte(test_addrs[i]);

        if (I2C_SW_WaitAck() == 0)
        {
            I2C_SW_Stop();
            return test_addrs[i]; // 找到响应设备
        }
        I2C_SW_Stop();
        Delay_us(100);
    }

    return 0; // 未扫描到设备
}

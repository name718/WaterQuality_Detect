# 软件模拟 I2C 驱动模块设计与实现方案

本模块提供基于 STM32F103C8T6 寄存器操作的**软件模拟 I2C (Bit-Banging I2C) 驱动**。相比硬件 I2C，软件模拟方式不受芯片硬件 Bug 影响，具有防死锁、时序直观、易于调试和移植的优势。

---

## 📁 目录规范与文件结构

按照嵌入式模块化最佳实践，外设驱动独立建在 `Hardware/` 目录下，与芯片底层 `Core/` 解耦：

```text
WaterQuality_Detect/
└── Hardware/
    └── I2C/
        ├── README.md      # 本文档：软件 I2C 驱动设计规范与波形时序图
        ├── i2c_sw.h       # 软件 I2C 头文件 (引脚宏定义、接口函数声明)
        └── i2c_sw.c       # 软件 I2C 源文件 (基础原子时序与字节读写实现)
```

---

## 📌 硬件接口定义

* **SCL (时钟线)**：`PB6`
* **SDA (数据线)**：`PB7`
* **从机设备**：0.96 寸 OLED 显示屏 (SSD1306)
* **默认设备地址**：`0x78` (读写位 0x78 / 0x79) 或 `0x3C` (7位地址)

---

## 📉 I2C 核心协议波形与时序图

### 1. 起始 (START) 与 停止 (STOP) 条件波形图

在 I2C 协议中，所有传输均由 **START** 条件开始，由 **STOP** 条件结束：
- **起始条件 (Start)**：在 `SCL` 处于高电平时，`SDA` 出现一个**下降沿**。
- **停止条件 (Stop)**：在 `SCL` 处于高电平时，`SDA` 出现一个**上升沿**。

```text
       START 条件                        STOP 条件
       
SCL:  ──────────┐                 ┌───────────
                └─────────────────┘
SDA:  ───┐                        ┌───────────
         └────────────────────────┘
        ↑ SCL高电平, SDA下降沿       ↑ SCL高电平, SDA上升沿
```

---

### 2. 数据位采样与切换规则 (Data Bit Rules)

- **数据改变**：在 `SCL` 处于**低电平**期间，`SDA` 允许改变电平状态（准备下一位数据）。
- **数据采样**：在 `SCL` 处于**高电平**期间，`SDA` 必须保持稳定，从机或主机在此期间**读取电平采样**。

```text
SCL:  ______/▔▔▔▔▔▔▔\______/▔▔▔▔▔▔▔\______
SDA:  XXXXXX< DATA 0 >XXXXX< DATA 1 >XXXXX
             ↑ 采样读取        ↑ 采样读取
      ↑ 数据允许改变   ↑ 数据允许改变
```

---

### 3. 单字节传输与应答时序图 (Byte Transmission + ACK)

标准 I2C 按照 **MSB (最高位) 在前**的顺序传输 8 位数据，第 9 个时钟周期用于传输应答位 (ACK/NACK)：
- **ACK (0)**：从机或接收方将 SDA 拉低，表示成功接收。
- **NACK (1)**：SDA 保持高电平，表示未收到或停止接收。

```text
SCL:      ┌─┐   ┌─┐   ┌─┐   ┌─┐   ┌─┐   ┌─┐   ┌─┐   ┌─┐   ┌─┐  
     ─────┘ └───┘ └───┘ └───┘ └───┘ └───┘ └───┘ └───┘ └───┘ └───
SDA:  ──┐ ┌───┐ ┌───┐ ┌───┐ ┌───┐ ┌───┐ ┌───┐ ┌───┐ ┌───┐ ┌───┐ 
      └─┘ D7  └─┴ D6  └─┴ D5  └─┴ D4  └─┴ D3  └─┴ D2  └─┴ D1  └─┴ D0  └─┴ACK└─
     ↑Start (位8)  (位7)  (位6)  (位5)  (位4)  (位3)  (位2)  (位1)  (位9:应答)
```

---

### 4. 完整的寄存器写入帧序列 (Write Register Sequence)

以下为向 OLED (SSD1306) 发送命令或数据时的典型写帧交互流程：

```mermaid
sequenceDiagram
    autonumber
    participant M as 主机 (STM32 PB6/PB7)
    participant S as 从机 (SSD1306 OLED)

    Note over M,S: 1. 触发起始信号
    M->>S: START Condition (SCL=1, SDA 1->0)

    Note over M,S: 2. 发送设备从机地址 + 写标志 (0x78)
    M->>S: Send Slave Address (0x78)
    S-->>M: ACK 应答 (SDA=0)

    Note over M,S: 3. 发送控制字节 (命令 0x00 / 数据 0x40)
    M->>S: Send Control Byte (0x00/0x40)
    S-->>M: ACK 应答 (SDA=0)

    Note over M,S: 4. 发送数据字节 (指令码或像素数据)
    M->>S: Send Data Byte (0xXX)
    S-->>M: ACK 应答 (SDA=0)

    Note over M,S: 5. 触发停止信号
    M->>S: STOP Condition (SCL=1, SDA 0->1)
```

---

## 🛠️ 详细实现步骤与规划

### 步骤 1：GPIO 寄存器底层初始化与控制宏定义
1. **时钟使能**：使能 GPIOB 时钟 (`RCC->APB2ENR |= RCC_APB2ENR_IOPBEN`)。
2. **模式配置**：
   - 将 `PB6` (SCL) 配置为 **推挽输出模式** (Output Push-Pull) 或 **开漏输出** (Open-Drain)。
   - 将 `PB7` (SDA) 配置为 **开漏输出模式** (Output Open-Drain, 推荐，配合外部/内部上拉电阻可同时支持输入输出) 或动态切换 **输入/输出模式**。
3. **原子操作宏**：使用 `GPIOB->BSRR` (置位) 和 `GPIOB->BRR` (复位) 实现高速无锁的引脚电平控制。

### 步骤 2：精准微秒级延时 (Delay_us)
1. 在 72MHz 系统主频下，基于 NOP 指令循环或 SysTick 定时器，提供标准的 `Delay_us()` 微秒级延时。
2. 保证 I2C 时钟频率稳定在 ~100kHz（标准模式）或 ~400kHz（快速模式），符合 I2C 协议规范。

### 步骤 3：I2C 协议原子时序信号实现
编写 6 个核心 I2C 协议原子函数：
1. **`I2C_Start()`**：SCL 为高电平时，SDA 产生下降沿。
2. **`I2C_Stop()`**：SCL 为高电平时，SDA 产生上升沿。
3. **`I2C_WaitAck()`**：发送一个字节后，释放 SDA，产生 SCL 高电平脉冲，读取 SDA 是否为低电平（从机应答）。
4. **`I2C_SendAck(uint8_t ack)`**：主机接收字节后，向从机发送 ACK(0) 或 NACK(1)。
5. **`I2C_WriteByte(uint8_t data)`**：高位在前 (MSB First)，按位发送 8 位数据。
6. **`I2C_ReadByte(uint8_t ack)`**：高位在前 (MSB First)，按位读取 8 位数据并发送应答。

### 步骤 4：构建高级总线传输接口
1. **`I2C_WriteReg(uint8_t dev_addr, uint8_t reg_addr, uint8_t data)`**：向指定 I2C 设备的寄存器写入单字节数据（适合 OLED 命令/数据写入）。
2. **`I2C_WriteBuffer(...)` / `I2C_ReadBuffer(...)`**：连续多字节读写接口。
3. **`I2C_Scan()`**：总线扫描函数，自动检测总线上挂载的从机设备地址并返回是否找到。

### 步骤 5：构建系统接入 (Build System Integration)
将 `Hardware/I2C/i2c_sw.c` 和 `Hardware/I2C/` 包含路径添加到：
- **`Makefile`** 中的 `C_SOURCES` 与 `INCLUDES`
- **`CMakeLists.txt`** 中的 `SOURCES` 与 `include_directories`
- **`compile_commands.json`** 与 **`.clangd`** 配置文件

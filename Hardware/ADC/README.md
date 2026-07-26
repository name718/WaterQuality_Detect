# ADC 底层驱动模块

本模块提供 STM32F103C8T6 的 ADC1 寄存器级驱动，用于采集连接在 `PA0` 上的 pH 模块和连接在 `PA1` 上的 TDS 模块。本层只负责硬件初始化和单次 ADC 转换，不包含滤波、标定或物理量换算。

## 文件结构

```text
Hardware/ADC/
├── README.md   # 模块说明
├── adc.h       # 对外接口声明
└── adc.c       # ADC1 和 PA0 寄存器配置
```

## 硬件配置

- ADC 外设：`ADC1`
- 输入通道：通道 0 和通道 1
- GPIO：pH 使用 `PA0`，TDS 使用 `PA1`
- 分辨率：12 位，原始范围 `0～4095`
- ADC 时钟：`PCLK2 / 6 = 12MHz`
- 采样时间：239.5 个 ADC 周期
- 转换方式：软件触发、单通道、单次阻塞转换

STM32F103 ADC 时钟不能超过 14MHz。系统 `PCLK2` 为 72MHz，因此驱动使用 6 分频得到 12MHz。

## 对外接口

```c
void ADC_PA0_Init(void);
uint16_t ADC_PA0_Read(void);
void ADC_PA1_Init(void);
uint16_t ADC_PA1_Read(void);
```

初始化接口完成对应 GPIO 模拟模式、ADC 时钟、采样时间、校准复位和自校准配置。读取接口在转换前选择对应规则通道，等待 EOC 标志后返回 ADC 原始值，因此 PA0 和 PA1 可以在主循环中交替采集。

## 依赖关系

```text
PH 传感器层
     ↓
ADC 底层驱动
     ↓
STM32 CMSIS 寄存器
```

应用层不应直接调用或操作 `ADC1` 寄存器。采样平均、滤波和物理量计算统一由 `Sensors/PH` 和 `Sensors/TDS` 完成。

## 电气限制

PA0 模拟输入必须位于 `0～VDDA`，当前板卡 VDDA 标称为 3.3V。软件的满量程判断只能报告 ADC 已饱和，不能保护引脚免受过压损坏。

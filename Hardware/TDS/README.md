# TDS 传感器测试模块

本模块负责采集连接到 `PA1` 的 TDS 模块模拟输出，对 ADC 原始数据进行去极值平均和低通滤波，并换算为毫伏值。

## 文件结构

```text
Hardware/TDS/
├── README.md        # 模块说明
├── tds_sensor.h     # 状态和测量结果接口
└── tds_sensor.c     # PA1 采样、滤波与电压换算
```

## 接线

```text
TDS 模块 AO/PO → STM32 PA1
TDS 模块 GND   → STM32 GND
```

PA1 模拟输入范围为 `0～3.3V`。TDS 模块使用 5V 供电不代表模拟输出一定为 5V，但在无法确认输出范围时仍有过压风险。

## 数据处理流程

```text
PA1 连续采样 64 次
        ↓
去掉最大值和最小值
        ↓
其余 62 点取平均
        ↓
1/8 权重一阶低通滤波
        ↓
换算 ADC 原始值和毫伏值
```

## 当前测试范围

当前版本只验证 TDS 模块模拟输出是否正常，不直接显示 ppm。准确的 TDS/ppm 换算还需要：

- 明确 TDS 模块的型号和输出公式；
- 使用已知电导率或 TDS 的标准液标定；
- 获取水温并进行温度补偿，通常以 25℃ 为基准。

在缺少这些信息时直接套用通用三次多项式可能产生明显误差，因此应用页面只显示 ADC、电压和过量程状态。

## 对外接口

```c
void TDS_Sensor_Init(uint32_t adc_reference_mv);
TDS_SensorReading TDS_Sensor_Read(void);
```

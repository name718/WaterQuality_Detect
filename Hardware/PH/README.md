# pH 传感器处理模块

本模块位于 ADC 驱动与应用层之间，负责将 PA0 原始采样转换为稳定的电压和 pH 测量结果。模块不直接操作 STM32 寄存器，也不负责 OLED 显示。

## 文件结构

```text
Hardware/PH/
├── README.md       # 模块说明和标定流程
├── ph_sensor.h     # 配置、状态和测量结果接口
└── ph_sensor.c     # 采样滤波、状态判断及两点标定
```

## 数据处理流程

```text
PA0 单次采样
    ↓ 连续采样 64 次
去除最大值和最小值
    ↓ 其余 62 点平均
1/8 权重一阶低通滤波
    ↓
ADC 原始值换算为毫伏
    ↓
两点标定直线换算为 pH
```

滤波后的结果用于 OLED 显示，能够抑制瞬时毛刺和小幅跳动。滤波不能消除探头尚未稳定造成的缓慢漂移。

## 状态定义

- `PH_SENSOR_OK`：标定参数有效，已计算 pH。
- `PH_SENSOR_CAL_REQUIRED`：两点标定电压尚未填写，只返回 ADC 和毫伏值。
- `PH_SENSOR_OVER_RANGE`：ADC 大于等于 4090，输入已接近 3.3V 满量程。

## 两点标定

应用层提供 `PH_SensorCalibration`：

```c
static const PH_SensorCalibration calibration = {
    .ph1_x100 = 686,
    .voltage1_mv = 0,
    .ph2_x100 = 400,
    .voltage2_mv = 0,
    .adc_reference_mv = 3300U
};
```

标定步骤：

1. 将探头放入 pH 6.86 标准缓冲液，等待读数稳定，记录 OLED 显示的毫伏值。
2. 清洗探头后放入 pH 4.00 标准缓冲液，等待稳定并记录毫伏值。
3. 将两个值分别填入 `voltage1_mv` 和 `voltage2_mv`。
4. 重新编译烧录，状态应从 `CAL REQUIRED` 变为 `CAL: 2-POINT`。

换算采用两点直线插值：

```text
pH = pH1 + (当前电压 - 电压1) × (pH2 - pH1) / (电压2 - 电压1)
```

代码使用放大 100 倍的整数保存 pH，例如 `686` 表示 pH 6.86，避免引入浮点运行库。

## 对外接口

```c
void PH_Sensor_Init(const PH_SensorCalibration *calibration);
PH_SensorReading PH_Sensor_Read(void);
```

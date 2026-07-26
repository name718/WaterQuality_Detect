# 水质检测应用层

本目录保存系统应用流程。应用层负责组合 OLED、软件 I2C 和 pH 传感器模块，不直接配置 ADC 寄存器，也不实现传感器滤波和标定公式。

## 文件结构

```text
Application/
├── README.md                # 应用层说明
├── water_quality_app.h      # 初始化和周期运行接口
└── water_quality_app.c      # OLED 页面、状态显示和心跳控制
```

## 三层依赖

```text
Core/Src/main.c
        ↓
Application/water_quality_app.c
        ↓
Hardware/PH/ph_sensor.c
        ↓
Hardware/ADC/adc.c
        ↓
STM32 CMSIS 寄存器
```

`main.c` 只完成系统时钟初始化，并调用：

```c
WaterQuality_AppInit();

while (1)
{
    WaterQuality_AppRun();
}
```

## OLED 页面

```text
PH: --.--
ADC: 0000
IN : 0000mV
CAL REQUIRED
```

标定完成后第一行显示 pH，第四行显示 `CAL: 2-POINT`。ADC 接近满量程时第四行显示 `OVER RANGE!`。

## 标定配置位置

两点标定参数位于 `water_quality_app.c` 的 `s_ph_calibration`。应用层负责提供配置，pH 模块负责验证和使用配置，从而避免把具体缓冲液数据写入底层驱动。

# 水质检测应用层

本目录保存系统应用流程。应用层负责组合 OLED、软件 I2C、pH 和 TDS 传感器模块，不直接配置 ADC 寄存器，也不实现传感器采样、滤波和标定公式。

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
Sensors/PH 或 Sensors/TDS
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
TDS SENSOR TEST
ADC: 0000
IN : 0000mV
STATUS: OK
```

当前应用页面用于测试 PA1 上的 TDS 模块模拟输出。ADC 接近满量程时第四行显示 `OVER RANGE!`。

## 传感器配置

ADC 参考电压由 `water_quality_app.c` 提供。后续恢复 pH 页面时，两点标定参数也应由应用层提供，具体计算仍由 `Sensors/PH` 完成。

/**
  ******************************************************************************
  * @file    tds_sensor.h
  * @brief   TDS 传感器 PA1 采样与滤波接口
  ******************************************************************************
  */

#ifndef __TDS_SENSOR_H
#define __TDS_SENSOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef enum
{
    TDS_SENSOR_OK = 0,
    TDS_SENSOR_OVER_RANGE
} TDS_SensorStatus;

typedef struct
{
    uint16_t adc_raw;
    uint32_t voltage_mv;
    TDS_SensorStatus status;
} TDS_SensorReading;

/**
 * @brief 初始化 TDS 传感器所使用的 PA1 ADC 通道
 * @param adc_reference_mv ADC 参考电压，当前板卡标称为 3300mV
 */
void TDS_Sensor_Init(uint32_t adc_reference_mv);

/**
 * @brief 完成多次采样、滤波和毫伏换算
 * @retval 本次 TDS 模块模拟输出测量结果
 */
TDS_SensorReading TDS_Sensor_Read(void);

#ifdef __cplusplus
}
#endif

#endif /* __TDS_SENSOR_H */

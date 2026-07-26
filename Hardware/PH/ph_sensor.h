/**
  ******************************************************************************
  * @file    ph_sensor.h
  * @brief   pH 传感器采样、滤波与两点标定接口
  ******************************************************************************
  */

#ifndef __PH_SENSOR_H
#define __PH_SENSOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef enum
{
    PH_SENSOR_OK = 0,            /* 测量正常且标定参数有效 */
    PH_SENSOR_CAL_REQUIRED,      /* 尚未设置有效的两点标定数据 */
    PH_SENSOR_OVER_RANGE         /* ADC 接近满量程，输入可能超过 3.3V */
} PH_SensorStatus;

/* 两点标定参数；pH 数值使用放大 100 倍的整数表示。 */
typedef struct
{
    int32_t ph1_x100;
    int32_t voltage1_mv;
    int32_t ph2_x100;
    int32_t voltage2_mv;
    uint32_t adc_reference_mv;
} PH_SensorCalibration;

/* 单次业务测量结果。 */
typedef struct
{
    uint16_t adc_raw;
    uint32_t voltage_mv;
    int32_t ph_x100;
    PH_SensorStatus status;
} PH_SensorReading;

/**
 * @brief 保存标定参数并初始化底层 ADC
 * @param calibration 两点标定和 ADC 参考电压配置
 */
void PH_Sensor_Init(const PH_SensorCalibration *calibration);

/**
 * @brief 完成多次采样、滤波、电压换算和 pH 计算
 * @retval 本次 pH 传感器测量结果
 */
PH_SensorReading PH_Sensor_Read(void);

#ifdef __cplusplus
}
#endif

#endif /* __PH_SENSOR_H */

/**
  ******************************************************************************
  * @file    ph_sensor.c
  * @brief   pH 传感器数据处理与两点标定实现
  * @note    本层依赖 ADC 驱动，不直接操作 STM32 外设寄存器
  ******************************************************************************
  */

#include "ph_sensor.h"
#include "adc.h"

#define PH_ADC_FULL_SCALE       4095U
#define PH_SAMPLE_COUNT         64U
#define PH_OVER_RANGE_ADC       4090U

static PH_SensorCalibration s_calibration;
static uint32_t s_filtered_adc_x8;

/* 检查两点电压是否已填写且能够形成有效直线。 */
static uint8_t PH_CalibrationIsValid(void)
{
    return (s_calibration.adc_reference_mv > 0U) &&
           (s_calibration.voltage1_mv > 0) &&
           (s_calibration.voltage2_mv > 0) &&
           (s_calibration.voltage1_mv != s_calibration.voltage2_mv);
}

/* 采样 64 次，去掉最大/最小值，再使用 1/8 权重的一阶低通滤波。 */
static uint16_t PH_ReadFilteredADC(void)
{
    uint32_t sum = 0;
    uint16_t minimum = PH_ADC_FULL_SCALE;
    uint16_t maximum = 0;
    uint16_t sample;
    uint16_t average;
    uint8_t i;

    for (i = 0; i < PH_SAMPLE_COUNT; i++)
    {
        sample = ADC_PA0_Read();
        sum += sample;
        if (sample < minimum) minimum = sample;
        if (sample > maximum) maximum = sample;
    }

    average = (uint16_t)((sum - minimum - maximum) / (PH_SAMPLE_COUNT - 2U));

    if (s_filtered_adc_x8 == 0U)
    {
        s_filtered_adc_x8 = (uint32_t)average * 8U;
    }
    else
    {
        s_filtered_adc_x8 = s_filtered_adc_x8 - s_filtered_adc_x8 / 8U + average;
    }

    return (uint16_t)((s_filtered_adc_x8 + 4U) / 8U);
}

/* 使用两点直线插值计算 pH，结果放大 100 倍并限制在 0.00～14.00。 */
static int32_t PH_CalculateX100(uint32_t voltage_mv)
{
    int32_t voltage_span_mv = s_calibration.voltage2_mv - s_calibration.voltage1_mv;
    int32_t ph_x100;

    ph_x100 = s_calibration.ph1_x100 +
              ((int32_t)voltage_mv - s_calibration.voltage1_mv) *
              (s_calibration.ph2_x100 - s_calibration.ph1_x100) /
              voltage_span_mv;

    if (ph_x100 < 0) ph_x100 = 0;
    if (ph_x100 > 1400) ph_x100 = 1400;
    return ph_x100;
}

void PH_Sensor_Init(const PH_SensorCalibration *calibration)
{
    s_calibration = *calibration;
    s_filtered_adc_x8 = 0;
    ADC_PA0_Init();
}

PH_SensorReading PH_Sensor_Read(void)
{
    PH_SensorReading reading;

    reading.adc_raw = PH_ReadFilteredADC();
    reading.voltage_mv = (uint32_t)reading.adc_raw *
                         s_calibration.adc_reference_mv / PH_ADC_FULL_SCALE;
    reading.ph_x100 = 0;

    if (reading.adc_raw >= PH_OVER_RANGE_ADC)
    {
        reading.status = PH_SENSOR_OVER_RANGE;
    }
    else if (!PH_CalibrationIsValid())
    {
        reading.status = PH_SENSOR_CAL_REQUIRED;
    }
    else
    {
        reading.ph_x100 = PH_CalculateX100(reading.voltage_mv);
        reading.status = PH_SENSOR_OK;
    }

    return reading;
}

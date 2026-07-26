/**
  ******************************************************************************
  * @file    tds_sensor.c
  * @brief   TDS 模块模拟输出采样与滤波实现
  * @note    未标定且没有水温时只输出 ADC 和电压，不计算 ppm
  ******************************************************************************
  */

#include "tds_sensor.h"
#include "adc.h"

#define TDS_ADC_FULL_SCALE      4095U
#define TDS_SAMPLE_COUNT        64U
#define TDS_OVER_RANGE_ADC      4090U

static uint32_t s_adc_reference_mv;
static uint32_t s_filtered_adc_x8;

/* 采样 64 次，去掉最大/最小值，再使用 1/8 权重的一阶低通滤波。 */
static uint16_t TDS_ReadFilteredADC(void)
{
    uint32_t sum = 0;
    uint16_t minimum = TDS_ADC_FULL_SCALE;
    uint16_t maximum = 0;
    uint16_t sample;
    uint16_t average;
    uint8_t i;

    for (i = 0; i < TDS_SAMPLE_COUNT; i++)
    {
        sample = ADC_PA1_Read();
        sum += sample;
        if (sample < minimum) minimum = sample;
        if (sample > maximum) maximum = sample;
    }

    average = (uint16_t)((sum - minimum - maximum) / (TDS_SAMPLE_COUNT - 2U));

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

void TDS_Sensor_Init(uint32_t adc_reference_mv)
{
    s_adc_reference_mv = adc_reference_mv;
    s_filtered_adc_x8 = 0;
    ADC_PA1_Init();
}

TDS_SensorReading TDS_Sensor_Read(void)
{
    TDS_SensorReading reading;

    reading.adc_raw = TDS_ReadFilteredADC();
    reading.voltage_mv = (uint32_t)reading.adc_raw *
                         s_adc_reference_mv / TDS_ADC_FULL_SCALE;
    reading.status = (reading.adc_raw >= TDS_OVER_RANGE_ADC) ?
                     TDS_SENSOR_OVER_RANGE : TDS_SENSOR_OK;

    return reading;
}

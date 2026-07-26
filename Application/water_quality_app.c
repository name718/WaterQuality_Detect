#include "water_quality_app.h"

#include "i2c_sw.h"
#include "oled.h"
#include "ph_sensor.h"
#include "stm32f1xx.h"

/* 使用 pH 6.86 和 pH 4.00 标准缓冲液测量后，填写两个稳定电压值。 */
static const PH_SensorCalibration s_ph_calibration = {
    .ph1_x100 = 686,
    .voltage1_mv = 0,
    .ph2_x100 = 400,
    .voltage2_mv = 0,
    .adc_reference_mv = 3300U
};

static void App_ShowPH(int32_t ph_x100)
{
    OLED_ShowString(1, 1, "PH: ");
    OLED_ShowNum(1, 5, (uint32_t)ph_x100 / 100U, 2);
    OLED_ShowChar(1, 7, '.');
    OLED_ShowNum(1, 8, (uint32_t)ph_x100 % 100U, 2);
    OLED_ShowString(1, 10, "       ");
}

void WaterQuality_AppInit(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
    GPIOC->CRH &= ~(0x0FUL << 20);
    GPIOC->CRH |= (0x03UL << 20);

    I2C_SW_Init();
    OLED_Init();
    PH_Sensor_Init(&s_ph_calibration);

    OLED_ShowString(1, 1, "PH: --.--");
    OLED_ShowString(2, 1, "ADC: 0000");
    OLED_ShowString(3, 1, "IN : 0000mV");
    OLED_ShowString(4, 1, "STATUS: START");
}

void WaterQuality_AppRun(void)
{
    PH_SensorReading reading = PH_Sensor_Read();

    OLED_ShowNum(2, 6, reading.adc_raw, 4);
    OLED_ShowNum(3, 6, reading.voltage_mv, 4);

    if (reading.status == PH_SENSOR_OVER_RANGE)
    {
        OLED_ShowString(4, 1, "OVER RANGE!     ");
    }
    else if (reading.status == PH_SENSOR_OK)
    {
        App_ShowPH(reading.ph_x100);
        OLED_ShowString(4, 1, "CAL: 2-POINT    ");
    }
    else
    {
        OLED_ShowString(4, 1, "CAL REQUIRED    ");
    }

    GPIOC->ODR ^= GPIO_ODR_ODR13;
    Delay_us(300000);
}

#include "water_quality_app.h"

#include "i2c_sw.h"
#include "oled.h"
#include "stm32f1xx.h"
#include "tds_sensor.h"

#define APP_ADC_REFERENCE_MV    3300U

void WaterQuality_AppInit(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
    GPIOC->CRH &= ~(0x0FUL << 20);
    GPIOC->CRH |= (0x03UL << 20);

    I2C_SW_Init();
    OLED_Init();
    TDS_Sensor_Init(APP_ADC_REFERENCE_MV);

    OLED_ShowString(1, 1, "TDS SENSOR TEST");
    OLED_ShowString(2, 1, "ADC: 0000");
    OLED_ShowString(3, 1, "IN : 0000mV");
    OLED_ShowString(4, 1, "STATUS: START");
}

void WaterQuality_AppRun(void)
{
    TDS_SensorReading reading = TDS_Sensor_Read();

    OLED_ShowNum(2, 6, reading.adc_raw, 4);
    OLED_ShowNum(3, 6, reading.voltage_mv, 4);

    if (reading.status == TDS_SENSOR_OVER_RANGE)
    {
        OLED_ShowString(4, 1, "OVER RANGE!     ");
    }
    else
    {
        OLED_ShowString(4, 1, "STATUS: OK      ");
    }

    GPIOC->ODR ^= GPIO_ODR_ODR13;
    Delay_us(300000);
}

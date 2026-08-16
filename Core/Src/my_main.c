#include "main.h"
#include "my_main.h"

#include <math.h>

#include "usbd_cdc_if.h"

static int map(int x, int in_min, int in_max, int out_min, int out_max) {
    int result = out_min + (x - in_min) * (out_max - out_min) / (in_max - in_min);
    if (result < out_min) result = out_min;
    if (result > out_max) result = out_max;
    return result;
}

static void float_to_str2(char *buf, float value) {
    int whole = (int) value;
    int frac = (int) ((value - whole) * 100.0f + 0.5f);

    if (frac >= 100) {
        whole++;
        frac = 0;
    }

    sprintf(buf, "%d.%02d", whole, frac);
}

static void usbPrint(const char *message) {
    (void) CDC_Transmit_FS((uint8_t *) message, (uint16_t) strlen(message));
}

static float calculateTempOf10kB3950(
    int rFixed,
    int adc,
    char *adc_voltage_str,
    char *r_thermistor_str,
    char *temperature_K_str,
    char *temperature_C_str
) {
    const float adcVoltage = 3.343f * (float) adc / 4095.0f;
    const float rThermistor = (float) rFixed * (adcVoltage / (3.343f - adcVoltage));
    const float tempK = 1.0f / (1.0f / 298.15f + logf(rThermistor / 10000.0f) / 3950.0f);
    const float tempC = tempK - 273.15f;

    float_to_str2(adc_voltage_str, adcVoltage);
    float_to_str2(r_thermistor_str, rThermistor);
    float_to_str2(temperature_K_str, tempK);
    float_to_str2(temperature_C_str, tempC);
}

void my_main(ADC_HandleTypeDef *hadc1) {
    char buffer[128];
    int rawValue = 0;
    char adc_voltage_str[16];
    char r_thermistor_str[16];
    char temperature_K_str[16];
    char temperature_C_str[16];

    int delay = 1000;

    while (1) {
        HAL_ADC_Start(hadc1);
        if (HAL_ADC_PollForConversion(hadc1, HAL_MAX_DELAY) == HAL_OK) {
            // Read raw value
            rawValue = (int) HAL_ADC_GetValue(hadc1);

            // Calculate temperature and convert to string
            calculateTempOf10kB3950(
                9800,
                rawValue,
                adc_voltage_str,
                r_thermistor_str,
                temperature_K_str,
                temperature_C_str
            );

            snprintf(buffer, sizeof(buffer), "adc: %d, adcV: %s, r_therm: %s, temp_K: %s, temp_C: %s \r\n", rawValue,
                     adc_voltage_str,
                     r_thermistor_str, temperature_K_str, temperature_C_str);

            // Send via USB
            usbPrint(buffer);
        } else {
            usbPrint("Not HAL_OK");
        }

        HAL_Delay(delay);
    }
}

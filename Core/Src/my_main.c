#include "main.h"
#include "my_main.h"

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

void my_main(ADC_HandleTypeDef *hadc1) {
    char buffer[32];
    int rawValue = 0;
    char voltageStr[16];
    int delay = 100;

    while (1) {
        HAL_ADC_Start(hadc1);
        if (HAL_ADC_PollForConversion(hadc1, HAL_MAX_DELAY) == HAL_OK) {
            // Read raw value
            rawValue = (int) HAL_ADC_GetValue(hadc1);

            // Calculate voltage and covert to string
            float_to_str2(voltageStr, 3.3f * (float) rawValue / 4096.0f);

            // Format to buffer
            snprintf(buffer, sizeof(buffer), "Raw = %d, U = %s \n\r", rawValue, voltageStr);

            // Send via USB
            usbPrint(buffer);

            // Update delay depending on the value
            delay = map(rawValue, 700, 3000, 50, 1000);
        }

        HAL_Delay(delay);
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_SET);

        HAL_Delay(delay);
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
    }
}

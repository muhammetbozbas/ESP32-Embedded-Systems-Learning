#include <stdio.h>
#include "esp_adc/adc_oneshot.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void app_main(void)
{
    adc_oneshot_unit_handle_t adc_handle;

    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = ADC_UNIT_1
    };

    adc_oneshot_new_unit(&init_config, &adc_handle);

    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_12,
        .atten = ADC_ATTEN_DB_12
    };

    adc_oneshot_config_channel(
        adc_handle,
        ADC_CHANNEL_6,
        &config
    );

    while (1)
    {
        int adc_value;

        adc_oneshot_read(
            adc_handle,
            ADC_CHANNEL_6,
            &adc_value
        );

        float humidity = (float)adc_value /4095 * 100;
        printf("Humidity: %.2f%%\n", humidity);

        if (humidity<30)
        {
            printf("DRY\n");
        }
        else if (humidity <= 70)
        {
            printf("NORMAL\n");
        }
        else 
        {
            printf("WET\n");
        }

        printf("ADC Value: %d\n", adc_value);

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
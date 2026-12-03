#include <stdio.h>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_adc/adc_oneshot.h"


#define RELAY_PIN GPIO_NUM_23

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
    // Configure the I/O pin for the relay
    gpio_reset_pin(RELAY_PIN);
    gpio_set_direction(RELAY_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(RELAY_PIN, 0);

    int pump_state = 0;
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
            gpio_set_level(RELAY_PIN, 1);
            pump_state = 1;
        }
        else if(humidity < 40)
        {
        }
        else 
        {
            gpio_set_level(RELAY_PIN, 0);
            pump_state = 0;
        }

        // if (pump_state == 1)
        // {
        //     printf("Pump ON\n");
        // }
        // else
        // {
        //     printf("Pump OFF\n");
        // }

        printf("Pump %s\n", pump_state ? "ON" : "OFF");

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

#include <stdio.h>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LED_PIN GPIO_NUM_2
#define BUTTON_PIN GPIO_NUM_4

void app_main(void)
{
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    gpio_set_direction(BUTTON_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(BUTTON_PIN, GPIO_PULLUP_ONLY);

    int key = 1, previous_state = 1;
    while (1)
    {
        int button_state = gpio_get_level(BUTTON_PIN);

        if (previous_state == 1 && button_state == 0)
        {
            vTaskDelay(pdMS_TO_TICKS(50));

            button_state = gpio_get_level(BUTTON_PIN);

            if (button_state == 0)
            {
                key++;

                if (key % 2 == 0)
                {
                    gpio_set_level(LED_PIN, 1);
                }
                else
                {
                    gpio_set_level(LED_PIN, 0);
                }
            }
        }

        previous_state = button_state;

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
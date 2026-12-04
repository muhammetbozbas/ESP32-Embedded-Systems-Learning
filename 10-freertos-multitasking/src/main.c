#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void sensor_task(void *pvParameters)
{
    while (1)
    {
        printf("Sensor Task\n");

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void control_task(void *pvParameters)
{
    while (1)
    {
        printf("Control Task\n");

        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}

void network_task(void *pvParameters)
{
    while (1)
    {
        printf("Network Task\n");

        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

void app_main(void)
{
    xTaskCreate(
        sensor_task,
        "Sensor Task",
        4096,
        NULL,
        1,
        NULL
    );

    xTaskCreate(
        control_task,
        "Control Task",
        4096,
        NULL,
        1,
        NULL
    );

    xTaskCreate(
        network_task,
        "Network Task",
        4096,
        NULL, //parameter
        1,
        NULL  // output for task handle
    );
}
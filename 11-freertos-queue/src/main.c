#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

QueueHandle_t temperature_queue;

void sensor_task(void *pvParameters)
{
    float temperature = 25.0;

    while (1)
    {
        xQueueSend(
            temperature_queue,
            &temperature,
            portMAX_DELAY
        );

        printf("Sent: %.2f C\n", temperature);

        temperature++;

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void control_task(void *pvParameters)
{
    float received_temperature;

    while (1)
    {
        if (xQueueReceive(
            temperature_queue,
            &received_temperature,
            portMAX_DELAY  // it waits the function to receive the data
        ) == pdTRUE)
        {
            printf("Received: %.2f C\n",
                   received_temperature);
        }
    }
}

void app_main(void)
{
    temperature_queue = xQueueCreate(5, sizeof(float)); // [5] [sizeof(float)]

    xTaskCreate(sensor_task, "Sensor", 4096, NULL, 1, NULL);

    xTaskCreate(control_task, "Control", 4096, NULL, 1, NULL);
}
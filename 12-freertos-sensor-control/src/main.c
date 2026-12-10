#include <stdio.h>
#include "driver/gpio.h" 
#include "driver/ledc.h" // servo
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "dht.h"

#define DHT_PIN GPIO_NUM_4
#define SERVO_PIN GPIO_NUM_18

QueueHandle_t temperature_queue;


void set_servo_angle(int angle)
{
    int pulse = 500 + (angle * 1900 / 180);
    int duty = pulse * 16384 / 20000;

    ledc_set_duty(
        LEDC_LOW_SPEED_MODE,
        LEDC_CHANNEL_0,
        duty
    );

    ledc_update_duty(
        LEDC_LOW_SPEED_MODE,
        LEDC_CHANNEL_0
    );

    printf("Angle: %d | Pulse: %d | Duty: %d\n", angle, pulse, duty);
}

void init_servo(void)
{
    ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .timer_num = LEDC_TIMER_0,
        .duty_resolution = LEDC_TIMER_14_BIT,
        .freq_hz = 50,
        .clk_cfg = LEDC_AUTO_CLK    
    };
    ledc_timer_config(&timer);

    ledc_channel_config_t channel = {
        .gpio_num = SERVO_PIN,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0
    };
    ledc_channel_config(&channel);
    set_servo_angle(0);  //first angle of the serve motor
}

void sensor_task(void *pvParameters)
{
    float temperature;
    float humidity;
    while (1)
    {
        esp_err_t result = dht_read_float_data(
            DHT_TYPE_AM2301,
            DHT_PIN,
            &humidity,
            &temperature
        );

        if (result == ESP_OK)
        {
            xQueueSend(temperature_queue, &temperature, portMAX_DELAY);

            printf("Temperature: %.2f C\n", temperature);
            printf("Humidity: %.2f%%\n", humidity);
        }
        else
        {
            printf("Sensor read failed!\n");
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void control_task(void *pvParameters)
{
    float received_temperature;
    int ventilation = 0;
    while (1)
    {
        if (xQueueReceive(temperature_queue, &received_temperature, portMAX_DELAY  // it waits the function to receive the data
        ) == pdTRUE) 
        {
            if (received_temperature <= 27 && ventilation == 1)
            {
                set_servo_angle(0);
                ventilation = 0;
            }
            else if (received_temperature >= 30 && ventilation == 0)
            {
                set_servo_angle(180);
                ventilation = 1;
            }

            if (ventilation == 1)
            {
                printf("Ventilation ON\n");
            }
            else
            {
                printf("Ventilation OFF\n");
            }
        }

    
    }
}

void app_main(void)
{
    init_servo();
    temperature_queue = xQueueCreate(5, sizeof(float));

    xTaskCreate(sensor_task, "sensor_task", 4096, NULL, 1, NULL);

    xTaskCreate(control_task, "control_task", 4096, NULL, 1, NULL);

}
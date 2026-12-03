#include <stdio.h>
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define SERVO_PIN GPIO_NUM_18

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

void app_main(void)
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

    while (1)
    {
        set_servo_angle(0);
        vTaskDelay(pdMS_TO_TICKS(2000));

        set_servo_angle(90);
        vTaskDelay(pdMS_TO_TICKS(2000));

        set_servo_angle(180);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
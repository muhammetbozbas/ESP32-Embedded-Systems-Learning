#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"

QueueHandle_t temperature_queue;

#include "mqtt_client.h"
#define MQTT_BROKER_URI "mqtt://broker.hivemq.com:1883"

esp_mqtt_client_handle_t mqtt_client;

#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASSWORD ""

EventGroupHandle_t wifi_event_group;

#define WIFI_CONNECTED_BIT BIT0

EventGroupHandle_t mqtt_event_group;

#define MQTT_CONNECTED_BIT BIT0

#define WIFI_TEST_OUTAGE_BIT BIT1

void wifi_event_handler(
    void *arg,
    esp_event_base_t event_base,
    int32_t event_id,
    void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_CONNECTED)
    {
        printf("Wi-Fi Connected!\n");
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        xEventGroupClearBits(wifi_event_group, WIFI_CONNECTED_BIT);

        printf("Wi-Fi Disconnected!\n");

        if (!(xEventGroupGetBits(wifi_event_group) &
          WIFI_TEST_OUTAGE_BIT))
        {
            printf("Reconnecting...\n");
            esp_wifi_connect();
        }
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        xEventGroupSetBits(wifi_event_group, WIFI_CONNECTED_BIT);

        printf("IP Address Received!\n");
    }
}

void init_wifi(void)
{
    wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(nvs_flash_init());

    ESP_ERROR_CHECK(esp_netif_init());

    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();

    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASSWORD
        }
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    ESP_ERROR_CHECK(esp_wifi_set_config(
        WIFI_IF_STA, &wifi_config
    ));

    ESP_ERROR_CHECK(esp_event_handler_register(
        WIFI_EVENT,
        ESP_EVENT_ANY_ID,
        wifi_event_handler,
        NULL
    ));

    ESP_ERROR_CHECK(esp_event_handler_register(
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        wifi_event_handler,
        NULL
    ));

    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_ERROR_CHECK(esp_wifi_connect());
}

void mqtt_event_handler(void *arg,
                        esp_event_base_t event_base,
                        int32_t event_id,
                        void *event_data)
{
    if (event_id == MQTT_EVENT_CONNECTED)
    {
        printf("MQTT Connected!\n");
        int sub_id = esp_mqtt_client_subscribe(
            mqtt_client,
            "root/sera/esp32-7f29/command/pump",
            1
        );
        xEventGroupSetBits(
            mqtt_event_group,
            MQTT_CONNECTED_BIT
        );

        printf("Subscribe message ID: %d\n", sub_id);
    }
    else if (event_id == MQTT_EVENT_PUBLISHED)
    {
        printf("MQTT Message Acknowledged!\n");
    }
    else if (event_id == MQTT_EVENT_DATA)
    {
        esp_mqtt_event_handle_t event = event_data;

        printf("Topic: %.*s\n",
            event->topic_len, event->topic);

        printf("Data: %.*s\n",
            event->data_len, event->data);
    }
    else if (event_id == MQTT_EVENT_SUBSCRIBED)
    {
        printf("MQTT Subscription Confirmed!\n");
    }
    else if (event_id == MQTT_EVENT_DISCONNECTED)
    {
        printf("MQTT Disconnected!\n");

        xEventGroupClearBits(
            mqtt_event_group,
            MQTT_CONNECTED_BIT
        );
    }
    else if (event_id == MQTT_EVENT_ERROR)
    {
        printf("MQTT Error!\n");
    }
}

void init_mqtt(void)
{
    esp_mqtt_client_config_t mqtt_config = {
        .broker.address.uri = MQTT_BROKER_URI
    };

    mqtt_client = esp_mqtt_client_init(&mqtt_config);

    if (mqtt_client == NULL)
    {
        printf("MQTT initialization failed!\n");
        return;
    }

    ESP_ERROR_CHECK(esp_mqtt_client_register_event(
        mqtt_client,
        ESP_EVENT_ANY_ID,
        mqtt_event_handler,
        NULL
    ));

    ESP_ERROR_CHECK(esp_mqtt_client_start(mqtt_client));
}

void sensor_task(void *pvParameters)
{
    float temperature = 25.0;

    while (1)
    {
        if (xQueueSend(temperature_queue, &temperature, 0) == pdTRUE)
        {
            printf("Temperature buffered: %.1f C\n", temperature);
        }
        else
        {
            printf("Buffer full! Data lost.\n");
        }

        temperature += 0.5;

        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}

void network_task(void *pvParameters)
{
    float temperature;
    char payload[32];

    while (1)
    {
        // waiting the connection
        xEventGroupWaitBits(
            mqtt_event_group,
            MQTT_CONNECTED_BIT,
            pdFALSE,
            pdTRUE,
            portMAX_DELAY
        );

        if (xQueuePeek(temperature_queue, &temperature, 
                       pdMS_TO_TICKS(1000)) == pdTRUE)
        {
            snprintf(payload, sizeof(payload), "%.1f", temperature);

            int msg_id = esp_mqtt_client_publish(
                mqtt_client,
                "root/sera/esp32-7f29/temperature",
                payload,
                0,
                1,
                0
            );

            if (msg_id >= 0)
            {
                xQueueReceive(temperature_queue, &temperature, 0);

                printf("Temperature sent: %s C\n", payload);
            }
            else
            {
                printf("Publish failed! Data retained.\n");

                vTaskDelay(pdMS_TO_TICKS(1000));
            }
        }
    }
}

void test_task(void *pvParameters)
{
    vTaskDelay(pdMS_TO_TICKS(15000));

    printf("\n--- Wi-Fi Outage Test Started ---\n");

    xEventGroupSetBits(
        wifi_event_group,
        WIFI_TEST_OUTAGE_BIT
    );

    ESP_ERROR_CHECK(esp_wifi_disconnect());

    vTaskDelay(pdMS_TO_TICKS(30000));

    printf("\n--- Wi-Fi Outage Test Finished ---\n");

    xEventGroupClearBits(
        wifi_event_group,
        WIFI_TEST_OUTAGE_BIT
    );

    ESP_ERROR_CHECK(esp_wifi_connect());

    vTaskDelete(NULL);
}

void app_main(void)
{
    mqtt_event_group = xEventGroupCreate();

    if (mqtt_event_group == NULL)
    {
        printf("MQTT event group creation failed!\n");
        return;
    }

    temperature_queue = xQueueCreate(12, sizeof(float));

    if (temperature_queue == NULL)
    {
        printf("Queue creation failed!\n");
        return;
    }

    xTaskCreate(sensor_task, "Sensor", 4096, NULL, 1, NULL);

    init_wifi();

    printf("Waiting for Wi-Fi...\n");

    xEventGroupWaitBits(
        wifi_event_group,
        WIFI_CONNECTED_BIT,
        pdFALSE,
        pdTRUE,
        portMAX_DELAY
    );

    printf("Network is ready!\n");

    init_mqtt();

    xTaskCreate(
        network_task,
        "Network",
        4096,
        NULL,
        1,
        NULL
    );

    xTaskCreate(test_task, "Test", 4096, NULL, 1, NULL);
}
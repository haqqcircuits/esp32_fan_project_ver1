#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

#include "esp_log.h"

#include "app_config.h"
#include "i2c_bus.h"
#include "sensor_bme280.h"
#include "fan_led.h"
#include "oled_display.h"

// ---------------------------------------------------------
// Tags
// ---------------------------------------------------------

#define TAG "SMART_FAN"

// ---------------------------------------------------------
// App Data Types
// ---------------------------------------------------------

typedef struct System_state
{
    float temp_fahrenheit;
    float humidity;
    float pressure_hpa;
    bool fan_on;
    float fan_threshold;
} System_state;

// ---------------------------------------------------------
// Global Objects
// ---------------------------------------------------------

static QueueHandle_t g_sensor_queue = NULL;
static SemaphoreHandle_t g_state_mutex = NULL;

static System_state g_system_state =
{
    .temp_fahrenheit = 0.0f,
    .humidity = 0.0f,
    .pressure_hpa = 0.0f,
    .fan_on = false,
    .fan_threshold = FAN_ON_TEMP_F
};

// ---------------------------------------------------------
// App Objects
// ---------------------------------------------------------

static void init_app_objects(void)
{
    g_sensor_queue = xQueueCreate(4, sizeof(Sensor_reading));
    configASSERT(g_sensor_queue != NULL);

    g_state_mutex = xSemaphoreCreateMutex();
    configASSERT(g_state_mutex != NULL);
}

// ---------------------------------------------------------
// Tasks
// ---------------------------------------------------------

static void temp_read_task(void *pvParameters)
{
    (void)pvParameters;

    TickType_t last_wake_time = xTaskGetTickCount();

    while (true)
    {
        Sensor_reading reading;

        if (sensor_bme280_read(&reading))
        {
            if (xQueueSend(g_sensor_queue, &reading, 0) != pdTRUE)
            {
                ESP_LOGW(TAG, "Sensor queue full, dropping reading");
            }

            ESP_LOGI(TAG,
                     "Sensor: %.1f F, %.1f %%, %.1f hPa",
                     reading.temp_fahrenheit,
                     reading.humidity,
                     reading.pressure_hpa);
        }

        vTaskDelayUntil(&last_wake_time,
                        pdMS_TO_TICKS(SENSOR_TASK_PERIOD_MS));
    }
}

static void control_task(void *pvParameters)
{
    (void)pvParameters;

    Sensor_reading reading;

    while (true)
    {
        if (xQueueReceive(g_sensor_queue, &reading, portMAX_DELAY) == pdTRUE)
        {
            bool fan_should_turn_on = false;

            if (xSemaphoreTake(g_state_mutex, portMAX_DELAY) == pdTRUE)
            {
                fan_should_turn_on = g_system_state.fan_on;

                if (reading.temp_fahrenheit >= FAN_ON_TEMP_F)
                {
                    fan_should_turn_on = true;
                }
                else if (reading.temp_fahrenheit <= FAN_OFF_TEMP_F)
                {
                    fan_should_turn_on = false;
                }

                g_system_state.temp_fahrenheit = reading.temp_fahrenheit;
                g_system_state.humidity = reading.humidity;
                g_system_state.pressure_hpa = reading.pressure_hpa;
                g_system_state.fan_on = fan_should_turn_on;

                xSemaphoreGive(g_state_mutex);

                fan_set(fan_should_turn_on);
                status_led_set(fan_should_turn_on);

                ESP_LOGI(TAG,
                         "Control: temp=%.1f F, fan=%s",
                         reading.temp_fahrenheit,
                         fan_should_turn_on ? "ON" : "OFF");
            }
        }
    }
}

static void display_task(void *pvParameters)
{
    (void)pvParameters;

    TickType_t last_wake_time = xTaskGetTickCount();

    while (true)
    {
        System_state snapshot;

        if (xSemaphoreTake(g_state_mutex, portMAX_DELAY) == pdTRUE)
        {
            snapshot = g_system_state;
            xSemaphoreGive(g_state_mutex);
        }

        oled_display_update(snapshot.temp_fahrenheit,
                            snapshot.fan_on);

        vTaskDelayUntil(&last_wake_time,
                        pdMS_TO_TICKS(DISPLAY_TASK_PERIOD_MS));
    }
}

static void create_app_tasks(void)
{
    xTaskCreate(temp_read_task, "temp_read_task", 4096, NULL, 3, NULL);
    xTaskCreate(control_task, "control_task", 4096, NULL, 2, NULL);
    xTaskCreate(display_task, "display_task", 4096, NULL, 1, NULL);
}

// ---------------------------------------------------------
// app_main
// ---------------------------------------------------------

void app_main(void)
{
    fan_led_init();

    i2c_bus_init();
    sensor_bme280_init();
    oled_display_init();

    init_app_objects();
    create_app_tasks();
}

#include "fan_led.h"
#include "app_config.h"

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_log.h"
#include "esp_err.h"

#define FAN_TAG "FAN_MOTOR"

static void init_fan_pwm(void)
{
    ledc_timer_config_t ledc_timer =
    {
        .speed_mode       = FAN_LEDC_MODE,
        .duty_resolution  = FAN_LEDC_DUTY_RES,
        .timer_num        = FAN_LEDC_TIMER,
        .freq_hz          = FAN_LEDC_FREQUENCY,
        .clk_cfg          = FAN_LEDC_CLK_SRC,
    };

    ESP_ERROR_CHECK(ledc_timer_config(&ledc_timer));

    ledc_channel_config_t ledc_channel =
    {
        .speed_mode = FAN_LEDC_MODE,
        .channel    = FAN_LEDC_CHANNEL,
        .timer_sel  = FAN_LEDC_TIMER,
        .gpio_num   = FAN_GPIO,
        .duty       = FAN_DUTY_OFF,
        .hpoint     = 0,
    };

    ESP_ERROR_CHECK(ledc_channel_config(&ledc_channel));

    ESP_LOGI(FAN_TAG, "Fan PWM initialized on GPIO %d", FAN_GPIO);
}

static void init_status_led(void)
{
    gpio_config_t io_conf =
    {
        .pin_bit_mask = (1ULL << STATUS_LED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&io_conf));
    ESP_ERROR_CHECK(gpio_set_level(STATUS_LED_GPIO, 0));
}

void fan_led_init(void)
{
    init_fan_pwm();
    init_status_led();
}

void fan_set(bool on)
{
    uint32_t duty = on ? FAN_DUTY_50_PERCENT : FAN_DUTY_OFF;

    ESP_ERROR_CHECK(ledc_set_duty(FAN_LEDC_MODE,
                                  FAN_LEDC_CHANNEL,
                                  duty));

    ESP_ERROR_CHECK(ledc_update_duty(FAN_LEDC_MODE,
                                     FAN_LEDC_CHANNEL));

    ESP_LOGI(FAN_TAG,
             "Fan -> %s, duty=%lu",
             on ? "ON" : "OFF",
             (unsigned long)duty);
}

void status_led_set(bool on)
{
    ESP_ERROR_CHECK(gpio_set_level(STATUS_LED_GPIO, on ? 1 : 0));
}

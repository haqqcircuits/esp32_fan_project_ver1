#pragma once

#include "driver/i2c_master.h"
#include "driver/ledc.h"

// ---------------------------------------------------------
// I2C Pins / Bus
// ---------------------------------------------------------

#define I2C_HOST                    I2C_NUM_0
#define I2C_SDA_PIN                 4
#define I2C_SCL_PIN                 5
#define I2C_SPEED_HZ                100000

#define I2C_OLED_ADDR               0x3C
#define BME280_ADDRESS              0x77

// ---------------------------------------------------------
// Fan
// ---------------------------------------------------------

#define FAN_GPIO                    25

#define FAN_LEDC_TIMER              LEDC_TIMER_0
#define FAN_LEDC_MODE               LEDC_LOW_SPEED_MODE
#define FAN_LEDC_CHANNEL            LEDC_CHANNEL_0
#define FAN_LEDC_DUTY_RES           LEDC_TIMER_13_BIT
#define FAN_LEDC_CLK_SRC            LEDC_AUTO_CLK
#define FAN_LEDC_FREQUENCY          4000

#define FAN_DUTY_OFF                0
#define FAN_DUTY_50_PERCENT         4096
#define FAN_DUTY_100_PERCENT        8191

#define FAN_ON_TEMP_F               78.0f
#define FAN_OFF_TEMP_F              75.0f

// ---------------------------------------------------------
// LED
// ---------------------------------------------------------

#define STATUS_LED_GPIO             26

// ---------------------------------------------------------
// OLED
// ---------------------------------------------------------

#define OLED_PIXEL_CLOCK_HZ         (400 * 1000)
#define OLED_H_RES                  128
#define OLED_V_RES                  64
#define OLED_CMD_BITS               8
#define OLED_PARAM_BITS             8
#define OLED_RST_PIN                -1

// ---------------------------------------------------------
// Task Timing
// ---------------------------------------------------------

#define SENSOR_TASK_PERIOD_MS       1000
#define DISPLAY_TASK_PERIOD_MS      1000

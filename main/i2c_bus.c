#include "i2c_bus.h"
#include "app_config.h"

#include "esp_log.h"
#include "esp_err.h"

#define I2C_TAG "I2C_BUS"

static i2c_master_bus_handle_t s_i2c_bus = NULL;

void i2c_bus_init(void)
{
    i2c_master_bus_config_t bus_config =
    {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_HOST,
        .sda_io_num = I2C_SDA_PIN,
        .scl_io_num = I2C_SCL_PIN,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &s_i2c_bus));
    ESP_LOGI(I2C_TAG, "I2C bus initialized");
}

i2c_master_bus_handle_t i2c_bus_get_handle(void)
{
    return s_i2c_bus;
}

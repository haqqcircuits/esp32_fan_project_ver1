#include "sensor_bme280.h"
#include "app_config.h"
#include "i2c_bus.h"

#include <string.h>

#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_rom_sys.h"

#include "bme280.h"

#define BME_TAG "BME280"

static i2c_master_dev_handle_t s_bme280_i2c_dev = NULL;
static struct bme280_dev s_bme280 = {0};

static BME280_INTF_RET_TYPE user_i2c_read(uint8_t reg_addr,
                                           uint8_t *reg_data,
                                           uint32_t len,
                                           void *intf_ptr)
{
    i2c_master_dev_handle_t dev_handle = *(i2c_master_dev_handle_t *)intf_ptr;

    esp_err_t err = i2c_master_transmit_receive(dev_handle,
                                                &reg_addr,
                                                1,
                                                reg_data,
                                                len,
                                                -1);

    if (err != ESP_OK)
    {
        ESP_LOGE(BME_TAG, "I2C read failed: %s", esp_err_to_name(err));
        return BME280_E_COMM_FAIL;
    }

    return BME280_OK;
}

static BME280_INTF_RET_TYPE user_i2c_write(uint8_t reg_addr,
                                            const uint8_t *reg_data,
                                            uint32_t len,
                                            void *intf_ptr)
{
    i2c_master_dev_handle_t dev_handle = *(i2c_master_dev_handle_t *)intf_ptr;

    uint8_t buffer[64];

    if ((len + 1U) > sizeof(buffer))
    {
        ESP_LOGE(BME_TAG, "I2C write buffer too small");
        return BME280_E_COMM_FAIL;
    }

    buffer[0] = reg_addr;
    memcpy(&buffer[1], reg_data, len);

    esp_err_t err = i2c_master_transmit(dev_handle,
                                        buffer,
                                        len + 1U,
                                        -1);

    if (err != ESP_OK)
    {
        ESP_LOGE(BME_TAG, "I2C write failed: %s", esp_err_to_name(err));
        return BME280_E_COMM_FAIL;
    }

    return BME280_OK;
}

static void user_delay_us(uint32_t period, void *intf_ptr)
{
    (void)intf_ptr;
    esp_rom_delay_us(period);
}

void sensor_bme280_init(void)
{
    int8_t rslt;

    i2c_device_config_t bme_i2c_config =
    {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BME280_ADDRESS,
        .scl_speed_hz = I2C_SPEED_HZ,
        .scl_wait_us = 0,
    };

    ESP_ERROR_CHECK(i2c_master_bus_add_device(i2c_bus_get_handle(),
                                              &bme_i2c_config,
                                              &s_bme280_i2c_dev));

    s_bme280.intf = BME280_I2C_INTF;
    s_bme280.read = user_i2c_read;
    s_bme280.write = user_i2c_write;
    s_bme280.delay_us = user_delay_us;
    s_bme280.intf_ptr = &s_bme280_i2c_dev;

    rslt = bme280_init(&s_bme280);
    if (rslt != BME280_OK)
    {
        ESP_LOGE(BME_TAG, "bme280_init failed, rslt = %d", rslt);
        return;
    }

    struct bme280_settings settings = {0};

    settings.osr_h = BME280_OVERSAMPLING_1X;
    settings.osr_p = BME280_OVERSAMPLING_1X;
    settings.osr_t = BME280_OVERSAMPLING_1X;
    settings.filter = BME280_FILTER_COEFF_OFF;
    settings.standby_time = BME280_STANDBY_TIME_1000_MS;

    uint8_t settings_sel = BME280_SEL_OSR_PRESS |
                           BME280_SEL_OSR_TEMP  |
                           BME280_SEL_OSR_HUM   |
                           BME280_SEL_FILTER    |
                           BME280_SEL_STANDBY;

    rslt = bme280_set_sensor_settings(settings_sel, &settings, &s_bme280);
    if (rslt != BME280_OK)
    {
        ESP_LOGE(BME_TAG, "bme280_set_sensor_settings failed, rslt = %d", rslt);
        return;
    }

    rslt = bme280_set_sensor_mode(BME280_POWERMODE_NORMAL, &s_bme280);
    if (rslt != BME280_OK)
    {
        ESP_LOGE(BME_TAG, "bme280_set_sensor_mode failed, rslt = %d", rslt);
        return;
    }

    ESP_LOGI(BME_TAG, "BME280 initialized and configured");
}

bool sensor_bme280_read(Sensor_reading *reading)
{
    if (reading == NULL)
    {
        return false;
    }

    struct bme280_data comp_data;

    int8_t rslt = bme280_get_sensor_data(BME280_ALL,
                                         &comp_data,
                                         &s_bme280);

    if (rslt != BME280_OK)
    {
        ESP_LOGE(BME_TAG, "bme280_get_sensor_data failed, rslt = %d", rslt);
        return false;
    }

    reading->temp_fahrenheit = (comp_data.temperature * 9.0f / 5.0f) + 32.0f;
    reading->humidity = comp_data.humidity;
    reading->pressure_hpa = comp_data.pressure / 100.0f;

    return true;
}

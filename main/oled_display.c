#include "oled_display.h"
#include "app_config.h"
#include "i2c_bus.h"

#include <stdio.h>

#include "esp_log.h"
#include "esp_err.h"
#include "esp_idf_version.h"

#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lvgl_port.h"
#include "lvgl.h"

#define OLED_TAG "OLED_DISPLAY"

static lv_obj_t *s_status_label = NULL;

static esp_lcd_panel_io_handle_t s_io_handle = NULL;
static esp_lcd_panel_handle_t s_panel_handle = NULL;
static lv_display_t *s_display = NULL;

void oled_display_init(void)
{
    esp_lcd_panel_io_i2c_config_t io_config =
    {
        .dev_addr = I2C_OLED_ADDR,
        .scl_speed_hz = OLED_PIXEL_CLOCK_HZ,
        .control_phase_bytes = 1,
        .lcd_cmd_bits = OLED_CMD_BITS,
        .lcd_param_bits = OLED_PARAM_BITS,
        .dc_bit_offset = 6,
    };

    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c(i2c_bus_get_handle(),
                                             &io_config,
                                             &s_io_handle));

    esp_lcd_panel_dev_config_t panel_config =
    {
        .bits_per_pixel = 1,
        .reset_gpio_num = OLED_RST_PIN,
    };

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 3, 0)
    esp_lcd_panel_ssd1306_config_t ssd1306_config =
    {
        .height = OLED_V_RES,
    };
    panel_config.vendor_config = &ssd1306_config;
#endif

    ESP_ERROR_CHECK(esp_lcd_new_panel_ssd1306(s_io_handle,
                                              &panel_config,
                                              &s_panel_handle));

    ESP_ERROR_CHECK(esp_lcd_panel_reset(s_panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(s_panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(s_panel_handle, true));

    const lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    ESP_ERROR_CHECK(lvgl_port_init(&lvgl_cfg));

    const lvgl_port_display_cfg_t disp_cfg =
    {
        .io_handle = s_io_handle,
        .panel_handle = s_panel_handle,
        .buffer_size = OLED_H_RES * OLED_V_RES,
        .double_buffer = true,
        .hres = OLED_H_RES,
        .vres = OLED_V_RES,
        .monochrome = true,
#if LVGL_VERSION_MAJOR >= 9
        .color_format = LV_COLOR_FORMAT_RGB565,
#endif
        .rotation =
        {
            .swap_xy = false,
            .mirror_x = false,
            .mirror_y = false,
        },
        .flags =
        {
#if LVGL_VERSION_MAJOR >= 9
            .swap_bytes = false,
#endif
            .sw_rotate = false,
        },
    };

    s_display = lvgl_port_add_disp(&disp_cfg);

    if (lvgl_port_lock(0))
    {
        lv_obj_t *screen = lv_screen_active();

        s_status_label = lv_label_create(screen);
        lv_label_set_text(s_status_label, "Starting...");
        lv_obj_center(s_status_label);

        lvgl_port_unlock();
    }

    ESP_LOGI(OLED_TAG, "OLED/LVGL initialized");
}

void oled_display_update(float temp_fahrenheit, bool fan_on)
{
    char text[96];

    snprintf(text,
             sizeof(text),
             "Temp: %.1f F\nFan: %s",
             temp_fahrenheit,
             fan_on ? "ON" : "OFF");

    if (lvgl_port_lock(0))
    {
        if (s_status_label != NULL)
        {
            lv_label_set_text(s_status_label, text);
            lv_obj_center(s_status_label);
        }

        lvgl_port_unlock();
    }
}

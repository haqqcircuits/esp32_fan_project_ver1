#pragma once

#include <stdbool.h>

void oled_display_init(void);
void oled_display_update(float temp_fahrenheit, bool fan_on);

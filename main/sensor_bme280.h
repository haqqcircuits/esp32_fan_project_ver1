#pragma once

#include <stdbool.h>

typedef struct Sensor_reading
{
    float temp_fahrenheit;
    float humidity;
    float pressure_hpa;
} Sensor_reading;

void sensor_bme280_init(void);
bool sensor_bme280_read(Sensor_reading *reading);

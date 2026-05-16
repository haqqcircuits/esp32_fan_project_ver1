# ESP32 Smart Fan Controller

## Project Overview

This project is an ESP32-based fan controller built using **ESP-IDF**, **FreeRTOS**, a breadboard prototype, and Kicad to design the PCB. The system reads temperature from a BME280 environmental sensor, displays the current temperature and fan state on an SSD1306 OLED display, and controls a DC fan using PWM through a MOSFET driver circuit. There is also an LED indicator to tell the user if the fan is ON/OFF.

The goal of this project was to practice embedded firmware development, FreeRTOS task organization, I2C communication, PWM motor control, hardware design, and to create a custom PCB using Kicad.

## System Behavior

The ESP32 periodically reads environmental data from the BME280 sensor. The temperature value is used by the control logic to decide whether the fan should turn on or off.

The fan turns on when the measured temperature reaches the upper threshold and turns off when the temperature falls below the lower threshold. This hysteresis prevents the fan from rapidly switching on and off when the temperature is close to the threshold.

The OLED display shows the current temperature and whether the fan is ON or OFF.

## Hardware Used

- ESP32 development board
- BME280 environmental sensor
- SSD1306 128x64 OLED display
- DC fan
- Logic-level N-channel MOSFET
- Flyback diode
- Status LED
- Resistors
- 5 V power input
- Custom PCB designed in KiCad

## Firmware Architecture

The firmware is split into several modules to keep the project organized:

```text
main/
├── main.c
├── app_config.h
├── i2c_bus.c
├── i2c_bus.h
├── fan_led.c
├── fan_led.h
├── oled_display.c
├── oled_display.h
├── sensor_bme280.c
├── sensor_bme280.h
├── bme280.c
├── bme280.h
├── bme280_defs.h
└── CMakeLists.txt
#pragma once

#include "esp_err.h"

/* GPIO / ADC pin assignments */
#define PIR_GPIO        25
#define LDR_ADC_CHANNEL ADC1_CHANNEL_6   /* GPIO34 */
#define BMP280_SDA      21
#define BMP280_SCL      22
#define BMP280_I2C_PORT I2C_NUM_0
#define BMP280_ADDR     0x76

/**
 * Initialize all sensors (GPIO, ADC, I2C / BMP280).
 * Must be called once from app_main before any read function.
 */
esp_err_t sensors_init(void);

/** Return 1 if PIR detects motion, 0 otherwise. */
int sensors_read_pir(void);

/**
 * Return raw ADC value from LDR (0–4095).
 * Lower value = more light (LDR resistance drops with light, voltage divider rises).
 * Caller compares against CONFIG_LUX_THRESHOLD to decide dark/bright.
 */
int sensors_read_ldr(void);

/**
 * Return temperature in degrees Celsius from BMP280.
 * Returns -999.0f on I2C error.
 */
float sensors_read_temperature(void);

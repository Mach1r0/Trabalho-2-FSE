#pragma once

#include "esp_err.h"
#include <stdbool.h>

/**
 * Initialize and connect the MQTT client to the broker defined in
 * CONFIG_MQTT_BROKER_URI.  Must be called after Wi-Fi is connected.
 */
esp_err_t mqtt_hue_init(void);

/**
 * Publish a motion event.
 * @param lux_raw  Raw ADC value from LDR
 * @param temp_c   Temperature in °C
 * @param light_on true if simulated light was turned on
 */
void mqtt_hue_publish_motion(int lux_raw, float temp_c, bool light_on);

/**
 * Publish a security alert event (motion in security mode).
 * @param lux_raw  Raw ADC value from LDR
 * @param temp_c   Temperature in °C
 */
void mqtt_hue_publish_security_alert(int lux_raw, float temp_c);

/**
 * Publish a periodic status heartbeat.
 * @param lux_raw        Raw ADC value from LDR
 * @param temp_c         Temperature in °C
 * @param motion         Current PIR state
 * @param security_mode  Current security mode state
 */
void mqtt_hue_publish_status(int lux_raw, float temp_c, bool motion, bool security_mode);

#pragma once

/* GPIO assignments for RGB LED (common-cathode, active HIGH) */
#define LED_R_GPIO  18
#define LED_G_GPIO  19
#define LED_B_GPIO   5

typedef enum {
    LED_OFF,
    LED_GREEN,      /* standby */
    LED_WHITE,      /* motion + dark → light on */
    LED_BLUE_PULSE, /* motion + bright → registered but no light */
    LED_RED,        /* security alert */
} led_state_t;

/**
 * Initialize LED GPIO pins as outputs (all off).
 */
void led_init(void);

/**
 * Set the desired LED state.
 * LED_BLUE_PULSE is driven by an internal FreeRTOS task that toggles
 * the blue channel at ~5 Hz; all other states are immediate.
 */
void led_set_state(led_state_t state);

/**
 * FreeRTOS task that drives the blue pulse effect.
 * Start it once from app_main:  xTaskCreate(led_pulse_task, ...)
 */
void led_pulse_task(void *arg);

#pragma once

#include <stdbool.h>

#define BUTTON_GPIO 27

/**
 * Initialize button GPIO as input with internal pull-up.
 * Button is active-LOW (pulled to GND when pressed).
 */
void button_init(void);

/**
 * Call periodically (every ~10ms or faster) to detect a debounced press.
 * Returns true exactly once per physical button press.
 */
bool button_was_pressed(void);

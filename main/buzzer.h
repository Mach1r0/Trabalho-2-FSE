#pragma once

#define BUZZER_GPIO 32

/** Initialize buzzer GPIO as output (off). */
void buzzer_init(void);

/** Turn buzzer on. */
void buzzer_on(void);

/** Turn buzzer off. */
void buzzer_off(void);

/**
 * Sound a short alert pattern (3 beeps of 200ms with 100ms gap).
 * Blocks the calling task for ~900ms.
 */
void buzzer_alert(void);

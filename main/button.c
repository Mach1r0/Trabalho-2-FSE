#include "button.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include <stdbool.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "button";

/* Simple software debounce: require N consecutive reads of the same level */
#define DEBOUNCE_TICKS  5    /* × calling period = debounce window */

static int     debounce_count = 0;
static bool    last_stable    = true;   /* true = released (HIGH with pull-up) */
static bool    pending_press  = false;

void button_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&cfg);
    ESP_LOGI(TAG, "Button initialized on GPIO%d (active-LOW).", BUTTON_GPIO);
}

bool button_was_pressed(void)
{
    bool current_raw = (gpio_get_level(BUTTON_GPIO) == 0); /* true = pressed */

    if (current_raw == last_stable) {
        debounce_count = 0;
    } else {
        debounce_count++;
        if (debounce_count >= DEBOUNCE_TICKS) {
            debounce_count = 0;
            bool was_released = last_stable; /* last stable was released */
            last_stable = current_raw;
            if (current_raw && was_released) {
                /* Transition: released → pressed */
                pending_press = true;
            }
        }
    }

    if (pending_press) {
        pending_press = false;
        return true;
    }
    return false;
}

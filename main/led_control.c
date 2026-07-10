#include "led_control.h"

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <stdbool.h>

static const char *TAG = "led";

static volatile led_state_t current_state = LED_OFF;

static void set_rgb(int r, int g, int b)
{
    gpio_set_level(LED_R_GPIO, r);
    gpio_set_level(LED_G_GPIO, g);
    gpio_set_level(LED_B_GPIO, b);
}

void led_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << LED_R_GPIO) | (1ULL << LED_G_GPIO) | (1ULL << LED_B_GPIO),
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&cfg);
    set_rgb(0, 0, 0);
    ESP_LOGI(TAG, "LED initialized.");
}

void led_set_state(led_state_t state)
{
    current_state = state;
    switch (state) {
        case LED_OFF:         set_rgb(0, 0, 0); break;
        case LED_GREEN:       set_rgb(0, 1, 0); break;
        case LED_WHITE:       set_rgb(1, 1, 1); break;
        case LED_RED:         set_rgb(1, 0, 0); break;
        case LED_BLUE_PULSE:  /* handled by led_pulse_task */     break;
        default:              set_rgb(0, 0, 0); break;
    }
}

/* Task: pulses blue channel at ~5 Hz when state == LED_BLUE_PULSE */
void led_pulse_task(void *arg)
{
    bool toggle = false;
    while (1) {
        if (current_state == LED_BLUE_PULSE) {
            toggle = !toggle;
            gpio_set_level(LED_R_GPIO, 0);
            gpio_set_level(LED_G_GPIO, 0);
            gpio_set_level(LED_B_GPIO, toggle ? 1 : 0);
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

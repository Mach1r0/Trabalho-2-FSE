#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"

#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"

#include "sensors.h"
#include "led_control.h"
#include "buzzer.h"
#include "button.h"
#include "mqtt_client_hue.h"

static const char *TAG = "main";

/* ── Wi-Fi ────────────────────────────────────────────────────────────── */
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1
#define WIFI_MAX_RETRIES   10

static EventGroupHandle_t s_wifi_event_group;
static int s_wifi_retry_count = 0;
static volatile bool s_wifi_connected = false;

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        s_wifi_connected = false;
        if (s_wifi_retry_count < WIFI_MAX_RETRIES) {
            esp_wifi_connect();
            s_wifi_retry_count++;
            ESP_LOGW(TAG, "Wi-Fi disconnected. Retry %d/%d…", s_wifi_retry_count, WIFI_MAX_RETRIES);
        } else {
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
            ESP_LOGE(TAG, "Wi-Fi connection failed after %d retries.", WIFI_MAX_RETRIES);
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "Wi-Fi connected, IP: " IPSTR, IP2STR(&event->ip_info.ip));
        s_wifi_retry_count = 0;
        s_wifi_connected = true;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

static bool wifi_init_sta(void)
{
    s_wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                                        &wifi_event_handler, NULL, &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                                        &wifi_event_handler, NULL, &instance_got_ip));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid     = CONFIG_WIFI_SSID,
            .password = CONFIG_WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "Connecting to Wi-Fi SSID: %s …", CONFIG_WIFI_SSID);

    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
                                           WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
                                           pdFALSE, pdFALSE,
                                           pdMS_TO_TICKS(15000));
    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "Wi-Fi connected.");
        return true;
    } else {
        ESP_LOGE(TAG, "Wi-Fi connection failed or timed out. Running without network.");
        return false;
    }
}

/* ── Main sensor/logic task ───────────────────────────────────────────── */
#define LOOP_PERIOD_MS      500
#define LIGHT_TIMEOUT_MS    60000
#define HEARTBEAT_MS        30000

static volatile bool s_security_mode = false;

static void sensor_task(void *arg)
{
    TickType_t last_motion_tick = 0;
    TickType_t last_heartbeat   = 0;
    bool       light_on         = false;

    while (1) {
        TickType_t now = xTaskGetTickCount();

        /* ── 0. Button: toggle security mode ── */
        if (button_was_pressed()) {
            s_security_mode = !s_security_mode;
            ESP_LOGI(TAG, "Security mode: %s", s_security_mode ? "ARMED" : "DISARMED");
        }

        /* ── 1. Read sensors ── */
        int   pir     = sensors_read_pir();
        int   lux_raw = sensors_read_ldr();
        float temp_c  = sensors_read_temperature();
        bool  is_dark = (lux_raw < CONFIG_LUX_THRESHOLD);

        ESP_LOGD(TAG, "PIR=%d LDR=%d dark=%d temp=%.2f°C sec=%d",
                 pir, lux_raw, is_dark, temp_c, s_security_mode);

        /* ── 2. Security alert (highest priority) ── */
        if (s_security_mode && pir) {
            ESP_LOGW(TAG, "SECURITY ALERT: motion detected while armed!");
            led_set_state(LED_RED);
            buzzer_alert();
            mqtt_hue_publish_security_alert(lux_raw, temp_c);
            last_motion_tick = now;
            light_on = false;
            vTaskDelay(pdMS_TO_TICKS(LOOP_PERIOD_MS));
            continue;
        }

        /* ── 3. Normal motion handling ── */
        if (pir) {
            last_motion_tick = now;

            if (is_dark) {
                light_on = true;
                led_set_state(LED_WHITE);
                ESP_LOGI(TAG, "Motion + dark → light ON (LDR=%d, temp=%.2f°C)", lux_raw, temp_c);
                mqtt_hue_publish_motion(lux_raw, temp_c, true);
            } else {
                led_set_state(LED_BLUE_PULSE);
                ESP_LOGI(TAG, "Motion + bright → registered, light stays OFF (LDR=%d)", lux_raw);
                mqtt_hue_publish_motion(lux_raw, temp_c, false);
            }

        } else {
            /* No motion — check 60s timeout */
            if (light_on && ((now - last_motion_tick) * portTICK_PERIOD_MS >= LIGHT_TIMEOUT_MS)) {
                light_on = false;
                led_set_state(LED_GREEN);
                ESP_LOGI(TAG, "No motion for 60s → light OFF (standby).");
            } else if (!light_on) {
                led_set_state(LED_GREEN);
            }
        }

        /* ── 4. Heartbeat ── */
        if ((now - last_heartbeat) * portTICK_PERIOD_MS >= HEARTBEAT_MS) {
            last_heartbeat = now;
            mqtt_hue_publish_status(lux_raw, temp_c, (bool)pir, s_security_mode);
            ESP_LOGI(TAG, "Heartbeat: lux=%d temp=%.2f°C motion=%d sec=%d",
                     lux_raw, temp_c, pir, s_security_mode);
        }

        vTaskDelay(pdMS_TO_TICKS(LOOP_PERIOD_MS));
    }
}

/* ── Entry point ──────────────────────────────────────────────────────── */
void app_main(void)
{
    ESP_LOGI(TAG, "=== Hue Motion Sensor (ESP32) starting ===");

    /* NVS required by Wi-Fi */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    /* Peripheral init */
    led_init();
    buzzer_init();
    button_init();

    esp_err_t sensor_ret = sensors_init();
    if (sensor_ret != ESP_OK) {
        ESP_LOGW(TAG, "One or more sensors failed to initialize (err=%s). Continuing.", esp_err_to_name(sensor_ret));
    }

    /* Wi-Fi + MQTT */
    bool wifi_ok = wifi_init_sta();
    if (wifi_ok) {
        vTaskDelay(pdMS_TO_TICKS(500)); /* brief settle before MQTT */
        mqtt_hue_init();
    } else {
        ESP_LOGW(TAG, "No Wi-Fi. MQTT publishes will be silently skipped.");
    }

    /* LED pulse task (runs always) */
    xTaskCreate(led_pulse_task, "led_pulse", 1024, NULL, 3, NULL);

    /* Main sensor/logic task */
    xTaskCreate(sensor_task, "sensor_task", 4096, NULL, 5, NULL);

    ESP_LOGI(TAG, "All tasks started. Security mode: DISARMED. LUX threshold: %d.", CONFIG_LUX_THRESHOLD);
}

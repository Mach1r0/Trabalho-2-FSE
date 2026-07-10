#include "mqtt_client_hue.h"

#include "mqtt_client.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

static const char *TAG = "mqtt_hue";

#define MQTT_TOPIC  "fse/hue_sensor/events"

static esp_mqtt_client_handle_t s_client = NULL;
static volatile bool s_connected = false;

static void mqtt_event_handler(void *handler_args, esp_event_base_t base,
                               int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = (esp_mqtt_event_handle_t)event_data;
    switch ((esp_mqtt_event_id_t)event_id) {
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG, "MQTT connected to broker.");
            s_connected = true;
            break;
        case MQTT_EVENT_DISCONNECTED:
            ESP_LOGW(TAG, "MQTT disconnected. Will retry.");
            s_connected = false;
            break;
        case MQTT_EVENT_ERROR:
            ESP_LOGE(TAG, "MQTT error.");
            break;
        default:
            break;
    }
}

esp_err_t mqtt_hue_init(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = CONFIG_MQTT_BROKER_URI,
    };
    s_client = esp_mqtt_client_init(&mqtt_cfg);
    if (s_client == NULL) {
        ESP_LOGE(TAG, "Failed to create MQTT client.");
        return ESP_FAIL;
    }
    esp_mqtt_client_register_event(s_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_err_t ret = esp_mqtt_client_start(s_client);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start MQTT client: %s", esp_err_to_name(ret));
    }
    return ret;
}

static void publish(const char *payload)
{
    if (!s_connected || s_client == NULL) {
        ESP_LOGW(TAG, "MQTT not connected. Skipping publish: %s", payload);
        return;
    }
    int msg_id = esp_mqtt_client_publish(s_client, MQTT_TOPIC, payload, 0, 1, 0);
    if (msg_id < 0) {
        ESP_LOGE(TAG, "Publish failed.");
    } else {
        ESP_LOGI(TAG, "Published [%s]: %s", MQTT_TOPIC, payload);
    }
}

void mqtt_hue_publish_motion(int lux_raw, float temp_c, bool light_on)
{
    char buf[256];
    snprintf(buf, sizeof(buf),
             "{\"event\":\"motion\",\"lux_raw\":%d,\"temp_c\":%.2f,\"light_on\":%s}",
             lux_raw, temp_c, light_on ? "true" : "false");
    publish(buf);
}

void mqtt_hue_publish_security_alert(int lux_raw, float temp_c)
{
    char buf[256];
    snprintf(buf, sizeof(buf),
             "{\"event\":\"security_alert\",\"lux_raw\":%d,\"temp_c\":%.2f}",
             lux_raw, temp_c);
    publish(buf);
}

void mqtt_hue_publish_status(int lux_raw, float temp_c, bool motion, bool security_mode)
{
    char buf[256];
    snprintf(buf, sizeof(buf),
             "{\"event\":\"status\",\"lux_raw\":%d,\"temp_c\":%.2f,"
             "\"motion\":%s,\"security_mode\":%s}",
             lux_raw, temp_c,
             motion ? "true" : "false",
             security_mode ? "true" : "false");
    publish(buf);
}

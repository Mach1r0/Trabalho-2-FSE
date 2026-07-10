#include "sensors.h"

#include <string.h>
#include "driver/gpio.h"
#include "driver/adc.h"
#include "driver/i2c.h"
#include "esp_log.h"

static const char *TAG = "sensors";

/* ── BMP280 register map (subset) ─────────────────────────────────────── */
#define BMP280_REG_ID           0xD0
#define BMP280_REG_RESET        0xE0
#define BMP280_REG_CTRL_MEAS    0xF4
#define BMP280_REG_CONFIG       0xF5
#define BMP280_REG_TEMP_MSB     0xFA
#define BMP280_REG_CALIB_START  0x88   /* dig_T1 LSB … dig_T3 MSB → 6 bytes */

/* Calibration coefficients (loaded once at init) */
static uint16_t dig_T1;
static int16_t  dig_T2;
static int16_t  dig_T3;

/* ── I2C helpers ──────────────────────────────────────────────────────── */
static esp_err_t bmp280_read_reg(uint8_t reg, uint8_t *data, size_t len)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (BMP280_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (BMP280_ADDR << 1) | I2C_MASTER_READ, true);
    if (len > 1) {
        i2c_master_read(cmd, data, len - 1, I2C_MASTER_ACK);
    }
    i2c_master_read_byte(cmd, data + len - 1, I2C_MASTER_NACK);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(BMP280_I2C_PORT, cmd, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(cmd);
    return ret;
}

static esp_err_t bmp280_write_reg(uint8_t reg, uint8_t value)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (BMP280_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    i2c_master_write_byte(cmd, value, true);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(BMP280_I2C_PORT, cmd, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(cmd);
    return ret;
}

/* ── Initialization ───────────────────────────────────────────────────── */
esp_err_t sensors_init(void)
{
    /* PIR: input, no pull (external pull-down on most PIR modules) */
    gpio_config_t pir_cfg = {
        .pin_bit_mask = (1ULL << PIR_GPIO),
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&pir_cfg));

    /* LDR: ADC1 ch6 (GPIO34) */
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(LDR_ADC_CHANNEL, ADC_ATTEN_DB_11);

    /* I2C master for BMP280 */
    i2c_config_t i2c_cfg = {
        .mode             = I2C_MODE_MASTER,
        .sda_io_num       = BMP280_SDA,
        .scl_io_num       = BMP280_SCL,
        .sda_pullup_en    = GPIO_PULLUP_ENABLE,
        .scl_pullup_en    = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 400000,
    };
    ESP_ERROR_CHECK(i2c_param_config(BMP280_I2C_PORT, &i2c_cfg));
    ESP_ERROR_CHECK(i2c_driver_install(BMP280_I2C_PORT, I2C_MODE_MASTER, 0, 0, 0));

    /* Verify BMP280 chip ID */
    uint8_t chip_id = 0;
    esp_err_t ret = bmp280_read_reg(BMP280_REG_ID, &chip_id, 1);
    if (ret != ESP_OK || (chip_id != 0x58 && chip_id != 0x60)) {
        ESP_LOGW(TAG, "BMP280 not found (id=0x%02X, err=%s). Temperature will return -999.", chip_id, esp_err_to_name(ret));
        return ESP_ERR_NOT_FOUND;
    }
    ESP_LOGI(TAG, "BMP280 found, chip_id=0x%02X", chip_id);

    /* Soft reset */
    bmp280_write_reg(BMP280_REG_RESET, 0xB6);
    vTaskDelay(pdMS_TO_TICKS(10));

    /* Read calibration data (6 bytes starting at 0x88: T1, T2, T3) */
    uint8_t calib[6];
    ret = bmp280_read_reg(BMP280_REG_CALIB_START, calib, 6);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read BMP280 calibration: %s", esp_err_to_name(ret));
        return ret;
    }
    dig_T1 = (uint16_t)(calib[1] << 8 | calib[0]);
    dig_T2 = (int16_t) (calib[3] << 8 | calib[2]);
    dig_T3 = (int16_t) (calib[5] << 8 | calib[4]);
    ESP_LOGI(TAG, "BMP280 calib: T1=%u T2=%d T3=%d", dig_T1, dig_T2, dig_T3);

    /* ctrl_meas: osrs_t=1 (×1), osrs_p=0 (skip), mode=3 (normal) */
    bmp280_write_reg(BMP280_REG_CTRL_MEAS, 0x27);
    /* config: t_sb=0 (0.5ms), filter=2, spi3w_en=0 */
    bmp280_write_reg(BMP280_REG_CONFIG, 0x08);

    ESP_LOGI(TAG, "All sensors initialized.");
    return ESP_OK;
}

/* ── Sensor reads ─────────────────────────────────────────────────────── */
int sensors_read_pir(void)
{
    return gpio_get_level(PIR_GPIO);
}

int sensors_read_ldr(void)
{
    return adc1_get_raw(LDR_ADC_CHANNEL);
}

float sensors_read_temperature(void)
{
    /* Read 3 bytes from 0xFA: temp_msb, temp_lsb, temp_xlsb */
    uint8_t raw[3] = {0};
    esp_err_t ret = bmp280_read_reg(BMP280_REG_TEMP_MSB, raw, 3);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "BMP280 temp read failed: %s", esp_err_to_name(ret));
        return -999.0f;
    }

    /* Combine into 20-bit raw value */
    int32_t adc_T = ((int32_t)raw[0] << 12) | ((int32_t)raw[1] << 4) | ((int32_t)raw[2] >> 4);

    /* BMP280 compensation formula from datasheet (section 4.2.3) */
    int32_t var1 = ((((adc_T >> 3) - ((int32_t)dig_T1 << 1))) * ((int32_t)dig_T2)) >> 11;
    int32_t var2 = (((((adc_T >> 4) - ((int32_t)dig_T1)) *
                      ((adc_T >> 4) - ((int32_t)dig_T1))) >> 12) *
                    ((int32_t)dig_T3)) >> 14;
    int32_t t_fine = var1 + var2;
    int32_t T = (t_fine * 5 + 128) >> 8;   /* result in 0.01 °C units */

    return (float)T / 100.0f;
}

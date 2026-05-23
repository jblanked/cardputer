#include "i2c_bus.h"

#include "board_config.h"
#include "esp_log.h"

static const char *TAG = "i2c_bus";
static i2c_master_bus_handle_t s_i2c_bus;

esp_err_t i2c_bus_init(void)
{
    if (s_i2c_bus != NULL)
    {
        return ESP_OK;
    }

    i2c_master_bus_config_t cfg = {
        .i2c_port = CARDPUTER_I2C_PORT,
        .sda_io_num = CARDPUTER_I2C_SDA_GPIO,
        .scl_io_num = CARDPUTER_I2C_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    esp_err_t err = i2c_new_master_bus(&cfg, &s_i2c_bus);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "i2c_new_master_bus failed: %s", esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "I2C bus initialized on SDA=%d SCL=%d", CARDPUTER_I2C_SDA_GPIO,
             CARDPUTER_I2C_SCL_GPIO);
    return ESP_OK;
}

i2c_master_bus_handle_t i2c_bus_get_handle(void)
{
    return s_i2c_bus;
}

esp_err_t i2c_bus_add_device(uint8_t address, uint32_t scl_speed_hz,
                             i2c_master_dev_handle_t *out_handle)
{
    if (out_handle == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_i2c_bus == NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = scl_speed_hz,
    };

    // Keep this path synchronous for TCA8418 stability.
    esp_err_t err = i2c_master_bus_add_device(s_i2c_bus, &dev_cfg, out_handle);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to add I2C device 0x%02X: %s", address,
                 esp_err_to_name(err));
    }
    return err;
}

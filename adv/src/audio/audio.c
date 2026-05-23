#include "audio.h"

#include "board_config.h"
#include "driver/i2s_std.h"
#include "esp_check.h"
#include "esp_log.h"
#include "i2c/i2c_bus.h"

static const char *TAG = "audio";

static i2c_master_dev_handle_t s_es8311_dev;
static i2s_chan_handle_t s_i2s_tx;
static i2s_chan_handle_t s_i2s_rx;

static esp_err_t es8311_write(uint8_t reg, uint8_t value)
{
    uint8_t payload[2] = {reg, value};
    return i2c_master_transmit(s_es8311_dev, payload, sizeof(payload), -1);
}

static esp_err_t es8311_basic_init(void)
{
    // Minimal bootstrap to verify I2C control path. Extend this sequence for full codec routing.
    ESP_RETURN_ON_ERROR(es8311_write(0x00, 0x1F), TAG, "codec reset stage 1 failed");
    ESP_RETURN_ON_ERROR(es8311_write(0x00, 0x00), TAG, "codec reset stage 2 failed");
    return ESP_OK;
}

esp_err_t audio_init(void)
{
    if (s_i2s_tx != NULL && s_i2s_rx != NULL)
    {
        return ESP_OK;
    }

    ESP_RETURN_ON_ERROR(i2c_bus_init(), TAG, "i2c bus init failed");
    ESP_RETURN_ON_ERROR(
        i2c_bus_add_device(CARDPUTER_AUDIO_I2C_ADDR, CARDPUTER_I2C_FREQ_HZ, &s_es8311_dev),
        TAG, "failed to add es8311 i2c device");
    ESP_RETURN_ON_ERROR(es8311_basic_init(), TAG, "es8311 init failed");

    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    ESP_RETURN_ON_ERROR(i2s_new_channel(&chan_cfg, &s_i2s_tx, &s_i2s_rx), TAG,
                        "failed to allocate i2s channels");

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000),
        .slot_cfg =
            I2S_STD_MSB_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg =
            {
                .mclk = I2S_GPIO_UNUSED,
                .bclk = CARDPUTER_I2S_BCLK_GPIO,
                .ws = CARDPUTER_I2S_WS_GPIO,
                .dout = CARDPUTER_I2S_DOUT_GPIO,
                .din = CARDPUTER_I2S_DIN_GPIO,
                .invert_flags =
                    {
                        .mclk_inv = false,
                        .bclk_inv = false,
                        .ws_inv = false,
                    },
            },
    };

    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(s_i2s_tx, &std_cfg), TAG,
                        "failed to init i2s tx");
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(s_i2s_rx, &std_cfg), TAG,
                        "failed to init i2s rx");
    ESP_RETURN_ON_ERROR(i2s_channel_enable(s_i2s_tx), TAG, "failed to enable i2s tx");
    ESP_RETURN_ON_ERROR(i2s_channel_enable(s_i2s_rx), TAG, "failed to enable i2s rx");

    ESP_LOGI(TAG, "Audio interface initialized");
    return ESP_OK;
}

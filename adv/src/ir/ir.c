#include "ir.h"

#include "board_config.h"
#include "driver/rmt_tx.h"
#include "esp_check.h"
#include "esp_log.h"

static const char *TAG = "ir";

static rmt_channel_handle_t s_tx_chan;
static rmt_encoder_handle_t s_copy_encoder;

esp_err_t ir_init(void)
{
    if (s_tx_chan != NULL)
    {
        return ESP_OK;
    }

    rmt_tx_channel_config_t tx_cfg = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .gpio_num = CARDPUTER_IR_TX_GPIO,
        .mem_block_symbols = 64,
        .resolution_hz = 1000000,
        .trans_queue_depth = 4,
    };
    ESP_RETURN_ON_ERROR(rmt_new_tx_channel(&tx_cfg, &s_tx_chan), TAG,
                        "failed to create rmt tx channel");

    rmt_copy_encoder_config_t enc_cfg = {};
    ESP_RETURN_ON_ERROR(rmt_new_copy_encoder(&enc_cfg, &s_copy_encoder), TAG,
                        "failed to create rmt encoder");

    ESP_RETURN_ON_ERROR(rmt_enable(s_tx_chan), TAG, "failed to enable rmt tx channel");
    ESP_LOGI(TAG, "IR transmitter initialized");
    return ESP_OK;
}

esp_err_t ir_send_nec_mark(uint32_t mark_us, uint32_t space_us)
{
    if (s_tx_chan == NULL || s_copy_encoder == NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }

    rmt_symbol_word_t symbol = {
        .level0 = 1,
        .duration0 = mark_us,
        .level1 = 0,
        .duration1 = space_us,
    };

    rmt_transmit_config_t tx_cfg = {
        .loop_count = 0,
        .flags.eot_level = 0,
        .flags.queue_nonblocking = false,
    };

    ESP_RETURN_ON_ERROR(
        rmt_transmit(s_tx_chan, s_copy_encoder, &symbol, sizeof(symbol), &tx_cfg), TAG,
        "rmt transmit failed");
    ESP_RETURN_ON_ERROR(rmt_tx_wait_all_done(s_tx_chan, 100), TAG,
                        "rmt wait all done failed");
    return ESP_OK;
}

#include "keyboard.h"

#include "board_config.h"
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_log.h"
#include "i2c/i2c_bus.h"

static const char *TAG = "keyboard";

static i2c_master_dev_handle_t s_tca_dev;

enum
{
    REG_CFG = 0x01,
    REG_INT_STAT = 0x02,
    REG_KEY_LCK_EC = 0x03,
    REG_KEY_EVENT_A = 0x04,
    REG_KP_GPIO1 = 0x1D,
    REG_KP_GPIO2 = 0x1E,
    REG_KP_GPIO3 = 0x1F,
    REG_GPI_EM1 = 0x20,
    REG_GPI_EM2 = 0x21,
    REG_GPI_EM3 = 0x22,
};

static esp_err_t tca_write(uint8_t reg, uint8_t value)
{
    uint8_t payload[2] = {reg, value};
    return i2c_master_transmit(s_tca_dev, payload, sizeof(payload), -1);
}

static esp_err_t tca_read(uint8_t reg, uint8_t *value)
{
    return i2c_master_transmit_receive(s_tca_dev, &reg, 1, value, 1, -1);
}

static char map_keycode_to_ascii(uint8_t keycode)
{
    // Minimal baseline map; extend this with a full Cardputer layout table.
    switch (keycode)
    {
    case 41:
        return ' ';
    case 55:
        return '\n';
    default:
        break;
    }

    if (keycode >= 1 && keycode <= 26)
    {
        return (char)('a' + (keycode - 1));
    }
    if (keycode >= 27 && keycode <= 36)
    {
        return (char)('0' + (keycode - 27));
    }
    return 0;
}

static esp_err_t keyboard_clear_interrupt(void)
{
    uint8_t int_status = 0;
    ESP_RETURN_ON_ERROR(tca_read(REG_INT_STAT, &int_status), TAG,
                        "failed to read int status");
    ESP_RETURN_ON_ERROR(tca_write(REG_INT_STAT, int_status), TAG,
                        "failed to clear int status");
    return ESP_OK;
}

esp_err_t keyboard_init(void)
{
    if (s_tca_dev != NULL)
    {
        return ESP_OK;
    }

    ESP_RETURN_ON_ERROR(i2c_bus_init(), TAG, "i2c bus init failed");
    ESP_RETURN_ON_ERROR(i2c_bus_add_device(CARDPUTER_KEYBOARD_I2C_ADDR,
                                           CARDPUTER_I2C_FREQ_HZ, &s_tca_dev),
                        TAG, "failed to add keyboard device");

    gpio_config_t int_cfg = {
        .pin_bit_mask = 1ULL << CARDPUTER_KEYBOARD_INT_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&int_cfg), TAG, "keyboard int gpio config failed");

    // TI datasheet row/column matrix setup for 7x8 keypad mode.
    ESP_RETURN_ON_ERROR(tca_write(REG_KP_GPIO1, 0x7F), TAG, "KP_GPIO1 write failed");
    ESP_RETURN_ON_ERROR(tca_write(REG_KP_GPIO2, 0xFF), TAG, "KP_GPIO2 write failed");
    ESP_RETURN_ON_ERROR(tca_write(REG_KP_GPIO3, 0x00), TAG, "KP_GPIO3 write failed");
    ESP_RETURN_ON_ERROR(tca_write(REG_GPI_EM1, 0x00), TAG, "GPI_EM1 write failed");
    ESP_RETURN_ON_ERROR(tca_write(REG_GPI_EM2, 0x00), TAG, "GPI_EM2 write failed");
    ESP_RETURN_ON_ERROR(tca_write(REG_GPI_EM3, 0x00), TAG, "GPI_EM3 write failed");
    ESP_RETURN_ON_ERROR(tca_write(REG_CFG, 0x01), TAG, "CFG write failed");

    ESP_RETURN_ON_ERROR(keyboard_clear_interrupt(), TAG, "keyboard int clear failed");
    ESP_LOGI(TAG, "Keyboard initialized");
    return ESP_OK;
}

bool keyboard_irq_asserted(void)
{
    return gpio_get_level(CARDPUTER_KEYBOARD_INT_GPIO) == 0;
}

esp_err_t keyboard_read_event(keyboard_event_t *out_event, bool *has_event)
{
    if (out_event == NULL || has_event == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_tca_dev == NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t key_event_count = 0;
    ESP_RETURN_ON_ERROR(tca_read(REG_KEY_LCK_EC, &key_event_count), TAG,
                        "failed to read key event count");

    if ((key_event_count & 0x0F) == 0)
    {
        *has_event = false;
        return ESP_OK;
    }

    uint8_t event_byte = 0;
    ESP_RETURN_ON_ERROR(tca_read(REG_KEY_EVENT_A, &event_byte), TAG,
                        "failed to read key event");

    out_event->pressed = (event_byte & 0x80) != 0;
    out_event->keycode = (event_byte & 0x7F);
    out_event->ascii = map_keycode_to_ascii(out_event->keycode);
    *has_event = true;

    ESP_RETURN_ON_ERROR(keyboard_clear_interrupt(), TAG, "keyboard int clear failed");
    return ESP_OK;
}

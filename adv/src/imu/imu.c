#include "imu.h"

#include "board_config.h"
#include "esp_check.h"
#include "esp_log.h"
#include "i2c/i2c_bus.h"

static const char *TAG = "imu";

static i2c_master_dev_handle_t s_imu_dev;
static uint8_t s_imu_addr;

static esp_err_t imu_read_reg(uint8_t reg, uint8_t *value)
{
    return i2c_master_transmit_receive(s_imu_dev, &reg, 1, value, 1, -1);
}

esp_err_t imu_init(void)
{
    if (s_imu_dev != NULL)
    {
        return ESP_OK;
    }

    ESP_RETURN_ON_ERROR(i2c_bus_init(), TAG, "i2c bus init failed");

    const uint8_t candidates[2] = {
        CARDPUTER_IMU_I2C_ADDR_PRIMARY,
        CARDPUTER_IMU_I2C_ADDR_ALT,
    };

    for (size_t i = 0; i < 2; ++i)
    {
        i2c_master_dev_handle_t dev = NULL;
        if (i2c_bus_add_device(candidates[i], CARDPUTER_I2C_FREQ_HZ, &dev) != ESP_OK)
        {
            continue;
        }

        uint8_t chip_id = 0;
        if (i2c_master_transmit_receive(dev, (uint8_t[]){0x00}, 1, &chip_id, 1, -1) == ESP_OK &&
            chip_id == 0x24)
        {
            s_imu_dev = dev;
            s_imu_addr = candidates[i];
            ESP_LOGI(TAG, "BMI270 found at 0x%02X", s_imu_addr);
            return ESP_OK;
        }

        i2c_master_bus_rm_device(dev);
    }

    ESP_LOGW(TAG, "BMI270 not detected at 0x68/0x69");
    return ESP_ERR_NOT_FOUND;
}

esp_err_t imu_read_sample(imu_sample_t *sample)
{
    if (sample == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_imu_dev == NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }

    // Placeholder until Bosch BMI270 SensorAPI integration is added.
    sample->ax = 0.0f;
    sample->ay = 0.0f;
    sample->az = 0.0f;
    sample->gx = 0.0f;
    sample->gy = 0.0f;
    sample->gz = 0.0f;
    sample->valid = true;

    uint8_t status = 0;
    esp_err_t err = imu_read_reg(0x03, &status);
    if (err != ESP_OK)
    {
        return err;
    }
    return ESP_OK;
}

#pragma once

#include "driver/i2c_master.h"
#include "esp_err.h"
#include <stdint.h>

esp_err_t i2c_bus_init(void);
i2c_master_bus_handle_t i2c_bus_get_handle(void);
esp_err_t i2c_bus_add_device(uint8_t address, uint32_t scl_speed_hz,
                             i2c_master_dev_handle_t *out_handle);

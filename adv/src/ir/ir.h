#pragma once

#include "esp_err.h"
#include <stdint.h>

esp_err_t ir_init(void);
esp_err_t ir_send_nec_mark(uint32_t mark_us, uint32_t space_us);

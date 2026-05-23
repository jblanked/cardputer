#pragma once

#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    bool pressed;
    uint8_t keycode;
    char ascii;
} keyboard_event_t;

esp_err_t keyboard_init(void);
bool keyboard_irq_asserted(void);
esp_err_t keyboard_read_event(keyboard_event_t *out_event, bool *has_event);

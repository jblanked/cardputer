#pragma once

#include "esp_err.h"
#include <stdbool.h>

typedef struct
{
    float ax;
    float ay;
    float az;
    float gx;
    float gy;
    float gz;
    bool valid;
} imu_sample_t;

esp_err_t imu_init(void);
esp_err_t imu_read_sample(imu_sample_t *sample);

#pragma once
#include "esp_err.h"
#include "driver/gpio.h"

esp_err_t mic2_i2c_init(gpio_num_t sda, gpio_num_t scl, uint8_t addr_7bit);
esp_err_t mic2_set_gain(uint8_t wiper_0_63);


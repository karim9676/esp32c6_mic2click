#pragma once
#include "esp_err.h"
#include "driver/gpio.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_continuous.h"
#include <stddef.h>
#include <stdint.h>

esp_err_t mic2_adc_start(gpio_num_t mic_gpio, adc_unit_t unit, adc_channel_t ch,
                         int sample_rate_hz, int frame_ms);

// Blocks until a frame (~MIC2_FRAME_MS) collected, writes 16-bit PCM
int mic2_adc_read_frame(int16_t *pcm_out, size_t max_samples, int *got_samples);


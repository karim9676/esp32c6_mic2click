#include "mic2_adc.h"

#include "esp_adc/adc_continuous.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_log.h"
#include <string.h>
#include "esp_check.h" 
#include <math.h>

static const char *TAG = "mic2_adc";

typedef struct {
    adc_continuous_handle_t handle;
    size_t frame_bytes;
    float baseline;
} mic2_adc_ctx_t;

static mic2_adc_ctx_t s_ctx;

esp_err_t mic2_adc_start(gpio_num_t mic_gpio, adc_unit_t unit, adc_channel_t ch,
                         int sample_rate_hz, int frame_ms)
{
    memset(&s_ctx, 0, sizeof(s_ctx));
    s_ctx.baseline = 2048.0f;

    adc_continuous_handle_t handle;
    adc_continuous_handle_cfg_t handle_cfg = {
        .max_store_buf_size = 4096,
        .conv_frame_size = 1024, // DMA frame read size in bytes
    };
    ESP_RETURN_ON_ERROR(adc_continuous_new_handle(&handle_cfg, &handle), TAG, "new_handle");

    adc_continuous_config_t dig_cfg = {0};
    adc_digi_pattern_config_t pattern = {
        .atten = ADC_ATTEN_DB_12,   // ~0-3.3V
        .channel = ch,
        .unit = unit,
        .bit_width = ADC_BITWIDTH_12,
    };

    dig_cfg.sample_freq_hz = sample_rate_hz;
    dig_cfg.conv_mode = ADC_CONV_SINGLE_UNIT_1; // use unit 1 (fits ESP32-C6 defaults)
    dig_cfg.format = ADC_DIGI_OUTPUT_FORMAT_TYPE2; // returns adc_digi_output_data_t
    dig_cfg.pattern_num = 1;
    dig_cfg.adc_pattern = &pattern;

    ESP_RETURN_ON_ERROR(adc_continuous_config(handle, &dig_cfg), TAG, "cfg");
    ESP_RETURN_ON_ERROR(adc_continuous_start(handle), TAG, "start");

    s_ctx.handle = handle;
    s_ctx.frame_bytes = (sample_rate_hz * frame_ms / 1000) * sizeof(int16_t);
    if (s_ctx.frame_bytes > 8192) s_ctx.frame_bytes = 8192; // guard
    ESP_LOGI(TAG, "ADC started: %d Hz, frame %d ms, chunk %u bytes",
             sample_rate_hz, frame_ms, (unsigned)s_ctx.frame_bytes);
    return ESP_OK;
}

int mic2_adc_read_frame(int16_t *pcm_out, size_t max_samples, int *got_samples)
{
    if (!s_ctx.handle) return -1;

    // Accumulate bytes until we have ~frame_bytes
    uint8_t temp[1024];
    size_t need = s_ctx.frame_bytes;
    size_t have = 0;

    while (have < need) {
        uint32_t timeout_ms = 20;
        uint32_t ret = 0;
        esp_err_t err = adc_continuous_read(s_ctx.handle, temp, sizeof(temp), &ret, timeout_ms);
        if (err == ESP_ERR_TIMEOUT) continue;
        if (err != ESP_OK) return -2;

        // Parse TYPE2 format → 12-bit sample right aligned in .type2.data
        const adc_digi_output_data_t *p = (const adc_digi_output_data_t *)temp;
        size_t words = ret / sizeof(adc_digi_output_data_t);
        for (size_t i = 0; i < words; ++i) {
            uint16_t raw12 = p[i].type2.data; // 0..4095
            float v = (float)raw12;
            // slow baseline (DC bias) tracker
            s_ctx.baseline += 0.002f * (v - s_ctx.baseline);
            float ac = v - s_ctx.baseline;

            // scale to int16
            int32_t s = (int32_t)(ac * 8.0f); // light gain to use full range; tune as needed
            if (s > 32767) s = 32767; else if (s < -32768) s = -32768;

            if (*got_samples < (int)max_samples) {
                pcm_out[*got_samples] = (int16_t)s;
                (*got_samples)++;
            }
            have += sizeof(int16_t);
            if (have >= need) break;
        }
    }
    return 0;
}


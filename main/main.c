#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_check.h" 
#include "esp_log.h"
#include "esp_system.h"
#include "sdkconfig.h"
#include "mic2_i2c.h"
#include "mic2_adc.h"
#include "wifi.h"
#include "net_sender.h"

static const char *TAG = "main";

#define STR2(x) #x
#define STR(x)  STR2(x)

static void audio_task(void *arg)
{
    // Settings from Kconfig
    const char *SERVER_IP   = CONFIG_MIC2_SERVER_IP;
    const uint16_t SERVER_PORT = CONFIG_MIC2_SERVER_PORT;
    const int SR_HZ         = CONFIG_MIC2_SAMPLE_RATE;
    const int FRAME_MS      = CONFIG_MIC2_FRAME_MS;

    // I2C init + gain
    mic2_i2c_init(CONFIG_MIC2_I2C_SDA, CONFIG_MIC2_I2C_SCL, CONFIG_MIC2_I2C_ADDR);
    mic2_set_gain(CONFIG_MIC2_GAIN_STEP);

    // Map ADC channel:
    // Please ensure CONFIG_MIC2_ADC_GPIO/CHANNEL match your board’s ADC1 mapping.
    // (Use esp-idf docs/pinout to pick the right channel)
    ESP_ERROR_CHECK(mic2_adc_start(
        CONFIG_MIC2_ADC_GPIO,
        CONFIG_MIC2_ADC_UNIT == 1 ? ADC_UNIT_1 : ADC_UNIT_2,
        (adc_channel_t)CONFIG_MIC2_ADC_CHANNEL,
        SR_HZ, FRAME_MS));

    // Connect TCP
    int sock = -1;
    while (sock < 0) {
        sock = net_connect(SERVER_IP, SERVER_PORT);
        if (sock < 0) { vTaskDelay(pdMS_TO_TICKS(1000)); }
    }

    // Send simple header (raw PCM 16-bit LE, mono)
    struct {
        char magic[4]; // "PCM!"
        uint32_t sample_rate;
        uint16_t sample_bits;
        uint16_t channels;
        uint32_t frame_ms;
    } __attribute__((packed)) hdr = {{'P','C','M','!'}, (uint32_t)SR_HZ, 16, 1, (uint32_t)FRAME_MS};
    net_send_all(sock, &hdr, sizeof(hdr));

    const size_t SAMPLES_PER_FRAME = (SR_HZ * FRAME_MS) / 1000;
    int16_t *pcm = heap_caps_malloc(SAMPLES_PER_FRAME * sizeof(int16_t), MALLOC_CAP_8BIT);
    if (!pcm) { ESP_LOGE(TAG, "no mem"); vTaskDelete(NULL); }

    while (1) {
        int got = 0;
        int rc = mic2_adc_read_frame(pcm, SAMPLES_PER_FRAME, &got);
        if (rc != 0 || got <= 0) continue;

        if (net_send_all(sock, pcm, got * sizeof(int16_t)) < 0) {
            ESP_LOGW(TAG, "socket broken, reconnecting...");
            //close(sock);
            sock = -1;
            while (sock < 0) {
                sock = net_connect(SERVER_IP, SERVER_PORT);
                if (sock < 0) vTaskDelay(pdMS_TO_TICKS(1000));
            }
            // resend header after reconnect
            net_send_all(sock, &hdr, sizeof(hdr));
        }
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "Mic2 + ADC/DMA + TCP (ESP32-C6)");

    // Wi-Fi
    wifi_init_sta(CONFIG_MIC2_WIFI_SSID, CONFIG_MIC2_WIFI_PASS);

    // Spawn audio task
    xTaskCreatePinnedToCore(audio_task, "audio_task", 6144, NULL, 5, NULL, 0);
}


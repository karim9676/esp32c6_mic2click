#include "mic2_i2c.h"
#include "driver/i2c_master.h"
#include "esp_log.h"

static const char *TAG = "mic2_i2c";

static i2c_master_bus_handle_t s_bus = NULL;
static i2c_master_dev_handle_t s_dev = NULL;

esp_err_t mic2_i2c_init(gpio_num_t sda, gpio_num_t scl, uint8_t addr_7bit)
{
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = 0,
        .sda_io_num = sda,
        .scl_io_num = scl,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .flags.enable_internal_pullup = true,
    };
    i2c_new_master_bus(&bus_cfg, &s_bus);//, TAG, "bus");

    i2c_device_config_t dev_cfg = {
        .device_address = addr_7bit,
        .scl_speed_hz = 400000,
    };
    i2c_master_bus_add_device(s_bus, &dev_cfg, &s_dev);//, TAG, "dev");
    return ESP_OK;
}

esp_err_t mic2_set_gain(uint8_t wiper_0_63)
{
    if (!s_dev) return ESP_ERR_INVALID_STATE;
    uint8_t data = (uint8_t)(wiper_0_63 & 0x3F);
    esp_err_t err = i2c_master_transmit(s_dev, &data, 1, 1000);
    if (err == ESP_OK) ESP_LOGI(TAG, "AD5171 wiper=%u", data);
    return err;
}


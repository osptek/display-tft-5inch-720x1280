/*
 * CHSC5432 capacitive touch bring-up (I2C, shares no pins with the panel).
 */

#include "hw_init.h"

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_lcd_touch_chsc5432.h"
#include "esp_log.h"

static const char *TAG = "hw_touch";

#define TOUCH_I2C_SPEED_HZ 100000
#define TOUCH_I2C_SDA_GPIO 7
#define TOUCH_I2C_SCL_GPIO 8

/* CHSC5432 reports native panel coordinates (720x1280 portrait). ESP-GSP's
 * esp_lcd integration maps these physical samples into the logical render
 * orientation with the display target rotation, so this BSP passes them
 * through unchanged. Only board-level mounting corrections (mirror/swap
 * relative to the panel scan direction) belong in the touch configuration. */

esp_err_t hw_touch_init(esp_lcd_touch_handle_t *out_touch)
{
    ESP_RETURN_ON_FALSE(out_touch != NULL, ESP_ERR_INVALID_ARG, TAG,
                        "touch handle output required");
    ESP_LOGI(TAG, "Initializing touch controller (CHSC5432)");

    i2c_master_bus_handle_t bus;
    const i2c_master_bus_config_t bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .sda_io_num = TOUCH_I2C_SDA_GPIO,
        .scl_io_num = TOUCH_I2C_SCL_GPIO,
        .i2c_port = I2C_NUM_0,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus_config, &bus), TAG, "I2C bus");

    esp_lcd_panel_io_i2c_config_t io_config =
        ESP_LCD_TOUCH_IO_I2C_CHSC5432_CONFIG();
    io_config.scl_speed_hz = TOUCH_I2C_SPEED_HZ;
    esp_lcd_panel_io_handle_t io;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(bus, &io_config, &io),
                        TAG, "touch io");

    const esp_lcd_touch_config_t touch_config = {
        .x_max = HW_LCD_H_RES,
        .y_max = HW_LCD_V_RES,
        .rst_gpio_num = GPIO_NUM_NC,
        .int_gpio_num = GPIO_NUM_NC,
        .levels = {
            .reset = 0,
            .interrupt = 0,
        },
        .flags = {
            .swap_xy = 0,
            .mirror_x = 0,
            .mirror_y = 0,
        },
    };
    esp_err_t ret = esp_lcd_touch_new_i2c_chsc5432(io, &touch_config,
                    out_touch);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "CHSC5432 not responding; running without touch");
        esp_lcd_panel_io_del(io);
        return ESP_ERR_NOT_FOUND;
    }
    return ESP_OK;
}

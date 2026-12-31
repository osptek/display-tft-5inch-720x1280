/*
 * ESP-GSP application for the JD9365 720x1280 MIPI-DSI panel with CHSC5432
 * touch, running the ATELIER coffee machine scenario (scenes/coffee.json).
 *
 * The scene is authored for a 1280x720 landscape layout, which the presenter
 * produces by rotating the native 720x1280 portrait panel by 90 or 270
 * degrees (menuconfig -> Example HW Init -> Display rotation). This file only
 * initializes the hardware, starts the bundle and hands the generated typed
 * API to coffee_ui.c, the same controller the upstream esp-gsp coffee_machine
 * example uses.
 */

#include "esp_gsp_esp_lcd.h"
#include "esp_log.h"
#include "hw_init.h"

#include "bundle_gsp.h"
#include "coffee_ui.h"

static const char *TAG = "coffee";

static coffee_ui_t s_coffee;
static bool s_touch_present;

static void initialize_controller(esp_gsp_handle_t ui, void *ctx)
{
    esp_gsp_err_t err = coffee_ui_init(ui, &s_coffee);
    *(esp_gsp_err_t *)ctx = err;
    if (err == ESP_GSP_OK && !s_touch_present) {
        /* No touch input: tour Collection, Explore, Recipe and Preparation so
         * the appliance UI still demonstrates every page. */
        coffee_ui_set_showcase(&s_coffee, true);
    }
}

void app_main(void)
{
    esp_display_present_target_config_t display;
    ESP_ERROR_CHECK(hw_lcd_init(&display));

    esp_lcd_touch_handle_t touch = NULL;
    s_touch_present = hw_touch_init(&touch) == ESP_OK;
    if (!s_touch_present) {
        touch = NULL;   /* run without touch, the showcase tour takes over */
    }

    esp_gsp_config_t config = gsp_bundle_config();
    esp_gsp_esp_lcd_config_t panel = ESP_GSP_ESP_LCD_CONFIG_INIT();
    panel.display = display;
    panel.touch = touch;

    esp_gsp_handle_t ui;
    esp_gsp_err_t initialized = ESP_GSP_FAIL;
    ESP_ERROR_CHECK(esp_gsp_esp_lcd_start_prepared(&config, &panel,
                        initialize_controller, &initialized, &ui));
    ESP_ERROR_CHECK(initialized);
    ESP_LOGI(TAG, "ATELIER coffee: %dx%d logical (%d deg), RGB565, touch=%s",
             HW_LCD_LOGICAL_W, HW_LCD_LOGICAL_H, HW_DISPLAY_ROTATION_DEG,
             touch ? "yes" : "no");
}

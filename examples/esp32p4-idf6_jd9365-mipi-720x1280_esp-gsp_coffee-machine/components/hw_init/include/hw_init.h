/*
 * ESP32-P4 bring-up for the JD9365 720x1280 MIPI-DSI panel with CHSC5432
 * capacitive touch.
 */

#pragma once

#include "esp_err.h"
#include "esp_display_present_config.h"
#include "esp_lcd_touch.h"
#include "sdkconfig.h"

/* Panel rotation selected in menuconfig (Example HW Init). The macro
 * expands to esp_display_present_rotation_t enumerators from the
 * display-present target contract. */
#if CONFIG_EXAMPLE_DISPLAY_ROTATION_90
#define HW_DISPLAY_ROTATION ESP_DISPLAY_PRESENT_ROTATE_90
#define HW_DISPLAY_ROTATION_DEG 90
#elif CONFIG_EXAMPLE_DISPLAY_ROTATION_180
#define HW_DISPLAY_ROTATION ESP_DISPLAY_PRESENT_ROTATE_180
#define HW_DISPLAY_ROTATION_DEG 180
#elif CONFIG_EXAMPLE_DISPLAY_ROTATION_270
#define HW_DISPLAY_ROTATION ESP_DISPLAY_PRESENT_ROTATE_270
#define HW_DISPLAY_ROTATION_DEG 270
#else
#define HW_DISPLAY_ROTATION ESP_DISPLAY_PRESENT_ROTATE_0
#define HW_DISPLAY_ROTATION_DEG 0
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* JD9365 MIPI-DSI panel: 720x1280 native portrait, 2 data lanes. */
#define HW_LCD_H_RES       720
#define HW_LCD_V_RES       1280

/* Logical render size after HW_DISPLAY_ROTATION: 90/270 transpose the panel
 * into the 1280x720 landscape layout (scenes/coffee.json). */
#if HW_DISPLAY_ROTATION_DEG == 90 || HW_DISPLAY_ROTATION_DEG == 270
#define HW_LCD_LOGICAL_W   HW_LCD_V_RES
#define HW_LCD_LOGICAL_H   HW_LCD_H_RES
#else
#define HW_LCD_LOGICAL_W   HW_LCD_H_RES
#define HW_LCD_LOGICAL_H   HW_LCD_V_RES
#endif

/**
 * Brings the JD9365 MIPI-DSI panel up (RGB565 input, 3 frame buffers) and
 * returns its present target for esp_gsp_esp_lcd_start*().
 */
esp_err_t hw_lcd_init(
    esp_display_present_target_config_t *out_target_config);

/** MIPI-DPI variant with an explicit panel input depth. RGB565 uses 16 and
 *  RGB888 uses 24; the compiled bundle profile must match. */
esp_err_t hw_lcd_init_mipi(
    esp_display_present_target_config_t *out_target_config,
    uint8_t bits_per_pixel);

/** Release the panel, DPI, DBI, DSI bus and PHY regulator in order.
 *  Stop and detach the presenter first. Partial cleanup can be retried. */
esp_err_t hw_lcd_deinit_mipi(void);

/**
 * Brings the CHSC5432 touch controller up on I2C. Returns ESP_ERR_NOT_FOUND
 * when the controller does not respond (the application runs without touch).
 */
esp_err_t hw_touch_init(esp_lcd_touch_handle_t *out_touch);

#ifdef __cplusplus
}
#endif

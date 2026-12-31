/*
 * ESP-GSP application for the JD9365 720x1280 MIPI-DSI panel with CHSC5432
 * touch. The UI is authored in scenes/main.json and compiled into the
 * firmware by gsp_add_bundle() at build time; this file only initializes
 * the hardware, starts the bundle and drives the generated typed API.
 */

#include <stdio.h>

#include "esp_gsp_esp_lcd.h"
#include "esp_log.h"
#include "hw_init.h"

#include "bundle_gsp.h"

static const char *TAG = "gsp_jd9365";

typedef struct {
    int32_t load;           /* System load percentage shown on the bar. */
    bool power;             /* Toggle state owned by the UI. */
    void *timer;            /* Periodic render-task timer. */
    esp_gsp_err_t last_error;
} app_ui_t;

static app_ui_t s_app;

static esp_gsp_err_t app_ui_apply(esp_gsp_handle_t ui, app_ui_t *s)
{
    char text[48];
    esp_gsp_err_t err;

    snprintf(text, sizeof(text), s->power ? "RUN %d%%" : "IDLE %d%%",
             (int)s->load);
    err = gsp_main_status_set_text(ui, text);
    if (err != ESP_GSP_OK) {
        return err;
    }
    err = gsp_main_load_set_value(ui, s->load);
    if (err != ESP_GSP_OK) {
        return err;
    }
    return gsp_main_power_set_checked(ui, s->power);
}

static void app_ui_tick(esp_gsp_handle_t ui, void *ctx)
{
    app_ui_t *s = ctx;
    if (s->power) {
        s->load = (s->load + 4) % 101;
    }
    s->last_error = app_ui_apply(ui, s);
}

static void app_ui_event(esp_gsp_handle_t ui, const esp_gsp_event_t *event,
                         void *ctx)
{
    app_ui_t *s = ctx;
    if (gsp_main_event_is_power_changed(event)) {
        bool checked = false;
        if (gsp_main_power_get_checked(ui, &checked) == ESP_GSP_OK) {
            s->power = checked;
            s->last_error = app_ui_apply(ui, s);
        }
    }
}

static esp_gsp_err_t app_ui_init(esp_gsp_handle_t ui, app_ui_t *s)
{
    if (!ui || !s) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    s->load = 0;
    s->power = false;
    s->timer = NULL;
    s->last_error = app_ui_apply(ui, s);
    if (s->last_error != ESP_GSP_OK) {
        return s->last_error;
    }
    esp_gsp_err_t err = esp_gsp_on_event(ui, app_ui_event, s);
    if (err != ESP_GSP_OK) {
        return err;
    }
    s->timer = esp_gsp_timer_create(ui, 250, app_ui_tick, s);
    return s->timer ? ESP_GSP_OK : ESP_GSP_ERR_NO_MEM;
}

static void prepare(esp_gsp_handle_t ui, void *ctx)
{
    *(esp_gsp_err_t *)ctx = app_ui_init(ui, &s_app);
}

void app_main(void)
{
    esp_display_present_target_config_t display;
    ESP_ERROR_CHECK(hw_lcd_init(&display));

    esp_lcd_touch_handle_t touch = NULL;
    (void)hw_touch_init(&touch);    /* optional: run without touch */

    esp_gsp_handle_t ui;
    esp_gsp_config_t app_config = gsp_bundle_config();
    esp_gsp_esp_lcd_config_t esp_config = ESP_GSP_ESP_LCD_CONFIG_INIT();
    esp_config.display = display;
    esp_config.touch = touch;
    esp_gsp_err_t initialized = ESP_GSP_FAIL;
    ESP_ERROR_CHECK(esp_gsp_esp_lcd_start_prepared(&app_config, &esp_config,
                    prepare, &initialized, &ui));
    ESP_ERROR_CHECK(initialized);
    ESP_LOGI(TAG, "ESP-GSP UI started (RGB565, %dx%d, touch=%s)",
             HW_LCD_H_RES, HW_LCD_V_RES, touch ? "yes" : "no");
}

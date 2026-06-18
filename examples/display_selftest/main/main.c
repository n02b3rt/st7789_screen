/*
 * st7789_screen self-test example.
 *
 * Brings the panel up with the default (per-chip, Kconfig) pinout and cycles
 * through the built-in test patterns forever. Use it to confirm a freshly
 * wired display works and that every pixel is alive.
 */

#include "st7789_screen/st7789_screen.h"
#include "st7789_screen/st7789_screen_test.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "selftest";

void app_main(void) {
    st7789_config_t cfg = ST7789_DEFAULT_CONFIG();

    /* ---- Override anything that differs from the default pinout/profile ----
     * Defaults come from menuconfig -> "st7789_screen" (ESP32-S3 == DeckUR:
     *   SCLK=17 MOSI=15 CS=18 DC=3 RST=38 BL=21). Either set them there or here:
     *
     *   cfg.pins.sclk = 17;
     *   cfg.pins.dc   = 3;
     *
     * If the geometry looks off, tweak the panel profile:
     *   cfg.y_gap = 20; cfg.invert_color = true; cfg.mirror_x = false; ...
     * Once soldered you can raise the clock:
     *   cfg.pclk_hz = 40 * 1000 * 1000;
     */

    st7789_handle_t screen;
    esp_err_t err = st7789_init(&cfg, &screen);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "st7789_init failed: %s — check the pin map / wiring",
                 esp_err_to_name(err));
        return;
    }

    ESP_LOGI(TAG, "screen up: %dx%d — starting self-test",
             st7789_width(screen), st7789_height(screen));

    /* Brief splash, then loop the patterns. */
    st7789_clear(screen, ST7789_BLACK);
    st7789_draw_text(screen, 8, 12, "ST7789",    ST7789_CYAN,  ST7789_BLACK, 4);
    st7789_draw_text(screen, 8, 56, "self-test", ST7789_WHITE, ST7789_BLACK, 2);
    vTaskDelay(pdMS_TO_TICKS(1500));

    st7789_test_run(screen, 1500, 0);   /* 1.5 s per pattern, forever */
}

/*
 * st7789_screen — ST7789 SPI driver + drawing primitives.
 */

#include "st7789_screen/st7789_screen.h"
#include "st7789_private.h"

#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_heap_caps.h"
#include "esp_idf_version.h"
#include "esp_log.h"

#include "font8x8.h"

static const char *TAG = "st7789";

/* ---- DMA completion -------------------------------------------------------
 * Fires when a queued bitmap transfer finishes, so the caller knows the source
 * buffer is free to overwrite (esp_lcd_panel_draw_bitmap is asynchronous). */
static bool lcd_trans_done_cb(esp_lcd_panel_io_handle_t io,
                              esp_lcd_panel_io_event_data_t *edata, void *ctx) {
    struct st7789_screen *s = (struct st7789_screen *)ctx;
    BaseType_t hp = pdFALSE;
    xSemaphoreGiveFromISR(s->done, &hp);
    return hp == pdTRUE;
}

/* ---- Pin validation ------------------------------------------------------- */
esp_err_t st7789_check_pins(const st7789_pins_t *pins) {
    if (!pins) return ESP_ERR_INVALID_ARG;

    const struct { const char *name; int gpio; bool required; } sig[] = {
        { "SCLK", pins->sclk, true  },
        { "MOSI", pins->mosi, true  },
        { "DC",   pins->dc,   true  },
        { "CS",   pins->cs,   false },
        { "RST",  pins->rst,  false },
        { "BL",   pins->bl,   false },
    };

    esp_err_t result = ESP_OK;
    for (size_t i = 0; i < sizeof(sig) / sizeof(sig[0]); i++) {
        int g = sig[i].gpio;
        if (g < 0) {
            if (sig[i].required) {
                ESP_LOGE(TAG, "pin %s is required but left unset (-1)", sig[i].name);
                result = ESP_ERR_INVALID_ARG;
            }
            continue;  /* optional signal, intentionally not wired */
        }

        st7789_pin_status_t st = st7789_pin_classify(g);
        if (st == ST7789_PIN_OK) {
            continue;
        }
        if (st == ST7789_PIN_STRAPPING) {
            ESP_LOGW(TAG, "pin %s = GPIO%d is a strapping pin — usable, but its boot level matters",
                     sig[i].name, g);
            continue;
        }

        ESP_LOGE(TAG, "pin %s = GPIO%d is %s — pick another GPIO",
                 sig[i].name, g, st7789_pin_status_str(st));
#if CONFIG_ST7789_PIN_CHECK_STRICT
        result = ESP_ERR_INVALID_ARG;
#endif
    }
    return result;
}

/* ---- Init / deinit -------------------------------------------------------- */
esp_err_t st7789_init(const st7789_config_t *cfg, st7789_handle_t *out) {
    if (!cfg || !out) return ESP_ERR_INVALID_ARG;
    *out = NULL;
    if (cfg->h_res <= 0 || cfg->v_res <= 0) return ESP_ERR_INVALID_ARG;

    esp_err_t err = st7789_check_pins(&cfg->pins);
    if (err != ESP_OK) return err;

    struct st7789_screen *s = calloc(1, sizeof(*s));
    if (!s) return ESP_ERR_NO_MEM;
    s->cfg  = *cfg;
    s->host = cfg->spi_host;
    s->scratch_px = cfg->h_res * ST7789_SCRATCH_ROWS;

    s->done = xSemaphoreCreateBinary();
    s->scratch = heap_caps_malloc(sizeof(uint16_t) * s->scratch_px, MALLOC_CAP_DMA);
    s->glyph   = heap_caps_malloc(sizeof(uint16_t) * ST7789_GLYPH_MAX * ST7789_GLYPH_MAX,
                                  MALLOC_CAP_DMA);
    if (!s->done || !s->scratch || !s->glyph) {
        err = ESP_ERR_NO_MEM;
        goto fail_alloc;
    }

    /* Backlight GPIO, held off until the panel is up. */
    if (cfg->pins.bl >= 0) {
        gpio_config_t bl_cfg = {
            .pin_bit_mask = 1ULL << cfg->pins.bl,
            .mode = GPIO_MODE_OUTPUT,
        };
        err = gpio_config(&bl_cfg);
        if (err != ESP_OK) goto fail_alloc;
        gpio_set_level(cfg->pins.bl, cfg->bl_active_high ? 0 : 1);
    }

    spi_bus_config_t buscfg = {
        .sclk_io_num     = cfg->pins.sclk,
        .mosi_io_num     = cfg->pins.mosi,
        .miso_io_num     = -1,
        .quadwp_io_num   = -1,
        .quadhd_io_num   = -1,
        .max_transfer_sz = s->scratch_px * (int)sizeof(uint16_t),
    };
    err = spi_bus_initialize(s->host, &buscfg, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "spi_bus_initialize failed: %s", esp_err_to_name(err));
        goto fail_alloc;
    }

    esp_lcd_panel_io_spi_config_t io_cfg = {
        .dc_gpio_num         = cfg->pins.dc,
        .cs_gpio_num         = cfg->pins.cs,
        .pclk_hz             = cfg->pclk_hz,
        .lcd_cmd_bits        = 8,
        .lcd_param_bits      = 8,
        .spi_mode            = 0,
        .trans_queue_depth   = 10,
        .on_color_trans_done = lcd_trans_done_cb,
        .user_ctx            = s,
    };
    err = esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)s->host, &io_cfg, &s->io);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_lcd_new_panel_io_spi failed: %s", esp_err_to_name(err));
        goto fail_bus;
    }

    esp_lcd_panel_dev_config_t pcfg = {
        .reset_gpio_num = cfg->pins.rst,
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 3, 0)
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
#else
        .color_space = ESP_LCD_COLOR_SPACE_RGB,
#endif
        .bits_per_pixel = 16,
    };
    err = esp_lcd_new_panel_st7789(s->io, &pcfg, &s->panel);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_lcd_new_panel_st7789 failed: %s", esp_err_to_name(err));
        goto fail_io;
    }

    ESP_ERROR_CHECK(esp_lcd_panel_reset(s->panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(s->panel));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(s->panel, cfg->invert_color));
    ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(s->panel, cfg->swap_xy));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(s->panel, cfg->mirror_x, cfg->mirror_y));
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(s->panel, cfg->x_gap, cfg->y_gap));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(s->panel, true));

    st7789_backlight(s, true);

    ESP_LOGI(TAG, "ST7789 ready: %dx%d @ %d MHz (SCLK=%d MOSI=%d DC=%d CS=%d RST=%d BL=%d)",
             cfg->h_res, cfg->v_res, cfg->pclk_hz / 1000000,
             cfg->pins.sclk, cfg->pins.mosi, cfg->pins.dc,
             cfg->pins.cs, cfg->pins.rst, cfg->pins.bl);

    *out = s;
    return ESP_OK;

fail_io:
    esp_lcd_panel_io_del(s->io);
fail_bus:
    spi_bus_free(s->host);
fail_alloc:
    if (s->scratch) heap_caps_free(s->scratch);
    if (s->glyph)   heap_caps_free(s->glyph);
    if (s->done)    vSemaphoreDelete(s->done);
    free(s);
    return err;
}

void st7789_deinit(st7789_handle_t s) {
    if (!s) return;
    if (s->panel) esp_lcd_panel_del(s->panel);
    if (s->io)    esp_lcd_panel_io_del(s->io);
    spi_bus_free(s->host);
    if (s->scratch) heap_caps_free(s->scratch);
    if (s->glyph)   heap_caps_free(s->glyph);
    if (s->done)    vSemaphoreDelete(s->done);
    free(s);
}

int st7789_width(st7789_handle_t s)  { return s ? s->cfg.h_res : 0; }
int st7789_height(st7789_handle_t s) { return s ? s->cfg.v_res : 0; }

/* ---- Drawing -------------------------------------------------------------- */
void st7789_blit(st7789_handle_t s, int x0, int y0, int x1, int y1, const void *px) {
    if (!s) return;
    esp_lcd_panel_draw_bitmap(s->panel, x0, y0, x1, y1, px);
    xSemaphoreTake(s->done, portMAX_DELAY);
}

void st7789_fill_rect(st7789_handle_t s, int x, int y, int w, int h, st7789_color_t color) {
    if (!s || w <= 0 || h <= 0) return;

    /* Clip to the visible area. */
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x >= s->cfg.h_res || y >= s->cfg.v_res) return;
    if (x + w > s->cfg.h_res) w = s->cfg.h_res - x;
    if (y + h > s->cfg.v_res) h = s->cfg.v_res - y;
    if (w <= 0 || h <= 0) return;

    /* Fill as many whole rows of width w as fit in the scratch buffer, then
     * blit that block repeatedly down the rectangle. */
    int chunk_rows = s->scratch_px / w;
    if (chunk_rows < 1) chunk_rows = 1;
    int prefill = w * chunk_rows;
    if (prefill > s->scratch_px) prefill = s->scratch_px;
    for (int i = 0; i < prefill; i++) s->scratch[i] = color;

    for (int yy = 0; yy < h; yy += chunk_rows) {
        int rows = (h - yy < chunk_rows) ? (h - yy) : chunk_rows;
        st7789_blit(s, x, y + yy, x + w, y + yy + rows, s->scratch);
    }
}

void st7789_clear(st7789_handle_t s, st7789_color_t color) {
    if (!s) return;
    st7789_fill_rect(s, 0, 0, s->cfg.h_res, s->cfg.v_res, color);
}

void st7789_draw_pixel(st7789_handle_t s, int x, int y, st7789_color_t color) {
    st7789_fill_rect(s, x, y, 1, 1, color);
}

void st7789_draw_hline(st7789_handle_t s, int x, int y, int w, st7789_color_t color) {
    st7789_fill_rect(s, x, y, w, 1, color);
}

void st7789_draw_vline(st7789_handle_t s, int x, int y, int h, st7789_color_t color) {
    st7789_fill_rect(s, x, y, 1, h, color);
}

void st7789_draw_char(st7789_handle_t s, int x, int y, char c,
                      st7789_color_t fg, st7789_color_t bg, int scale) {
    if (!s) return;
    if (scale < 1) scale = 1;
    if (scale > 8) scale = 8;
    if ((uint8_t)c < 0x20 || (uint8_t)c > 0x7F) c = ' ';

    const uint8_t *glyph = font8x8[(uint8_t)c - 0x20];
    int w = 8 * scale;
    int h = 8 * scale;

    for (int row = 0; row < 8; row++) {
        uint8_t byte = glyph[row];
        for (int col = 0; col < 8; col++) {
            st7789_color_t color = (byte & (1 << col)) ? fg : bg;
            int px = col * scale;
            int py = row * scale;
            for (int dy = 0; dy < scale; dy++) {
                for (int dx = 0; dx < scale; dx++) {
                    s->glyph[(py + dy) * w + (px + dx)] = color;
                }
            }
        }
    }
    st7789_blit(s, x, y, x + w, y + h, s->glyph);
}

void st7789_draw_text(st7789_handle_t s, int x, int y, const char *str,
                      st7789_color_t fg, st7789_color_t bg, int scale) {
    if (!s || !str) return;
    if (scale < 1) scale = 1;
    int cx = x;
    while (*str) {
        if (cx + 8 * scale > s->cfg.h_res) break;
        st7789_draw_char(s, cx, y, *str, fg, bg, scale);
        cx += 8 * scale;
        str++;
    }
}

void st7789_backlight(st7789_handle_t s, bool on) {
    if (!s || s->cfg.pins.bl < 0) return;
    int level = s->cfg.bl_active_high ? (on ? 1 : 0) : (on ? 0 : 1);
    gpio_set_level(s->cfg.pins.bl, level);
}

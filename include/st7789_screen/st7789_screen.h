/*
 * st7789_screen — a small, reusable ST7789 SPI display driver for ESP32.
 *
 * Extracted from the DeckUR firmware so the display bring-up + drawing layer
 * can be dropped into any ESP-IDF project. Owns the SPI bus + panel and offers
 * a blocking blit, rectangle fill, and a scaled 8x8 bitmap font. See
 * st7789_screen/st7789_screen_test.h for the built-in panel self-test.
 *
 * Usage (typical):
 *   st7789_config_t cfg = ST7789_DEFAULT_CONFIG();
 *   cfg.pins.dc = 7;                    // override what differs from default
 *   st7789_handle_t screen;
 *   ESP_ERROR_CHECK(st7789_init(&cfg, &screen));
 *   st7789_clear(screen, ST7789_BLACK);
 *   st7789_draw_text(screen, 8, 8, "hi", ST7789_CYAN, ST7789_BLACK, 3);
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "driver/spi_master.h"
#include "st7789_pins.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Color ------------------------------------------------------------- */
/* RGB565, already byte-swapped into the big-endian order the ST7789 expects on
 * the wire. Always build colors with ST7789_RGB() / st7789_color(). */
typedef uint16_t st7789_color_t;

/* Pack 8-bit RGB into RGB565, then byte-swap to the big-endian order the ST7789
 * wants on the wire. ST7789_RGB() is a constant expression (usable in static /
 * const initializers); st7789_color() is a function — prefer it when the
 * arguments are runtime values or have side effects, since the macro evaluates
 * each argument several times. */
#define ST7789_RGB565_(r, g, b)  ((uint16_t)((((uint16_t)(r) & 0xF8) << 8) | \
                                              (((uint16_t)(g) & 0xFC) << 3) | \
                                              ((uint16_t)(b) >> 3)))
#define ST7789_BSWAP_(c)         ((uint16_t)((((c) & 0xFF) << 8) | (((c) >> 8) & 0xFF)))
#define ST7789_RGB(r, g, b)      ((st7789_color_t)ST7789_BSWAP_(ST7789_RGB565_((r), (g), (b))))

static inline st7789_color_t st7789_color(uint8_t r, uint8_t g, uint8_t b) {
    return ST7789_RGB(r, g, b);
}

#define ST7789_BLACK    ST7789_RGB(0,   0,   0)
#define ST7789_WHITE    ST7789_RGB(255, 255, 255)
#define ST7789_RED      ST7789_RGB(255, 0,   0)
#define ST7789_GREEN    ST7789_RGB(0,   255, 0)
#define ST7789_BLUE     ST7789_RGB(0,   0,   255)
#define ST7789_CYAN     ST7789_RGB(0,   255, 255)
#define ST7789_MAGENTA  ST7789_RGB(255, 0,   255)
#define ST7789_YELLOW   ST7789_RGB(255, 255, 0)
#define ST7789_GRAY     ST7789_RGB(128, 128, 128)

/* ---- Backlight polarity default (from Kconfig bool) -------------------- */
#ifdef CONFIG_ST7789_BL_ACTIVE_HIGH
#  define ST7789_DEFAULT_BL_ACTIVE_HIGH  true
#else
#  define ST7789_DEFAULT_BL_ACTIVE_HIGH  false
#endif

/* ---- Configuration ----------------------------------------------------- */
/* Passthrough pin map. Use -1 for a signal you did not wire:
 *   cs  = -1  -> CS tied to GND (single device on the bus)
 *   rst = -1  -> RES tied to the board reset / EN
 *   bl  = -1  -> backlight hard-wired to 3V3 (no software control)            */
typedef struct {
    int sclk;   /* SPI clock  (often silk-screened SCL on the breakout)  */
    int mosi;   /* SPI data   (often silk-screened SDA on the breakout)  */
    int cs;     /* chip select                                           */
    int dc;     /* data/command select                                   */
    int rst;    /* panel reset                                           */
    int bl;     /* backlight enable                                      */
} st7789_pins_t;

typedef struct {
    st7789_pins_t     pins;
    spi_host_device_t spi_host;        /* e.g. SPI2_HOST                       */
    int               pclk_hz;         /* SPI clock; ~10 MHz on jumper wires   */
    int               h_res;           /* visible width  (240 on the 1.69")    */
    int               v_res;           /* visible height (280 on the 1.69")    */
    int               x_gap;           /* panel RAM offset, X                  */
    int               y_gap;           /* panel RAM offset, Y (20 on the 1.69")*/
    bool              mirror_x;
    bool              mirror_y;
    bool              swap_xy;
    bool              invert_color;    /* IPS ST7789 usually needs this true   */
    bool              bl_active_high;  /* true = drive the BL pin high to light */
} st7789_config_t;

/* Sensible defaults: pins / SPI host / clock / backlight polarity come from
 * Kconfig (per-target pinout, ESP32-S3 == DeckUR), geometry is a 1.69" 240x280
 * IPS profile. Copy it, then override the fields you need:
 *
 *   st7789_config_t cfg = ST7789_DEFAULT_CONFIG();
 *   cfg.pins.dc  = 7;
 *   cfg.pclk_hz  = 40 * 1000 * 1000;   // raise once soldered                  */
#define ST7789_DEFAULT_CONFIG() ((st7789_config_t){                  \
    .pins = {                                                        \
        .sclk = ST7789_DEFAULT_PIN_SCLK,                             \
        .mosi = ST7789_DEFAULT_PIN_MOSI,                             \
        .cs   = ST7789_DEFAULT_PIN_CS,                               \
        .dc   = ST7789_DEFAULT_PIN_DC,                               \
        .rst  = ST7789_DEFAULT_PIN_RST,                              \
        .bl   = ST7789_DEFAULT_PIN_BL,                               \
    },                                                               \
    .spi_host       = (spi_host_device_t)CONFIG_ST7789_SPI_HOST,     \
    .pclk_hz        = CONFIG_ST7789_SPI_HZ,                          \
    .h_res          = 240,                                           \
    .v_res          = 280,                                           \
    .x_gap          = 0,                                             \
    .y_gap          = 20,                                            \
    .mirror_x       = false,                                         \
    .mirror_y       = false,                                         \
    .swap_xy        = false,                                         \
    .invert_color   = true,                                          \
    .bl_active_high = ST7789_DEFAULT_BL_ACTIVE_HIGH,                 \
})

/* Opaque handle to one initialized screen. */
typedef struct st7789_screen *st7789_handle_t;

/* ---- Lifecycle --------------------------------------------------------- */
/* Validate the pin map against this chip's reserved/invalid pins. Logs every
 * offending signal. Returns ESP_ERR_INVALID_ARG on the first hard violation
 * (strapping pins only warn). Called automatically by st7789_init(). */
esp_err_t st7789_check_pins(const st7789_pins_t *pins);

/* Bring up the SPI bus + ST7789 panel, turn the backlight on. */
esp_err_t st7789_init(const st7789_config_t *cfg, st7789_handle_t *out);

/* Tear down the panel, free the SPI bus and all buffers. */
void st7789_deinit(st7789_handle_t h);

int st7789_width(st7789_handle_t h);
int st7789_height(st7789_handle_t h);

/* ---- Drawing — coordinates are visible pixels (gaps already applied) ---- */
/* Push a (x1-x0) by (y1-y0) RGB565 buffer to [x0,y0)..[x1,y1). Blocks until
 * DMA has finished reading `px`, so the caller may reuse the buffer at once. */
void st7789_blit(st7789_handle_t h, int x0, int y0, int x1, int y1, const void *px);

void st7789_clear(st7789_handle_t h, st7789_color_t color);
void st7789_fill_rect(st7789_handle_t h, int x, int y, int w, int height, st7789_color_t color);
void st7789_draw_pixel(st7789_handle_t h, int x, int y, st7789_color_t color);
void st7789_draw_hline(st7789_handle_t h, int x, int y, int w, st7789_color_t color);
void st7789_draw_vline(st7789_handle_t h, int x, int y, int height, st7789_color_t color);

/* 8x8 bitmap font, integer `scale` (1..8). Background `bg` is drawn too, so
 * text overwrites whatever was underneath without a separate clear. */
void st7789_draw_char(st7789_handle_t h, int x, int y, char c,
                      st7789_color_t fg, st7789_color_t bg, int scale);
void st7789_draw_text(st7789_handle_t h, int x, int y, const char *s,
                      st7789_color_t fg, st7789_color_t bg, int scale);

/* Software backlight control (no-op if pins.bl == -1). */
void st7789_backlight(st7789_handle_t h, bool on);

#ifdef __cplusplus
}
#endif

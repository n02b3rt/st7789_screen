// st7789_screen — full-screen self-test patterns.
//
// The dense patterns (checker, gradient) build one pixel row at a time in a
// small heap buffer and blit row-by-row; that is far cheaper than per-pixel
// draws and still completes in well under a second on a 240x280 panel.

#include "st7789_screen/st7789_screen_test.h"

#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"

// ---- individual patterns ---------------------------------------------------

static void pat_grid(st7789_handle_t h) {
    int w = st7789_width(h), ht = st7789_height(h);
    const int step = 16;
    st7789_color_t line = ST7789_RGB(40, 40, 70);

    st7789_clear(h, ST7789_BLACK);
    for (int x = 0; x <= w; x += step)  st7789_draw_vline(h, x < w ? x : w - 1, 0, ht, line);
    for (int y = 0; y <= ht; y += step) st7789_draw_hline(h, 0, y < ht ? y : ht - 1, w, line);

    // Bright center cross to confirm geometry / centering.
    st7789_draw_vline(h, w / 2, 0, ht, ST7789_CYAN);
    st7789_draw_hline(h, 0, ht / 2, w, ST7789_CYAN);
}

static void pat_checker(st7789_handle_t h) {
    int w = st7789_width(h), ht = st7789_height(h);
    uint16_t *even = heap_caps_malloc(sizeof(uint16_t) * w, MALLOC_CAP_DMA);
    uint16_t *odd  = heap_caps_malloc(sizeof(uint16_t) * w, MALLOC_CAP_DMA);
    if (!even || !odd) { heap_caps_free(even); heap_caps_free(odd); return; }

    for (int x = 0; x < w; x++) {
        even[x] = (x & 1) ? ST7789_BLACK : ST7789_WHITE;
        odd[x]  = (x & 1) ? ST7789_WHITE : ST7789_BLACK;
    }
    for (int y = 0; y < ht; y++) {
        st7789_blit(h, 0, y, w, y + 1, (y & 1) ? odd : even);
    }
    heap_caps_free(even);
    heap_caps_free(odd);
}

static void pat_color_bars(st7789_handle_t h) {
    int w = st7789_width(h), ht = st7789_height(h);
    static const st7789_color_t bars[] = {
        ST7789_RED, ST7789_GREEN, ST7789_BLUE, ST7789_CYAN,
        ST7789_MAGENTA, ST7789_YELLOW, ST7789_WHITE, ST7789_BLACK,
    };
    const int n = (int)(sizeof(bars) / sizeof(bars[0]));
    int bw = w / n;
    for (int i = 0; i < n; i++) {
        int x = i * bw;
        int ww = (i == n - 1) ? (w - x) : bw;  // last bar absorbs the remainder
        st7789_fill_rect(h, x, 0, ww, ht, bars[i]);
    }
}

static void pat_gradient(st7789_handle_t h) {
    int w = st7789_width(h), ht = st7789_height(h);
    uint16_t *row = heap_caps_malloc(sizeof(uint16_t) * w, MALLOC_CAP_DMA);
    if (!row) return;
    for (int x = 0; x < w; x++) {
        uint8_t v = (w > 1) ? (uint8_t)(x * 255 / (w - 1)) : 0;
        row[x] = ST7789_RGB(v, v, v);
    }
    for (int y = 0; y < ht; y++) st7789_blit(h, 0, y, w, y + 1, row);
    heap_caps_free(row);
}

static void pat_border(st7789_handle_t h) {
    int w = st7789_width(h), ht = st7789_height(h);
    st7789_clear(h, ST7789_BLACK);

    st7789_draw_hline(h, 0, 0,      w, ST7789_WHITE);
    st7789_draw_hline(h, 0, ht - 1, w, ST7789_WHITE);
    st7789_draw_vline(h, 0, 0,      ht, ST7789_WHITE);
    st7789_draw_vline(h, w - 1, 0,  ht, ST7789_WHITE);

    // Colored corner ticks — spot wrong gaps / mirror / swap at a glance.
    int t = 14;
    st7789_fill_rect(h, 0,     0,      t, t, ST7789_RED);     // top-left
    st7789_fill_rect(h, w - t, 0,      t, t, ST7789_GREEN);   // top-right
    st7789_fill_rect(h, 0,     ht - t, t, t, ST7789_BLUE);    // bottom-left
    st7789_fill_rect(h, w - t, ht - t, t, t, ST7789_YELLOW);  // bottom-right

    st7789_draw_text(h, t + 4, ht / 2 - 8, "ST7789", ST7789_WHITE, ST7789_BLACK, 2);
}

// ---- dispatch --------------------------------------------------------------

void st7789_test_draw(st7789_handle_t h, st7789_test_pattern_t pattern) {
    if (!h) return;
    switch (pattern) {
        case ST7789_TEST_GRID:       pat_grid(h);                 break;
        case ST7789_TEST_CHECKER:    pat_checker(h);              break;
        case ST7789_TEST_COLOR_BARS: pat_color_bars(h);           break;
        case ST7789_TEST_GRADIENT:   pat_gradient(h);             break;
        case ST7789_TEST_BORDER:     pat_border(h);               break;
        case ST7789_TEST_SOLID_R:    st7789_clear(h, ST7789_RED);   break;
        case ST7789_TEST_SOLID_G:    st7789_clear(h, ST7789_GREEN); break;
        case ST7789_TEST_SOLID_B:    st7789_clear(h, ST7789_BLUE);  break;
        case ST7789_TEST_SOLID_W:    st7789_clear(h, ST7789_WHITE); break;
        default: break;
    }
}

void st7789_test_run(st7789_handle_t h, int ms_each, int loops) {
    if (!h) return;
    if (ms_each <= 0) ms_each = 1500;
    int pass = 0;
    do {
        for (int p = 0; p < ST7789_TEST_COUNT; p++) {
            st7789_test_draw(h, (st7789_test_pattern_t)p);
            vTaskDelay(pdMS_TO_TICKS(ms_each));
        }
        pass++;
    } while (loops == 0 || pass < loops);
}

/*
 * st7789_screen — built-in panel self-test.
 *
 * A set of full-screen patterns to eyeball a freshly wired display: are all
 * the pixels alive, is the color order right, are the RAM offsets (gaps) and
 * the mirror/swap settings correct?
 */

#pragma once

#include "st7789_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ST7789_TEST_GRID = 0,    /* 16-px grid + center cross — geometry, gaps      */
    ST7789_TEST_CHECKER,     /* 1-px checkerboard — every pixel + addressing    */
    ST7789_TEST_COLOR_BARS,  /* R G B C M Y W K bars — color order & inversion  */
    ST7789_TEST_GRADIENT,    /* horizontal gray ramp — banding / level steps    */
    ST7789_TEST_BORDER,      /* 1-px frame + colored corners — full active area */
    ST7789_TEST_SOLID_R,     /* solid fields — stuck pixels / uniformity        */
    ST7789_TEST_SOLID_G,
    ST7789_TEST_SOLID_B,
    ST7789_TEST_SOLID_W,
    ST7789_TEST_COUNT,       /* sentinel — number of patterns                   */
} st7789_test_pattern_t;

/* Draw a single pattern (fills the whole screen). Returns immediately. */
void st7789_test_draw(st7789_handle_t h, st7789_test_pattern_t pattern);

/* Cycle through every pattern, holding each for `ms_each` ms. `loops` is the
 * number of full passes; 0 = run forever (never returns). */
void st7789_test_run(st7789_handle_t h, int ms_each, int loops);

#ifdef __cplusplus
}
#endif

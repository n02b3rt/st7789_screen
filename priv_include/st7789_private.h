/*
 * Private / internal st7789_screen state. Not a public API.
 */
#pragma once

#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "driver/spi_master.h"
#include "esp_lcd_types.h"
#include "esp_lcd_panel_io.h"

#include "st7789_screen/st7789_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Height (in pixels) of the scratch row buffer used for clears/fills. Bigger =
 * fewer DMA transfers, more RAM. 40 rows * 240 px * 2 B ~= 19 KB. */
#define ST7789_SCRATCH_ROWS 40

/* Largest glyph cell: scale 8 -> 64x64 px. */
#define ST7789_GLYPH_MAX 64

struct st7789_screen {
    esp_lcd_panel_handle_t    panel;
    esp_lcd_panel_io_handle_t io;
    spi_host_device_t         host;
    SemaphoreHandle_t         done;       /* signalled by the DMA "done" ISR     */
    st7789_config_t           cfg;
    uint16_t                 *scratch;    /* DMA-capable, h_res * SCRATCH_ROWS    */
    int                       scratch_px;
    uint16_t                 *glyph;      /* DMA-capable, GLYPH_MAX^2             */
};

#ifdef __cplusplus
}
#endif

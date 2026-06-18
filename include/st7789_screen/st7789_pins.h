/*
 * st7789_screen — pin model and per-chip reserved-pin map.
 *
 * Two kinds of pins
 * -----------------
 *   * Passthrough pins — every ST7789 signal (SCLK, MOSI, CS, DC, RST, BL).
 *     The ESP32 GPIO matrix can route an SPI peripheral to almost any GPIO,
 *     so you are free to pick whichever free pins your board breaks out. The
 *     defaults live in Kconfig (per target) and feed ST7789_DEFAULT_CONFIG();
 *     you can also override them at runtime in st7789_config_t.pins.
 *
 *   * Fixed / reserved pins — GPIOs the SoC has already committed to its SPI
 *     flash, PSRAM or native-USB lines. A display signal placed there will
 *     hang the boot or kill the USB link. The map below knows the reserved set
 *     for the chip you are compiling for, and st7789_init() refuses to start
 *     if any passthrough pin lands on one (see CONFIG_ST7789_PIN_CHECK_STRICT).
 */

#pragma once

#include <stdbool.h>
#include "sdkconfig.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Default passthrough pinout. The values come from Kconfig, which carries a
 * per-target default (the ESP32-S3 defaults match the DeckUR wiring). Override
 * via menuconfig or at runtime in st7789_config_t.pins. */
#define ST7789_DEFAULT_PIN_SCLK  CONFIG_ST7789_PIN_SCLK
#define ST7789_DEFAULT_PIN_MOSI  CONFIG_ST7789_PIN_MOSI
#define ST7789_DEFAULT_PIN_CS    CONFIG_ST7789_PIN_CS
#define ST7789_DEFAULT_PIN_DC    CONFIG_ST7789_PIN_DC
#define ST7789_DEFAULT_PIN_RST   CONFIG_ST7789_PIN_RST
#define ST7789_DEFAULT_PIN_BL    CONFIG_ST7789_PIN_BL

typedef enum {
    ST7789_PIN_OK = 0,        /* free — safe to use for a display signal      */
    ST7789_PIN_RESERVED,      /* flash / PSRAM / native-USB — must NOT be used */
    ST7789_PIN_INPUT_ONLY,    /* bonded out, but cannot drive an output       */
    ST7789_PIN_NONEXISTENT,   /* not available on this package                */
    ST7789_PIN_STRAPPING,     /* usable, but the level at boot matters        */
} st7789_pin_status_t;

/* Classify a GPIO for the chip currently being compiled for. Curated maps:
 * ESP32, ESP32-S2, ESP32-S3, ESP32-C3. Other targets return ST7789_PIN_OK
 * unchecked. */
st7789_pin_status_t st7789_pin_classify(int gpio);

/* True when the pin must NOT carry a display output signal (reserved,
 * input-only or nonexistent). Strapping pins are allowed -> false. */
bool st7789_pin_is_reserved(int gpio);

/* Human-readable status, for logs. */
const char *st7789_pin_status_str(st7789_pin_status_t status);

#ifdef __cplusplus
}
#endif

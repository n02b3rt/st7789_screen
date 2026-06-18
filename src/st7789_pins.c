// Per-chip reserved-pin map. The numbers below come from each SoC's datasheet:
// the GPIOs hard-wired to in-package SPI flash / PSRAM and to the native USB
// PHY. They are the "fixed" pins a display signal must never touch. Everything
// else is a passthrough pin you may route freely through the GPIO matrix.

#include "st7789_screen/st7789_pins.h"
#include "sdkconfig.h"

const char *st7789_pin_status_str(st7789_pin_status_t status) {
    switch (status) {
        case ST7789_PIN_OK:          return "free";
        case ST7789_PIN_RESERVED:    return "reserved (flash/PSRAM/USB)";
        case ST7789_PIN_INPUT_ONLY:  return "input-only";
        case ST7789_PIN_NONEXISTENT: return "not available on this package";
        case ST7789_PIN_STRAPPING:   return "strapping pin";
        default:                     return "unknown";
    }
}

st7789_pin_status_t st7789_pin_classify(int gpio) {
    if (gpio < 0) return ST7789_PIN_NONEXISTENT;

#if CONFIG_IDF_TARGET_ESP32
    // Classic ESP32 (WROOM / WROVER).
    if (gpio > 39) return ST7789_PIN_NONEXISTENT;
    if (gpio == 20 || gpio == 24 || (gpio >= 28 && gpio <= 31))
        return ST7789_PIN_NONEXISTENT;
    if (gpio >= 6 && gpio <= 11) return ST7789_PIN_RESERVED;   // in-package SPI flash
    if (gpio == 16 || gpio == 17) return ST7789_PIN_RESERVED;  // PSRAM on WROVER (conservative)
    if (gpio >= 34 && gpio <= 39) return ST7789_PIN_INPUT_ONLY;
    if (gpio == 0 || gpio == 2 || gpio == 5 || gpio == 12 || gpio == 15)
        return ST7789_PIN_STRAPPING;
    return ST7789_PIN_OK;

#elif CONFIG_IDF_TARGET_ESP32S2
    if (gpio > 46) return ST7789_PIN_NONEXISTENT;
    if (gpio >= 22 && gpio <= 25) return ST7789_PIN_NONEXISTENT;
    if (gpio >= 26 && gpio <= 32) return ST7789_PIN_RESERVED;  // SPI flash / PSRAM
    if (gpio == 19 || gpio == 20) return ST7789_PIN_RESERVED;  // native USB D-/D+
    if (gpio == 46) return ST7789_PIN_INPUT_ONLY;
    if (gpio == 0 || gpio == 45) return ST7789_PIN_STRAPPING;
    return ST7789_PIN_OK;

#elif CONFIG_IDF_TARGET_ESP32S3
    if (gpio > 48) return ST7789_PIN_NONEXISTENT;
    if (gpio >= 22 && gpio <= 25) return ST7789_PIN_NONEXISTENT;
    if (gpio >= 26 && gpio <= 32) return ST7789_PIN_RESERVED;  // SPI flash
    if (gpio >= 33 && gpio <= 37) return ST7789_PIN_RESERVED;  // octal flash/PSRAM (conservative)
    if (gpio == 19 || gpio == 20) return ST7789_PIN_RESERVED;  // native USB D-/D+
    if (gpio == 0 || gpio == 3 || gpio == 45 || gpio == 46)
        return ST7789_PIN_STRAPPING;
    return ST7789_PIN_OK;

#elif CONFIG_IDF_TARGET_ESP32C3
    if (gpio > 21) return ST7789_PIN_NONEXISTENT;
    if (gpio >= 12 && gpio <= 17) return ST7789_PIN_RESERVED;  // SPI flash
    if (gpio == 11) return ST7789_PIN_RESERVED;                // VDD_SPI
    if (gpio == 18 || gpio == 19) return ST7789_PIN_RESERVED;  // native USB D-/D+
    if (gpio == 2 || gpio == 8 || gpio == 9) return ST7789_PIN_STRAPPING;
    return ST7789_PIN_OK;

#else
    // No curated map for this target — allow, but the caller is on its own.
    (void)gpio;
    return ST7789_PIN_OK;
#endif
}

bool st7789_pin_is_reserved(int gpio) {
    switch (st7789_pin_classify(gpio)) {
        case ST7789_PIN_RESERVED:
        case ST7789_PIN_INPUT_ONLY:
        case ST7789_PIN_NONEXISTENT:
            return true;
        default:
            return false;
    }
}

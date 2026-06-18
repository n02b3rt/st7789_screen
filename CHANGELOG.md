# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/), and the project aims to follow
[Semantic Versioning](https://semver.org/).

## [0.1.0] - 2026-06-18

Initial scaffold, extracted from the DeckUR firmware display layer and laid out
like the `esp32s3-waveshare27690-bsp` component.

### Added
- ST7789 SPI driver: bus + panel bring-up, async blit with a DMA-done semaphore,
  `st7789_clear`, `st7789_fill_rect`, `st7789_draw_pixel/hline/vline`, a scaled
  8×8 bitmap font (`st7789_draw_char` / `st7789_draw_text`), software backlight.
- Runtime config struct (`st7789_config_t`) + `ST7789_DEFAULT_CONFIG()`, with
  pins / SPI host / clock / backlight polarity sourced from Kconfig (per-target
  default pinout; ESP32-S3 == DeckUR) and a 1.69" 240×280 IPS geometry profile.
- Per-chip reserved-pin validation (`st7789_check_pins`, `st7789_pin_classify`)
  for ESP32, ESP32-S2, ESP32-S3 and ESP32-C3, with `ST7789_PIN_CHECK_STRICT`.
- Built-in screen self-test: grid, checkerboard, color bars, gradient, border
  with colored corners, solid fields (`st7789_screen_test.h`).
- `examples/display_selftest` ESP-IDF project (builds on esp32s3/esp32/esp32c3).
- `tools/png2rgb565.py` — PNG → byte-swapped RGB565 C array for `st7789_blit`.
- Component scaffolding: namespaced public headers under
  `include/st7789_screen/`, `priv_include/st7789_private.h`, `src/README.md`,
  `CONTRIBUTING.md`, GitHub Actions CI matrix, Apache-2.0 license + NOTICE.

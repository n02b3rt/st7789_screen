# st7789_screen

[![Build](https://github.com/n02b3rt/st7789_screen/actions/workflows/build.yml/badge.svg)](https://github.com/n02b3rt/st7789_screen/actions/workflows/build.yml)
[![ESP-IDF](https://img.shields.io/badge/ESP--IDF-v5.0+-blue?logo=espressif&logoColor=white)](https://github.com/espressif/esp-idf)
[![Targets](https://img.shields.io/badge/targets-ESP32%20%2F%20S2%20%2F%20S3%20%2F%20C3-orange?logo=espressif&logoColor=white)](https://www.espressif.com/en/products/socs)
[![License](https://img.shields.io/badge/license-Apache%202.0-green)](LICENSE)

A small, reusable **ST7789 SPI display driver for ESP32** (ESP-IDF component)
with a built-in **screen self-test**. Extracted from the
[DeckUR](https://github.com/kni-informatycy/DeckUR) firmware so the display
bring-up + drawing layer can be dropped into any project.

- Bus + panel bring-up over hardware SPI, async blit with a DMA-done semaphore.
- Drawing primitives: clear, filled rectangles, h/v lines, single pixels, and a
  scaled 8×8 bitmap font.
- **Self-test patterns** — grid, checkerboard, color bars, gradient, border with
  colored corners, solid fields — to confirm every pixel lights up and the
  geometry/colors are right.
- **Configurable pinout** (Kconfig, per target) with **per-chip reserved-pin
  validation** — it won't let you map a display signal onto a flash/PSRAM/USB pin.
- Targets: `esp32`, `esp32s2`, `esp32s3`, `esp32c3`.

> Requires **ESP-IDF ≥ 5.0**. Only depends on stock `driver` + `esp_lcd`.

---

## Repository layout

```
st7789_screen/
├─ CMakeLists.txt              # component build
├─ idf_component.yml           # component manifest
├─ Kconfig                     # pins, SPI host/clock, strict pin-check
├─ include/st7789_screen/      # public API
│  ├─ st7789_screen.h
│  ├─ st7789_screen_test.h
│  └─ st7789_pins.h
├─ priv_include/               # internal state (st7789_private.h)
├─ src/                        # implementation (+ private font8x8.h, README)
├─ examples/display_selftest/  # runnable ESP-IDF project
└─ tools/                      # png2rgb565.py — PNG → RGB565 C array
```

---

## Pin model: "fixed" vs "passthrough"

This is the heart of the pin layer — read this first.

### Passthrough pins — you choose them

Every ST7789 signal — **SCLK, MOSI, CS, DC, RST, BL** — is a *passthrough* pin.
The ESP32 GPIO matrix can route the SPI peripheral to almost any GPIO, so you
wire them to whatever free pins your board breaks out. Defaults live in
**Kconfig** (`menuconfig → st7789_screen → LCD pins`), one per target, and feed
`ST7789_DEFAULT_CONFIG()`. You can also override them at runtime in
`st7789_config_t.pins`.

Use `-1` for a signal you didn't wire:

| Pin | `-1` means |
|-----|------------|
| `cs`  | CS tied to GND (only device on the bus) |
| `rst` | RES tied to the board reset / EN |
| `bl`  | backlight hard-wired to 3V3 (no software dimming) |

`SCLK`, `MOSI` and `DC` are required (`-1` is rejected).

### Fixed / reserved pins — you must NOT use them

Some GPIOs are already committed by the SoC to its in-package **SPI flash**,
**PSRAM** or **native USB** lines. A display signal placed there will hang the
boot or kill USB. The library knows the reserved set for the chip you compile
for and `st7789_init()` **refuses to start** if any passthrough pin lands on one
(toggle with `CONFIG_ST7789_PIN_CHECK_STRICT`). Strapping pins are *allowed* but
warn.

| Chip | Reserved (do not use) | Input-only | Strapping (warns) |
|------|----------------------|------------|-------------------|
| ESP32     | 6–11 (flash), 16–17 (PSRAM*) | 34–39 | 0, 2, 5, 12, 15 |
| ESP32-S2  | 26–32 (flash/PSRAM), 19–20 (USB) | 46 | 0, 45 |
| ESP32-S3  | 26–32 (flash), 33–37 (octal flash/PSRAM*), 19–20 (USB) | — | 0, 3, 45, 46 |
| ESP32-C3  | 12–17 (flash), 11 (VDD_SPI), 18–19 (USB) | — | 2, 8, 9 |

\* Conservative: 16–17 (ESP32) and 33–37 (S3) are only used on PSRAM/octal
modules but are flagged anyway. If your module doesn't use them, set
`CONFIG_ST7789_PIN_CHECK_STRICT=n`.

```c
st7789_pin_classify(19);     // -> ST7789_PIN_RESERVED on S3 (USB D+)
st7789_pin_is_reserved(19);  // -> true
```

### Default pinout (per target)

| | SCLK | MOSI | CS | DC | RST | BL |
|--|--|--|--|--|--|--|
| ESP32-S3 (DeckUR) | 17 | 15 | 18 | 3 | 38 | 21 |
| ESP32 | 18 | 23 | 5 | 2 | 4 | 32 |
| ESP32-S2 | 36 | 35 | 34 | 2 | 1 | 33 |
| ESP32-C3 | 4 | 6 | 7 | 1 | 10 | 3 |

---

## Install

Standard ESP-IDF component — pick one:

**a) Copy into your project** — drop the `st7789_screen/` folder into your
project's `components/` directory. Done.

**b) Local path dependency** — in your app's `main/idf_component.yml`:

```yaml
dependencies:
  st7789_screen:
    path: "../path/to/st7789_screen"
```

**c) Git dependency** — once pushed:

```yaml
dependencies:
  st7789_screen:
    git: "https://github.com/n02b3rt/st7789_screen.git"
```

---

## Quick start

```c
#include "st7789_screen/st7789_screen.h"
#include "st7789_screen/st7789_screen_test.h"

void app_main(void) {
    st7789_config_t cfg = ST7789_DEFAULT_CONFIG();
    cfg.pins.dc = 7;             // override whatever differs from the default
    // cfg.pclk_hz = 40 * 1000 * 1000;   // raise once soldered

    st7789_handle_t screen;
    if (st7789_init(&cfg, &screen) != ESP_OK) return;   // logs the offending pin

    st7789_clear(screen, ST7789_BLACK);
    st7789_draw_text(screen, 8, 12, "Hello", ST7789_CYAN, ST7789_BLACK, 4);

    st7789_test_run(screen, 1500, 1);   // one pass of every self-test pattern
}
```

A full runnable project is in [`examples/display_selftest`](examples/display_selftest).

---

## API

### Lifecycle
```c
esp_err_t st7789_check_pins(const st7789_pins_t *pins);   // validate only
esp_err_t st7789_init(const st7789_config_t *cfg, st7789_handle_t *out);
void      st7789_deinit(st7789_handle_t h);
int       st7789_width(st7789_handle_t h);
int       st7789_height(st7789_handle_t h);
```

### Drawing
```c
void st7789_blit(st7789_handle_t h, int x0,int y0,int x1,int y1, const void *px);
void st7789_clear(st7789_handle_t h, st7789_color_t color);
void st7789_fill_rect(st7789_handle_t h, int x,int y,int w,int height, st7789_color_t c);
void st7789_draw_pixel(st7789_handle_t h, int x,int y, st7789_color_t c);
void st7789_draw_hline(st7789_handle_t h, int x,int y,int w, st7789_color_t c);
void st7789_draw_vline(st7789_handle_t h, int x,int y,int height, st7789_color_t c);
void st7789_draw_char(st7789_handle_t h, int x,int y, char c,
                      st7789_color_t fg, st7789_color_t bg, int scale);  // scale 1..8
void st7789_draw_text(st7789_handle_t h, int x,int y, const char *s,
                      st7789_color_t fg, st7789_color_t bg, int scale);
void st7789_backlight(st7789_handle_t h, bool on);
```

`st7789_blit()` blocks until DMA has finished reading your buffer, so it's safe
to reuse the buffer right after. Colors are RGB565, byte-swapped to the ST7789
wire order — always build them with `ST7789_RGB(r,g,b)` or the `ST7789_RED` /
`ST7789_CYAN` / … constants.

### Self-test (`st7789_screen/st7789_screen_test.h`)
```c
void st7789_test_draw(st7789_handle_t h, st7789_test_pattern_t pattern);
void st7789_test_run(st7789_handle_t h, int ms_each, int loops);  // loops==0 -> forever
```

---

## Configuration (`st7789_config_t`)

Pins, SPI host, clock and backlight polarity default from **Kconfig**; geometry
defaults to a 1.69" 240×280 panel. Override any field at runtime.

| Field | Meaning | default |
|-------|---------|---------|
| `pins` | passthrough pin map | Kconfig, per target |
| `spi_host` | SPI peripheral | `CONFIG_ST7789_SPI_HOST` (SPI2) |
| `pclk_hz` | SPI clock | `CONFIG_ST7789_SPI_HZ` (10 MHz) |
| `h_res` / `v_res` | visible resolution | `240` / `280` |
| `x_gap` / `y_gap` | panel RAM offset | `0` / `20` |
| `mirror_x` / `mirror_y` / `swap_xy` | orientation | `false` |
| `invert_color` | IPS ST7789 usually needs `true` | `true` |
| `bl_active_high` | backlight polarity | `CONFIG_ST7789_BL_ACTIVE_HIGH` |

If the image looks wrong, the `border` self-test pattern tells you what to
change: frame cut off → `x_gap`/`y_gap`; corners misplaced →
`mirror_*`/`swap_xy`; colors inverted → `invert_color`.

---

## License

Apache-2.0 (see [LICENSE](LICENSE) and [NOTICE](NOTICE)). The bundled 8×8 font
is public domain.

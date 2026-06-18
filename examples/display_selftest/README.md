# display_selftest

Brings up the ST7789 with the default per-chip pinout and loops the built-in
test patterns (grid → checkerboard → color bars → gradient → border → solid
fields). Use it to verify a freshly wired panel.

## Wiring (ESP32-S3 default — DeckUR)

| Module pin | → ESP32-S3 |
|------------|-----------|
| GND        | GND       |
| VCC        | 3V3       |
| SCL (SCK)  | GPIO 17   |
| SDA (MOSI) | GPIO 15   |
| RES        | GPIO 38   |
| DC         | GPIO 3    |
| CS         | GPIO 18   |
| BLK        | GPIO 21   |

Defaults for other chips live in `menuconfig → st7789_screen → LCD pins`
(or `Kconfig`). Either match the default or change the pins in menuconfig /
in [`main/main.c`](main/main.c).

## Build & flash

```bash
idf.py set-target esp32s3      # or esp32 / esp32s2 / esp32c3
idf.py build
idf.py -p COM3 flash monitor   # Windows  (or -p /dev/ttyACM0 on Linux)
```

## What good output looks like

- **Grid** — straight, evenly spaced lines; the cyan cross hits the center.
- **Checkerboard** — uniform 1-px speckle, no dropped rows/columns (addressing).
- **Color bars** — red is red and blue is blue (not swapped). If colors look
  inverted, flip `cfg.invert_color`.
- **Border** — a 1-px white frame touches all four edges and the corners are
  R/G/B/Y. Frame cut off → adjust `cfg.x_gap`/`cfg.y_gap`; corners misplaced →
  `cfg.mirror_x`/`cfg.mirror_y`/`cfg.swap_xy`.

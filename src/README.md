# src — driver sources

Three source files, each with a single responsibility.

```
Application (your main.c)
    │
    ▼
st7789_screen_test.c   ← self-test patterns (uses only the public draw API)
    │
    ▼
st7789_screen.c        ← ST7789 panel init (esp_lcd) + drawing primitives
    │
    ▼
st7789_pins.c          ← per-chip reserved-pin map / validation
```

---

## st7789_screen.c

The driver core. Brings up the SPI bus and the ST7789 panel via ESP-IDF's
built-in `esp_lcd` component, then exposes the drawing primitives.

- Async blit: `esp_lcd_panel_draw_bitmap` is queued, and `st7789_blit()` blocks
  on a binary semaphore given from the `on_color_trans_done` ISR — so a shared
  scratch buffer is safe to reuse on the next call.
- `st7789_clear` / `st7789_fill_rect` build a row block in a DMA-capable scratch
  buffer and blit it in chunks.
- `st7789_draw_char` / `st7789_draw_text` render the 8x8 font (`font8x8.h`) at
  integer scale into a 64x64 glyph buffer.
- Internal state (`struct st7789_screen`, buffer sizes) lives in
  `priv_include/st7789_private.h`.

Key panel settings: `bits_per_pixel = 16` (RGB565), `invert_color` and the
RAM gap (`x_gap`/`y_gap`) come from `st7789_config_t`.

## st7789_screen_test.c

Full-screen self-test patterns (grid, checkerboard, color bars, gradient,
border with colored corners, solid fields). Uses only the public draw API, so
it doubles as example code. The dense patterns build one pixel row at a time
and blit row-by-row.

## st7789_pins.c

The "fixed pin" knowledge: which GPIOs each supported chip reserves for SPI
flash, PSRAM or native USB, plus input-only / nonexistent pins and strapping
pins. `st7789_check_pins()` (in `st7789_screen.c`) uses `st7789_pin_classify()`
to reject a bad pin map before any peripheral is touched.

---

## Adding a feature

1. Keep drawing helpers in `st7789_screen.c`; keep anything that only consumes
   the public API (like new test patterns) in `st7789_screen_test.c`.
2. New internal state goes in `priv_include/st7789_private.h`, new public API in
   `include/st7789_screen/`.
3. Add any new source file to `CMakeLists.txt` → `SRCS`.

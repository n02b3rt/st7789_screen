# tools

Utility scripts for the st7789_screen component.

---

## png2rgb565.py

Converts a PNG image into a C array of RGB565 pixels you can push straight to
the panel with `st7789_blit()` — no LVGL, no runtime conversion. The bytes are
pre-swapped to the ST7789 big-endian wire order (the same order
`st7789_color()` produces).

**Requirements:** Python 3 + Pillow (`pip3 install Pillow`)

### Usage

```bash
python3 tools/png2rgb565.py <input.png> <variable_name> [max_width] [max_height]
```

| Argument | Description | Default |
|----------|-------------|---------|
| `input.png` | Source image (any format Pillow reads) | required |
| `variable_name` | C identifier for the output array | required |
| `max_width` | Bounding-box width, aspect ratio preserved | no resize |
| `max_height` | Bounding-box height, aspect ratio preserved | no resize |

Output files are written next to the input image: `<variable_name>.c` and
`<variable_name>.h`.

### Example

```bash
python3 tools/png2rgb565.py ~/logo.png logo 120 120
# -> logo.c  logo.h   (resized to fit 120x120)
cp logo.c logo.h examples/display_selftest/main/
```

### Using the output

```c
// In main/CMakeLists.txt add the generated source:
//   idf_component_register(SRCS "main.c" "logo.c" INCLUDE_DIRS ".")

#include "logo.h"

st7789_blit(screen, x, y, x + LOGO_WIDTH, y + LOGO_HEIGHT, logo);
```

### Notes

- Output format: RGB565, **byte-swapped to big-endian** (matches `st7789_blit`).
- Alpha is discarded (image is flattened to RGB first).
- A full-screen 240×280 image is ~134 KB of flash — resize before converting if
  you only need a small logo.

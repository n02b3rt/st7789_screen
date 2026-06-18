# Contributing

[![ESP-IDF](https://img.shields.io/badge/ESP--IDF-v5.0+-blue?logo=espressif&logoColor=white)](https://github.com/espressif/esp-idf)
[![Targets](https://img.shields.io/badge/targets-ESP32%20%2F%20S2%20%2F%20S3%20%2F%20C3-orange?logo=espressif&logoColor=white)](https://www.espressif.com/en/products/socs)

---

## Requirements

| Tool | Version | Notes |
|---|---|---|
| **ESP-IDF** | ≥ 5.0 | full install with toolchain |
| **Python** | ≥ 3.10 | bundled with ESP-IDF |
| **Git** | any current | |
| **Pillow** | any | only for `tools/png2rgb565.py` — `pip3 install Pillow` |

---

## Installing ESP-IDF

### Windows

1. Download the **ESP-IDF Tools Installer** from
   [dl.espressif.com/dl/esp-idf](https://dl.espressif.com/dl/esp-idf).
2. During install pick version **≥ v5.0** and your target chip(s).
3. Always open projects through the **ESP-IDF PowerShell** / **ESP-IDF CMD**
   shortcut — those have the environment pre-configured.

### Linux

```bash
mkdir -p ~/esp && cd ~/esp
git clone --recursive --branch v5.3 https://github.com/espressif/esp-idf.git
cd ~/esp/esp-idf && ./install.sh esp32s3,esp32,esp32c3
echo 'alias get_idf=". $HOME/esp/esp-idf/export.sh"' >> ~/.bashrc
```

Run `get_idf` once per shell before building.

---

## First build

```bash
git clone https://github.com/n02b3rt/st7789_screen.git
cd st7789_screen/examples/display_selftest

idf.py set-target esp32s3      # or esp32 / esp32s2 / esp32c3
idf.py build
```

If the build passes, your setup is good. CI builds this example for
`esp32s3`, `esp32` and `esp32c3` on every push.

---

## Workflow

### Branching

```bash
git checkout -b feat/what-you-add    # new feature
git checkout -b fix/what-you-fix     # bug fix
git checkout -b docs/what-you-update # documentation
```

Do not commit directly to `main`.

### What to change and how to test it

**Driver core** — `src/`, `include/st7789_screen/`, `priv_include/`, `Kconfig`

Panel init, drawing primitives, pin validation. After any change:

```bash
cd examples/display_selftest
rm -rf build/ managed_components/    # clean — important when touching Kconfig/CMake
idf.py set-target esp32s3
idf.py build
idf.py -p COM3 flash monitor         # Windows  (or -p /dev/ttyACM0 on Linux)
```

Driver changes that touch hardware behavior **must be tested on a real panel** —
there are no unit tests. State which board/panel you tested on in the PR.

**Tools** — `tools/png2rgb565.py`

```bash
python3 tools/png2rgb565.py some_image.png test_var 120 120
# verify test_var.c / test_var.h compile when added to an example
```

### What not to commit

Already in `.gitignore`, but to be explicit, never add: `build/`,
`managed_components/`, `sdkconfig`, `sdkconfig.old`, `dependencies.lock`.

---

## Code style

- Indent with **4 spaces**, no tabs.
- Braces: K&R (same as ESP-IDF).
- Names: `snake_case` for functions/variables, `UPPER_SNAKE` for macros.
- API prefix: everything public is `st7789_*`.
- Comment the *why*, not the *what*.

## Commit messages

Format: `type: short description` — lowercase, no trailing period.

```
feat: add PWM backlight control
fix: correct fill_rect clipping at the right edge
docs: add pin table for ESP32-C6
chore: bump example idf version
```

Types: `feat` `fix` `docs` `refactor` `chore`

## Pull request checklist

- `idf.py build` passes on a clean `build/` for at least `esp32s3`.
- Hardware-affecting changes tested on a physical panel (state which).
- New public API documented in the relevant README.
- PR description explains what and why.

## Questions and bugs

[GitHub Issues](https://github.com/n02b3rt/st7789_screen/issues)

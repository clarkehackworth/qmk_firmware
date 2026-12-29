# Framework Laptop 16 firmware with per-key RGB streaming

A fork of [Framework's QMK firmware](https://github.com/FrameworkComputer/qmk_firmware) that lets the computer draw to every key on the Laptop 16 RGB keyboard in real time, for audio visualizers, animations and status displays. [FW-LED-Panel-Audio-Visualizer](https://github.com/clarkehackworth/FW-LED-Panel-Audio-Visualizer) is the project it was written for.

This is an unofficial fork, not supported by Framework or QMK.

## Changes from upstream

Based on Framework's [`fl16-2025`](https://github.com/FrameworkComputer/qmk_firmware/tree/fl16-2025) branch at `11c49dbeef` (firmware 0.3.1). All changes are on this fork's `main` branch, in [`keyboards/framework`](/keyboards/framework/):

| File | Change |
| --- | --- |
| [`key_stream.c`](/keyboards/framework/key_stream.c), [`key_stream.h`](/keyboards/framework/key_stream.h) | New: receives colours over raw HID and draws them over the normal RGB effect |
| [`key_stream.py`](/keyboards/framework/key_stream.py) | New: Linux host library and command-line tool, with no dependencies |
| [`factory.c`](/keyboards/framework/factory.c) | Passes raw HID command `0x60` to the streaming code |
| [`rules.mk`](/keyboards/framework/rules.mk) | Adds `key_stream.c` to the build |

Key handling, VIA support and the built-in RGB effects are not modified. The reported firmware version is still 0.3.1, so use `key_stream.py info` to tell the two apart.

### Supported hardware

| Module | Status |
| --- | --- |
| ANSI keyboard, RGB | Tested on hardware |
| ANSI Copilot keyboard, macropad | Builds with streaming, not tested on hardware. `key_stream.py` does not support them yet |
| ISO, JIS, numpad, white-backlit ANSI | No per-key RGB, so streaming does nothing useful |

## Build and flash

    git clone -b main https://github.com/clarkehackworth/qmk_firmware.git
    cd qmk_firmware
    git submodule update --init --recursive
    qmk compile -kb framework/ansi -km default

Use Python 3.13 or older for `qmk`: this branch fails on 3.14 and newer, which removed `ast.Num`.

**Flashing a new build resets VIA key remaps and macros, so export them first.** Have another USB keyboard ready, then:

1. Remove the keyboard module, and hold left Alt + right Alt while putting it back in.
2. Copy `framework_ansi_default.uf2` to the `RPI-RP2` drive that appears. The keyboard restarts by itself.

To go back, flash Framework's official firmware the same way.

## Using it

    python3 keyboards/framework/key_stream.py info     # check firmware support
    python3 keyboards/framework/key_stream.py demo     # moving waterfall, Ctrl+C to stop
    python3 keyboards/framework/key_stream.py bench    # measure the frame rate

From Python, with `key_stream.py` next to your script:

```python
import time
from key_stream import KeyStream, POSITIONS

with KeyStream() as kb:
    for _ in range(90):  # keep sending: the normal effect returns after 1 second
        # One (r, g, b) per LED. POSITIONS holds each LED's x (0-224) and y (0-64).
        kb.rgb([(x, 0, 255 - x) for x, y in POSITIONS])
        time.sleep(1 / 30)
```

### Protocol

Packets are 32 bytes on the raw HID interface (usage page `0xFF60`): `[0x60, operation | flags, start, count, 28 data bytes]`

| Operation | Value | Data |
| --- | --- | --- |
| `INFO` | 0 | None. Replies with protocol version, LED count and frames drawn |
| `INDEXED` | 1 | Up to 28 palette indices, for LEDs from `start` |
| `RGB` | 2 | Up to 9 `r, g, b` colours, for LEDs from `start` |
| `PALETTE` | 3 | Up to 9 `r, g, b` colours, for palette entries from `start` |
| `RELEASE` | 4 | None. Returns to the normal effect |

* Changes stay hidden until a packet has flag `0x80`, so frames never appear half-drawn.
* A full 97-key frame takes 4 packets with the palette, or 11 with full RGB. Partial updates are allowed.
* The keyboard displays about 52-56 frames per second at most, measured on the ANSI RGB module.
* Colours are scaled by the current keyboard brightness. RGB lighting must be on.
* The normal effect returns 1 second after packets stop. Nothing is written to flash.

VIA uses the same interface, and some of its commands change settings. Command `0x0B 0xFE` restarts the keyboard into its bootloader.

---

The original QMK readme follows.

# THIS IS THE DEVELOP BRANCH

Warning- This is the `develop` branch of QMK Firmware. You may encounter broken code here. Please see [Breaking Changes](https://docs.qmk.fm/#/breaking_changes) for more information.

# Quantum Mechanical Keyboard Firmware

[![Current Version](https://img.shields.io/github/tag/qmk/qmk_firmware.svg)](https://github.com/qmk/qmk_firmware/tags)
[![Discord](https://img.shields.io/discord/440868230475677696.svg)](https://discord.gg/Uq7gcHh)
[![Docs Status](https://img.shields.io/badge/docs-ready-orange.svg)](https://docs.qmk.fm)
[![GitHub contributors](https://img.shields.io/github/contributors/qmk/qmk_firmware.svg)](https://github.com/qmk/qmk_firmware/pulse/monthly)
[![GitHub forks](https://img.shields.io/github/forks/qmk/qmk_firmware.svg?style=social&label=Fork)](https://github.com/qmk/qmk_firmware/)

This is a keyboard firmware based on the [tmk\_keyboard firmware](https://github.com/tmk/tmk_keyboard) with some useful features for Atmel AVR and ARM controllers, and more specifically, the [OLKB product line](https://olkb.com), the [ErgoDox EZ](https://ergodox-ez.com) keyboard, and the [Clueboard product line](https://clueboard.co).

## Documentation

* [See the official documentation on docs.qmk.fm](https://docs.qmk.fm)

The docs are powered by [Docsify](https://docsify.js.org/) and hosted on [GitHub](/docs/). They are also viewable offline; see [Previewing the Documentation](https://docs.qmk.fm/#/contributing?id=previewing-the-documentation) for more details.

You can request changes by making a fork and opening a [pull request](https://github.com/qmk/qmk_firmware/pulls), or by clicking the "Edit this page" link at the bottom of any page.

## Supported Keyboards

* [Planck](/keyboards/planck/)
* [Preonic](/keyboards/preonic/)
* [ErgoDox EZ](/keyboards/ergodox_ez/)
* [Clueboard](/keyboards/clueboard/)
* [Cluepad](/keyboards/clueboard/17/)
* [Atreus](/keyboards/atreus/)

The project also includes community support for [lots of other keyboards](/keyboards/).

## Maintainers

QMK is developed and maintained by Jack Humbert of OLKB with contributions from the community, and of course, [Hasu](https://github.com/tmk). The OLKB product firmwares are maintained by [Jack Humbert](https://github.com/jackhumbert), the Ergodox EZ by [ZSA Technology Labs](https://github.com/zsa), the Clueboard by [Zach White](https://github.com/skullydazed), and the Atreus by [Phil Hagelberg](https://github.com/technomancy).

## Official Website

[qmk.fm](https://qmk.fm) is the official website of QMK, where you can find links to this page, the documentation, and the keyboards supported by QMK.

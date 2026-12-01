# micro-doom

Doom for the Infineon **CY8CKIT-062-WIFI-BT** (PSoC 6, Cortex-M4) with the
**CY8CKIT-028-TFT** display shield. It runs the shareware episode at
up to 320x216 on the shield's 320x240 TFT, controlled with the kit's CapSense buttons and slider, using the
memory-shrinking engine and WHX game-data format from
[rp2040-doom](https://github.com/kilograham/rp2040-doom).

> DOOM is a trademark of id Software LLC, a ZeniMax Media company. micro-doom is
> an unofficial fan port and is not affiliated with or endorsed by id Software,
> ZeniMax, Microsoft, Raspberry Pi or Infineon.

**Status:** playable, silent, shareware only. No audio, no save/load, no
networking. Only the shareware `doom1.whx` image has been tested.

## Hardware

- CY8CKIT-062-WIFI-BT (its 512 Mbit QSPI flash holds the game data)
- CY8CKIT-028-TFT shield on the Arduino header
- USB cable to the KitProg3 connector (programming and UART at 460800 baud)

## Build and run

You need [ModusToolbox](https://www.infineon.com/modustoolbox) 3.9 with its GCC
Arm toolchain.

```sh
git clone <this repository> micro-doom
cd micro-doom/doom-062
make getlibs            # fetch Infineon libraries into ../mtb_shared (once)
make build              # Release build; use CONFIG=Debug for debugging
make program            # flash the firmware and the game data (see below)
```

Library versions are pinned by release tag. Keep `doom-062/deps/assetlocks.json`; without it
`make getlibs` resolves `device-db` to the newest release.

### Game data

micro-doom reads a **WHX** image (a compressed WAD made by rp2040-doom's
`whd_gen`) from external QSPI flash. The repository includes the shareware
episode as `engine/data/doom1.whx`, copied unchanged from the rp2040-doom
repository ([`doom1.whx`](https://github.com/kilograham/rp2040-doom/blob/rp2/doom1.whx)).
To use another WAD, convert it with `whd_gen`, built from the upstream
repository (the sources are also kept in `engine/src/whd_gen` for reference).

`make build` links the image into the firmware's external-flash section
(`0x18000000`), so the `.hex` contains both, and `make program` writes the
internal and the QSPI flash in one pass. The build stops with an error if the
image is missing; pass `DOOM_WHX=<path>` to use another image. The image is
not tracked as a build dependency, so run `make clean build` after replacing it.

## Controls

| Input | In a level | In the menu | Elsewhere (title screen, intermission) |
| --- | --- | --- | --- |
| Button 0 | Attack | Select | Open menu |
| Button 1 | Use / interact | Back (closes the top-level menu) | Open menu |
| Button 0 + Button 1 | Open menu | n/a | n/a |
| Slider, left end (SLD0) | Turn left | Up | Open menu |
| Slider, between an end and the middle | Forward while turning toward that end | No action | Open menu |
| Slider, middle (SLD2) | Forward | No action | Open menu |
| Slider, right end (SLD4) | Turn right | Down | Open menu |

Two fingers on the slider also work in a level: for example one at the left end and one at the middle turns left while walking forward. The slider reports one position at a time, so the game holds each zone for two polls (frames) after it was last touched.

## Tests

Host-side checks need no board:

```sh
cd tests && python3 -m unittest test_uart_smoke dump_framebuffer benchmark
make -C tests/unit test        # C unit and scenario tests of the engine and the board port, on the PC
make -C tests/unit sanitize    # the same under AddressSanitizer and UBSan
cd tests/unit && python3 -m unittest test_sanitize_report
```

Style and comment checks of the engine files the firmware builds (the list is in
`tests/script/engine_format_files.txt`):

```sh
tests/script/format_engine.sh check   # clang-format; `apply` rewrites the files
tests/script/doc_check.sh             # Doxygen comments with clang -Wdocumentation; prints nothing when clean
```

How the PC tests work: see [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md#testing).

With a board attached (always wrapped in `timeout`):

- `python3 tests/test_uart_smoke.py`: start it, then reset the board; it
  checks the boot self-test lines (TFT, CapSense, QSPI, WHX, engine start).
- `make test-screen`: grabs the live frame (320x216 in a level, 320x200 elsewhere) over UART and saves
  `doom-062/build/framebuffer.png`.
- `python3 tests/uart_control.py ENTER|ESCAPE|BTN0|BTN1`: injects a one-tick
  key press.
- `cd tests && python3 benchmark.py --runs 3`: runs Doom's timedemo of
  `demo1` on the board and prints frames per second with a per-frame time
  breakdown. `--dump-at TIC` also checks the frame at that demo tic against the
  panel's memory.

## Repository layout

| Path | Contents |
| --- | --- |
| `engine/` | Trimmed [rp2040-doom](https://github.com/kilograham/rp2040-doom) engine |
| `engine/platform/` | Board-independent glue between the engine and the hardware, against the contract in `engine/include/doom_platform.h` |
| `doom-062/` | ModusToolbox application for the CY8CKIT-062-WIFI-BT kit: `Makefile`, `source/` (the board port), `bsps/`, `deps/` |
| `mtb_shared/` | Infineon libraries, generated by `make getlibs` and shared by every board app (git-ignored) |
| `tests/` | Python UART tools and unit tests |
| `docs/` | Architecture and porting guide |

The code is split into three layers: engine, platform glue, and a board port;
see [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md). To run micro-doom on another
kit, see [docs/PORTING.md](docs/PORTING.md).

## License and credits

micro-doom is licensed under the GNU General Public License, version 2 or
later, because it contains the Doom source code (see `LICENSE`). It builds on
the work of id Software, the Chocolate Doom authors and Graham Sanderson
(rp2040-doom); see [CREDITS.md](CREDITS.md) for details and for the licenses of
the Infineon components. The only game data included is the shareware
episode (`doom1.whx`, id Software's shareware terms); for anything else, use
your own legally obtained IWAD.

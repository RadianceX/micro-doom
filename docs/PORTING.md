# Porting micro-doom to another board

A new board is a new `doom-<board>/` ModusToolbox application that implements
the contract in `engine/include/doom_platform.h`. Read
[ARCHITECTURE.md](ARCHITECTURE.md) first for the layers, the dependency rule,
the contract and how the game image is linked.

## Check the target first

- **Memory.** The game image (about 1.8 MB) is read in place, so the board needs external
  flash with XIP, or enough internal flash for the image next to the firmware. RAM needs are in
  the [memory budget](ARCHITECTURE.md#memory-budget).
- **HAL family.** The existing port uses the PSoC 6 `cyhal_*` HAL. Families with
  `mtb_hal_*` (such as PSOC Edge) also need changes in `source/main.c` and the
  memory map, not only a new target folder.
- **Inputs.** `doom_input_t` holds two buttons and a slider. A board with other
  inputs either maps them onto these, or extends `doom_input_t` together with
  the key mapping in `engine/platform/input.c` (keep the README controls table
  in sync).

## Steps

1. Copy `doom-062/` to `doom-<board>/`. Replace the BSP in `bsps/` (adapt the
   existing one, or generate one with the ModusToolbox Library Manager), rename
   the `TARGET_APP_<name>` folder in `bsps/`, and set
   `TARGET=APP_<board>` in the new `Makefile`. Keep `REPO_ROOT=..` so the
   `Makefile` still finds `engine/`.
2. Adapt the copied `source/` file by file:
   - `display.c`: display driver. The TFT data path writes GPIO port registers
     directly, and `_Static_assert`s pin it to this kit's ports (P9/P0/P13/P12).
     On another board, rewrite that path for the new pins.
   - `input.c`: CapSense buttons and slider; replace with the board's inputs.
   - `storage.c`: external flash (S25FL512S over SMIF), the boot check of the
     linked image, and the XIP memory map.
   - `doom_whx.S`: puts the image in the linker section that the board's
     external flash is mapped to (`.cy_xip` on PSoC 6).
   - `debug_uart.c`: UART commands (`BTN0`, `BTN1`, `ENTER`, `ESCAPE`, `F` for a
     frame dump, `TIMEDEMO [tic]` for the benchmark) and the frame dump with
     the optional panel readback.
   - `platform.c`: bring-up order and timing (`MD_GetTimeMs` and
     `MD_GetTimeUs`).
   - `target_config.h`: flash layout; must define `DOOM_WAD_XIP_ADDRESS`.
3. Make sure `make program` writes the external flash. On PSoC 6 this needs the
   `serial-flash` library and `CY_ENABLE_XIP_PROGRAM` (both already in the
   copied `deps/` and `Makefile`), and a QSPI configuration from the QSPI
   Configurator for the board's flash part.
4. Keep the boot log lines if you want the host tools to work:
   `tests/test_uart_smoke.py` matches the `TEST PASS:` lines verbatim
   (`REQUIRED_MARKERS`).
5. Build and test from the new directory:

   ```sh
   make getlibs && make build && make program
   ```

   Then run the board tests in `tests/` (see the README).

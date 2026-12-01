# Credits and licenses

micro-doom is a derivative work. Its code comes from several authors, and all
original copyright notices are kept in the source files.

## Lineage

1. **id Software**: Doom (1993-1996). The source was released under the GNU
   GPL in 1997.
2. **Chocolate Doom**: portable source port by Simon Howard and contributors
   (2005-2014).
3. **rp2040-doom**: Graham Sanderson (2021-2022),
   <https://github.com/kilograham/rp2040-doom>. Memory shrinking, the WHD/WHX
   game-data format and its `whd_gen` generator, the tiny Huffman and image
   decoders, and the `pd_render` renderer. micro-doom's `engine/` directory is
   a trimmed copy of it.
4. **micro-doom**: PSoC 6 port by RadianceX (2026): the `engine/platform/`
   glue layer, the `doom-062/` board port, the build setup, the tests, and the
   changes to the engine.

## Licenses

| Component | License |
| --- | --- |
| micro-doom (everything not listed below) | GPL-2.0-or-later, see `LICENSE` |
| `engine/` (Doom, Chocolate Doom and rp2040-doom code) | GPL-2.0-or-later, see `engine/COPYING.md` |
| `engine/src/pd_render.cpp` and other files marked `SPDX-License-Identifier: BSD-3-Clause` | BSD-3-Clause (Graham Sanderson) |
| `doom-062/Makefile` | Apache-2.0 (derived from an Infineon template; header kept) |
| `doom-062/bsps/TARGET_APP_CY8CKIT-062-WIFI-BT/` | Infineon board support package: Apache-2.0 (`LICENSE`) and the Infineon EULA (`EULA`) |
| `tests/unit/vendor/unity/` | Unity test framework v2.6.1 (ThrowTheSwitch), MIT |
| `tests/unit/vendor/fff/` | Fake Function Framework v1.1 (Michael Long and contributors), MIT |
| `engine/data/doom1.whx` | Shareware DOOM game data, (C) id Software, converted to WHX by Graham Sanderson's `whd_gen` and copied unchanged from rp2040-doom (`rp2` branch, commit `368a621`). It is not covered by the GPL; it is distributed under id Software's shareware terms, as upstream does |
| Libraries fetched by `make getlibs` (PDL, HAL, CapSense, display driver, retarget-io, ...) | Infineon / third-party licenses in each library; they are downloaded at build time and are not redistributed here |

## Trademarks

DOOM is a trademark of id Software LLC, a ZeniMax Media company. micro-doom is
an unofficial fan port and is not affiliated with or endorsed by id Software,
ZeniMax, Microsoft, Raspberry Pi or Infineon. The only game data included is
the shareware episode (`doom1.whx`); no registered or commercial WAD is included.

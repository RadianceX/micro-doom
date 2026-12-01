# rp2040-doom (trimmed copy)

This is a trimmed copy of [kilograham/rp2040-doom](https://github.com/kilograham/rp2040-doom), a port of Doom to
RP2040 / RP2350 devices derived from [Chocolate Doom](https://github.com/chocolate-doom/chocolate-doom). micro-doom
uses it as its game engine, starting from upstream commit `29a453c980918a03e40fc8b69b024e7a3bdb5dc2` (2024-08-11).
The upstream README (build instructions for Raspberry Pi targets, USB keyboard support, results and goals) and the
blog post [here](https://kilograham.github.io/rp2040-doom/) describe the original project.

## whd_gen

Build `whd_gen` from the upstream repository (it cannot be built from this trimmed tree: its build
files and the textscreen font header were removed). The sources are kept in `src/whd_gen` for reference.

To generate a WHX file from `DOOM1.WAD`:

```bash
whd_gen <wad_file> <whx_file>
```

The larger WADs (e.g. *Ultimate Doom* or *Doom II*) have levels which are too complex to convert into a super tiny 
WHX file. These larger WADs are not going to fit in a 2M flash anyway, so the less compressed WHD format can be used 
given that the device now probably has 8M of flash.

```bash
whd_gen <wad_file> <whd_file> -no-super-tiny
```

Note that `whd_gen` has not been tested with a wide variety of WADs, so whilst it is possible that non Id WADs may 
work, it is by no means guaranteed!

NOTE: You should use a release build of `whd_gen` for the best sound effect fidelity, as the debug build 
deliberately lowers the encoding quality for the sake of speed.

# RP2040 Doom Licenses

* Any code derived from chocolate-doom maintains its existing license (generally GPLv2). 
* New RP2040 Doom specific code not implementing existing chocolate-doom interfaces is licensed BSD-3.
* ADPCM-XA is unmodified and is licensed BSD-3.
* Modified emu8950 derived code retains its MIT license.

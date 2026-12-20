# Working on Fritillo

Fritillo is a handheld dice roller for the M5Stack StickS3. Protect the experience of playing at a table. A player should be able to hand someone the result without losing it.

## Source map

- `src/main.cpp` owns input, roll state, timing, display composition, microphone control and serial diagnostics. `src/shake_gate.h` rejects isolated taps.
- `src/resin_draw.h` draws D6s. `src/poly_draw.h` handles numbered dice, engraving and totals. `src/score_aa.h` uses native-size score tiles. Keep the DMA transfer bands intact until the display finishes reading them.
- `src/voice.h` sets the English vocabulary, confidence policy and mode mapping. `src/network.h`, `src/features.h` and `src/parameters.h` implement standalone Voice V6.1. Phrase order is part of the class mapping. Changing it requires corresponding model and regression work.
- `src/guide.h` and `src/linkMic.h` are development tools. Keep enrollment opt-in and separate from play. Never commit audio, user-specific classifiers, pairing material, device IDs, or raw bench logs.

- `src/table_pair.h` handles pairing and signed release checks. `src/games.h` handles Liar’s Dice. Test both sides of bid acceptance, retry and challenge. Reserve 240 bytes at the end of app0 for the signed record.

## Build and test

The app contains the full recognizer. Preserve the model partition for rollback. Test confirmed and canceled table changes, invalid speech and commands from the wrong mode. Check that experimental intents 143–167 never trigger gameplay.

Run `pio run -e stick` from the repository root. See README.md for first installation. The generated headers are included. No GPU or artwork regeneration is required to build.

Use the actual packaged image length. The application starts at 0x10000 and must end before the model at 0x500000. Keep the 0x4f0000-byte limit and the post-build and upload checks in `check_image.py`. Never write an oversized image. Do not erase user settings for a routine update.

On a connected StickS3, verify the intended port before flashing. Confirm a normal boot and send `?` at 115200 baud. Check that Voice V6.1 and the AA atlas loaded. Report which tests were on hardware and which were build-only.

- Start armed. Hold A for 600 ms after landing. Release must not roll. A short tap or sustained shake consumes exactly one arm. Reject a single knock, further shakes and repeat taps until rearmed.
- Test continued shaking, braking, resuming a shake and landing. Confirm the final faces agree with the total. Check advantage, disadvantage, natural 20 and three-digit totals.
- Inspect both themes, mute, the B then A chord, and 1, 2 and 8 dice. Check the score at 240 by 135 pixels. Keep the logo centered at x=80 and the die type above the gold total at x=194.
- Exercise 2D10, 2D12 and 2D20 with a real microphone. Check release stops listening and confirmation does not accidentally roll.
- Keep the 20 ms rolling frame budget. On an idle Stick, USB `J` benchmarks the selected die. USB `R` rearms, `A` taps, and `1` through `7` select and roll D4, D6, D8, D10, D12, D20 and D100 when armed. USB `P` reads 64,800 bytes of big-endian RGB565 when idle.

## Asset generation

Use a Python environment with NumPy, Pillow, resvg-py and imageio-ffmpeg. Create `outputs/` and add `intro/` to PYTHONPATH for the shared artwork module. Run only the generators affected by a change.

1. `primary/type.py` and `primary/brand.py` build the font and branding headers.
2. `intro/make.py` and `intro/game.py` build the intro and D6 data.
3. `poly/poly.py` and `poly/table.py` build the polyhedra and felt. Run `poly/aa.py` after changing polyhedra or D6 art.

Review changed headers and the flash budget. Preserve GPL-2.0-only for original contributions and retain the notices for third-party material.


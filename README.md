# Fritillo

**A pocket dice roller for the M5Stack StickS3.** Say “two dee twenty,” shake the Stick, and listen to the dice tumble. Stop shaking and the dice land flat. They pull back onto green felt so everyone at the table can see the roll and the total.

![Fritillo title screen with two bone-colored dice](docs/title.png)

**Ready to play?** [Download v1.0](https://github.com/Doncuppjr/Fritillo/releases/tag/v1.0) and follow the [browser flashing guide](FLASH.md). No compiling required.

## Why we made it

Fritillo started as a dice project for my nephews. We wanted the fun of a handful of dice in something small enough to carry in a pocket. A button could give us a number, but the part we loved was the rattle, the last bounce, and the moment everyone leans in to see what landed.

That shaped the controls. The dice keep tumbling for as long as you shake. The result stays put when you pass the Stick around. And if a game calls for eight six-sided dice, you can just ask for a fireball.

## Your first roll

1. Look for the **F** on the dice. It means they're ready. The Stick starts with two D6s.
2. Tap the front **A** button or give the Stick a sustained shake. Stop shaking to let the dice settle.
3. Read the individual faces and the gold result. A bump or an extra tap won't replace the roll.
4. Hold **A** for about 0.6 seconds until the F returns. Release it, then tap A or shake for the next roll.

| Ready to roll | Result locked |
| --- | --- |
| ![Two dice showing the F mark](docs/ready.png) | ![Two D20s showing 18 and 8 with a total of 26](docs/score.png) |

## Choose your dice

Hold the side **B** button until the microphone opens. Speak one short command, then release B. Say the letter D as “dee.” Check the selection and use the on-screen choices if the recognizers disagree. Selecting dice leaves the roll lock in place. Hold A if needed.

| Say | What you get |
| --- | --- |
| “Single die” or “two dice” | One or two standard D6s |
| “Three dee eight” | Three eight-sided dice |
| “Two dee twelve” or “two dee twenty” | Two D12s or two D20s |
| “Percentile” | One D100, from 1 to 100 |
| “Advantage” or “disadvantage” | Two D20s, keeping the higher or lower value |
| “Fireball” | Eight D6s |
| “Five dice game” or “Farkle” | Five or six D6s |

Choose **one through eight** D4, D6, D8, D10, D12 or D20 dice, or a single D100. The 75 English commands include shortcuts and alternate phrases. Game names select dice only. You handle the game rules and scoring.

### Other controls

| Gesture while idle | Action |
| --- | --- |
| Tap B | Switch between one and two D6s |
| Double-tap B | Toggle sound |
| Press B, then immediately press A while B is down | Switch between Bone and Jewel before voice capture starts. The theme is saved. |

The V3 classifier and MultiNet fallback run on the Stick. Ordinary play needs no phone, account or network. Recognition varies by voice and room. Optional microphone development modes are separate from play.

## Build and install

You need an **M5Stack StickS3**, a USB data cable, Python 3 and PlatformIO Core. The original StickC and StickC Plus have different hardware. Use a short checkout path on Windows.

```sh
git clone https://github.com/Doncuppjr/Fritillo.git
cd Fritillo
python tools/prepare_model.py
pio run -e stick
pio device list
```

The Python script downloads six files from a pinned [ESP-SR revision](https://github.com/espressif/esp-sr/tree/3fb90c36cb4b6931b0059e4a9bee9a779ca468d2/model/multinet_model) and checks the packed image against the hardware-tested digest. Review [Espressif's terms](ESP-SR-LICENSE.txt) before use.

**Installation replaces the existing firmware and partition layout.** Back up anything you need first. Replace PORT below with the Stick's actual serial port. Use esptool 5 for the second command.

```sh
pio run -e stick -t upload --upload-port PORT
python -m esptool --chip esp32s3 --port PORT write-flash 0x500000 model.bin
pio device monitor --port PORT --baud 115200
```

Send a single `?` after startup. Check for `voice=1 loaded=75/75`, `poly=1` and `aa=1`. Try a roll, rearm, then try “two dee twenty.” If you see the wireless microphone screen, press B to return to dice. For later updates with the same partitions and model, only the PlatformIO upload is needed.

## Inside Fritillo

The Stick plays pre-rendered lighting and rotation frames, draws the actual random values separately, and uses anti-aliased faces at the smaller score sizes. The [contributor guide](AGENTS.md) covers the renderer, speech pipeline, asset tools and hardware checks. The public build omits the prototype's owner-specific voice adjustment.

## License

Original Fritillo code and artwork are licensed under [GNU GPL version 2 only](LICENSE) (`GPL-2.0-only`). Manrope and the font data derived from it retain the [SIL Open Font License](OFL.txt). Espressif's separately downloaded speech resources and the external frameworks and libraries retain their own licenses.




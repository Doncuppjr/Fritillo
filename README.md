# Fritillo

**A pocket dice roller for the M5Stack StickS3.** Say “two dee twenty,” shake the Stick, and listen to the dice tumble. Stop shaking and the dice land flat. They pull back onto green felt so everyone at the table can see the roll and the total.

![Fritillo title screen with two bone-colored dice](docs/title.png)

**Ready to play?** [Download v1.1](https://github.com/Doncuppjr/Fritillo/releases/tag/v1.1) and follow the [browser flashing guide](FLASH.md). No compiling required.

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

Choose **one through eight** D4, D6, D8, D10, D12 or D20 dice, or a single D100. The normal vocabulary includes 75 dice commands and six table commands. Shortcuts like “Farkle” select dice for you to score yourself.

## Hold and reroll

After a solo roll, tilt the Stick toward a die and tap A to hold it. The glow marks held dice. Tap again to release. Hold A to rearm the remaining dice, then shake or tap A to reroll.

## Play together

Install the same signed release on both Sticks. Hold B, say **“Pair up”** and release B on each. When both show BUMP TWICE, gently tap their cases together twice about half a second apart. Compare the six digits and press A on each only if they match. Roll on either Stick for a shared result. Say **“Leave table”** to disconnect. A restart forgets the pairing.

### Liar’s Dice

1. Say **“Liar’s Dice”** on one Stick. Each player rolls privately. Keep your screen hidden.
2. On YOUR BID, say a quantity and face, such as **“three fours”**. You claim there are at least that many across both hands. Press A to send or B to cancel.
3. The other player checks the displayed words against what you said. A accepts the wording. B sends it back for a retry. You can accept the wording and still think the bidder is bluffing.
4. Raise the bid or say **“Challenge”** and press A. Both hands appear with matches outlined in gold. The angel is always you. The devil is always your opponent. Whoever loses the challenge loses a die.
5. Press A for the next round. Say **“Free roll”** to return to shared dice.

| Check the bid | Reveal preview |
| --- | --- |
| ![Accept or retry a bid](docs/review.png) | ![Two fives found across two hands](docs/reveal.png) |

The gold check indicates a matching signed release and a paired session. Both Sticks check the roll proofs. This is a tabletop fairness aid. Without locked hardware, the badge cannot guarantee what a modified device is running.

### Other controls

| Gesture while idle | Action |
| --- | --- |
| Tap B | Switch between one and two D6s |
| Double-tap B | Toggle sound |
| Press B, then immediately press A while B is down | Switch between Bone and Jewel before voice capture starts. The theme is saved. |

The V4 classifier and MultiNet fallback run on the Stick. Ordinary play needs no phone, account or network. Recognition varies by voice and room. Optional microphone development modes are separate from play.

## Build and install

**Use the [signed release](FLASH.md) for multiplayer.** Local builds support solo play. The stock pairing code requires a release signature. Installing a local build replaces the signed application. Reinstall the published image on both players’ devices to restore matching release IDs.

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

Send a single `?` after startup. Check for `voice=1 loaded=81/81`, `poly=1` and `aa=1`. Try a roll, rearm, then try “two dee twenty.” If you see the wireless microphone screen, press B to return to dice. For later updates with the same partitions and model, only the PlatformIO upload is needed.

## Inside Fritillo

The Stick plays pre-rendered lighting and rotation frames, draws the actual random values separately, and uses anti-aliased faces at the smaller score sizes. The [contributor guide](AGENTS.md) covers the renderer, speech pipeline, asset tools and hardware checks. The public build omits the prototype's owner-specific voice adjustment.

## License

Original Fritillo code and artwork are licensed under [GNU GPL version 2 only](LICENSE) (`GPL-2.0-only`). Manrope and the font data derived from it retain the [SIL Open Font License](OFL.txt). Espressif's separately downloaded speech resources and the external frameworks and libraries retain their own licenses.

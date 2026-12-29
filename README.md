# Fritillo — Multiplayer Liar’s Dice & free dice roller for M5Stack StickS3

## Two Sticks. One game. No Wi-Fi required.

**Everyone’s an angel until someone counts the fives.**

Bump two StickS3s together twice to pair over Bluetooth. Shake yours and the dice tumble on both screens. Say **“Liar’s Dice”** and suddenly you each have a secret hand.

Your nephew looks you straight in the eye and says **“three fives.”** You have one. Does he really have two more?

**[Pair your Sticks](#play-together)** · **[Learn Liar’s Dice in pictures](#liars-dice)** · [Playing solo?](#your-first-roll) · **[Button guide](#button-guide)** · **[All 142 voice commands](docs/voice.md)**

**[Download Fritillo v1.5 free for StickS3](https://github.com/Doncuppjr/Fritillo/releases/download/v1.5/Fritillo-v1.5-StickS3.bin)** · [Install in your browser](FLASH.md) · [Release notes and checksums](https://github.com/Doncuppjr/Fritillo/releases/tag/v1.5)

| Shake to roll | Call their bluff |
| --- | --- |
| ![Slow-motion preview of dice tumbling from four directions](docs/tumble.gif) | ![Liar’s Dice reveal preview with an angel, a devil and only two of the three claimed fives](docs/reveal.png) |

The game is free and open source. You’ll need an **M5Stack StickS3 (K150)** and a USB-C data cable to install it. Back up your Stick first because installation replaces its firmware and settings. Once installed, play offline without a phone, account or Wi-Fi.

**New in v1.5 · A different tumble every roll.** Watch each new face roll in from a different edge. The preview above slows it down so you can follow the pips.

**Try a fake toss.** Shake, pause for the clack, then flick again before the dice land. Keep the roll going as long as you like. Chip Stack plays only when the dice settle.

## Button guide

**Blue A is on the front. Charcoal B is on the side.** In free roll, look at the dice before pressing A.

| What you see | What to do | What happens |
| --- | --- | --- |
| **F** on the dice | **Tap A** or shake | Roll the ready dice. Keep shaking to keep them tumbling. |
| Result and total | **Tilt** toward a die, then **tap A** | Lock the selected die. A glow marks it. Select it and tap again to unlock. |
| Finished choosing dice | **Hold A** for 0.6 seconds, then **release** | Rearm the unlocked dice. The F returns. Nothing rolls yet. |
| Ready for the next roll | **Tap A** or shake again | Only the dice marked F reroll. |
| Want different dice | **Hold B**, wait for **LISTENING**, speak, then **release B** | Try “two dee twenty.” If asked, tap **A** to confirm or **B** to try again. |

[How to keep a die](#hold-and-reroll) · [Sound and colors](#other-controls) · [Liar’s Dice buttons](docs/voice.md#bidding-buttons) · [Voice commands by group](docs/voice.md)

## Play together

### Two bumps and you’re in

1. Install the **same signed release** on both StickS3s. For each voice command, **hold B** until listening, say the words, then **release B**.
2. Say **“Pair up”** on each Stick and tap **A** to confirm the voice prompt. Once you see **BUMP TWICE**, leave B alone. Pressing it again cancels pairing.
3. Gently bump the cases together twice, about half a second apart. Compare the six digits. **Press A on both only if the codes match.**
4. Shake either Stick. Watch both sets of dice tumble and land on the same numbers.

| Say this on one Stick | What happens on both |
| --- | --- |
| **“Liar’s Dice”** | Roll private hands. Bluff, raise and challenge until only one player still has dice. |
| **“High roll”** | One of you gets the left die, the other gets the right. Higher die scores a point. Ties score nothing. |
| **“Seven eleven”** | See how often you can hit a total of 7 or 11. The Sticks track hits and misses. |
| **“Free roll”** | Return to shared rolls. Either player can roll for the whole table. |

Say **“Leave table”** to disconnect. Pairing lasts for this session only. Restarting forgets the other Stick.

### Liar’s Dice

**Keep at least one die longer than your opponent.** Each player starts with five dice. Every round costs someone one die.

#### 1 · Roll in secret

Say **“Liar’s Dice”** on one paired Stick and tap **A** to confirm. Each player shakes or taps **A** once. Keep your screen facing you. Here’s what you know in our example.

| Your five dice | Their five dice |
| :---: | :---: |
| ⚄ ⚅ ⚀ ⚁ ⚁ | ❓ ❓ ❓ ❓ ❓ |
| One five, a six, a one and two twos | Only your opponent knows |

#### 2 · Make a claim

On **YOUR BID**, say **“three fives.”** You’re claiming there are **at least three fives across both hands**. You have one. You’re betting they have at least two more. You’re allowed to bluff.

Check your screen. Press **A** to send or **B** to cancel. Your opponent gets this question.

![Receiver sees HEARD THIS? 3 FIVES with A YES and B RETRY](docs/review.png)

**A means “That’s what you said.”** If the Stick misheard, the receiver taps **B** so the bidder can try again. Accepting the words still leaves you free to call the bluff.

#### 3 · Raise or challenge

Now it’s your opponent’s turn. After “three fives,” they can do any of these.

| Say | Why it works |
| --- | --- |
| **“Three sixes”** | Keep the quantity and raise the face. |
| **“Four ones”** | Increase the quantity and pick any face. Ones count as ones. |
| **“Challenge”** | Press **A** to reveal both hands. You think there are fewer than three fives. |

Keep taking turns until someone challenges. You can’t claim more dice than are still in play.

#### 4 · Count the gold outlines

![Your angel row and their devil row each show one gold five. Only two were found, so you lose a die.](docs/reveal.png)

You’re the angel on top. They’re the devil below. **Two fives found.** You claimed three, so your opponent caught your bluff. You lose a die and start the next round with four against their five.

If there had been **three or more fives**, the challenger would have lost a die instead. Press **A** for the next round. Lose your last die and the other player wins.

The gold check indicates a matching signed release and a paired session. Both Sticks check the roll proofs. This is a tabletop fairness aid. Without locked hardware, the badge cannot guarantee what a modified device is running.

## What are we playing tonight?

- **A family board game** — Say “two dice,” shake, and pass it around. The result stays put even if someone bumps the table.
- **A game of five dice** — Say “five dice game,” tilt toward the dice you want to keep, and tap A to hold each one. Reroll the rest and keep score on paper.
- **A tabletop RPG** — Say “advantage” for two D20s or “fireball” for eight D6s. Fritillo does the math. You describe the damage.
- **[Liar’s Dice for two](#play-together)** — Each player rolls in secret on their own Stick. Your opponent says “three fives.” You have one. Do you raise the bid or call their bluff? When the hands are revealed, you’re the angel on your screen. Somehow, they’re the angel on theirs.

## Why I made Fritillo

I started Fritillo for my nephews. I wanted to fit a handful of dice into something they could carry in a pocket. The part I kept coming back to was that last little bounce, when everyone’s watching and the roll could still go either way.

If you’re giving a StickS3 as a gift, [load the game](FLASH.md) before you wrap it. Leave a note in the box that says **“Shake me.”**

## Your first roll

1. Look for the **F** on the dice. It means they're ready. The Stick starts with two D6s.
2. Tap the front **A** button or give the Stick a sustained shake. Stop shaking to let the dice settle.
3. Read the individual faces and the gold result. A bump or an extra tap won't replace the roll.
4. Hold **A** for about 0.6 seconds until the F returns. Release it, then tap A or shake for the next roll.

| Ready to roll | Result locked |
| --- | --- |
| ![Two dice showing the F mark](docs/ready.png) | ![Two D20s showing 18 and 8 with a total of 26](docs/score.png) |

## Choose your dice

**[Dice and shortcuts](docs/voice.md#choose-dice)** · **[Pairing and games](docs/voice.md#pairing-and-games)** · **[Bids and challenges](docs/voice.md#liars-dice)**

Hold the side **B** button until the microphone opens. Speak one short command, then release B. Say the letter D as “dee.” Check the selection and tap **A** to confirm or **B** to retry if prompted. Selecting dice leaves the roll lock in place. Hold A if needed.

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

**Rolled a six and a two? Keep the six.** Wait for the total, then lower the end of the Stick nearest the six. When the six is selected, give **A** a short press. The glow stays on the six when you move the selection.

**Hold A** until the two becomes an **F**, then let go. **Tap A** or shake. The six stays put while the other die rolls.

- With three or more dice, tilt left or right to move along a row and up or down to change rows.
- To unlock one die, select it and tap **A** again before rearming. If you lock every die, holding **A** clears all locks and rearms the whole set.
- Locking works in free roll with two or more dice. In Liar’s Dice, **A** handles your cup, bids and challenges.

## Other controls

| Gesture while idle | Action |
| --- | --- |
| Tap B | Switch between one and two D6s |
| Double-tap B | Toggle sound |
| Press B, then immediately press A while B is down | Switch between Bone and Jewel before voice capture starts. The theme is saved. |

Voice V6.1 checks how much of your phrase matches a command and whether the words are in order. It can ask you to try again when a request sounds incomplete. Browse [all 142 voice commands by group](docs/voice.md) or download the [command list as CSV](docs/commands.csv).

Fritillo v1.5 recognizes all 142 commands directly on the Stick without MultiNet. Confirm a pairing or game command with blue **A** or cancel with charcoal **B**. Ordinary play needs no phone, account or network. Recognition varies by voice and room. Optional microphone development modes are separate from play.

## Build from source

**Use the [signed release](FLASH.md) for multiplayer.** Local builds support solo play. The stock pairing code requires a release signature. Installing a local build replaces the signed application. Reinstall the published image on both players’ devices to restore matching release IDs.

You need an **M5Stack StickS3**, a USB data cable, Python 3 and PlatformIO Core. The original StickC and StickC Plus have different hardware. Use a short checkout path on Windows.

```sh
git clone https://github.com/Doncuppjr/Fritillo.git
cd Fritillo
pio run -e stick
pio device list
```

Voice V6.1 is compiled into the app. The previous MultiNet partition stays reserved for rollback. Keep its contents if you plan to return to v1.2.

**Installation replaces the existing firmware and partition layout.** Back up anything you need first. Replace PORT below with the Stick's actual serial port.

```sh
pio run -e stick -t upload --upload-port PORT
pio device monitor --port PORT --baud 115200
```

Send a single `?` after startup. Check for `voice=1 loaded=81/81`, `poly=1` and `aa=1`. Try a roll, rearm, then try “two dee twenty.” If you see the wireless microphone screen, press B to return to dice. For later updates with the same partitions, only the PlatformIO upload is needed.

## Inside Fritillo

The Stick plays pre-rendered lighting and rotation frames, draws the actual random values separately, and uses anti-aliased faces at the smaller score sizes. The [contributor guide](AGENTS.md) covers the renderer, speech pipeline, asset tools and hardware checks. The public build omits the prototype's owner-specific voice adjustment.

## License

Original Fritillo code and artwork are licensed under [GNU GPL version 2 only](LICENSE) (`GPL-2.0-only`). Manrope and the font data derived from it retain the [SIL Open Font License](OFL.txt). Espressif's separately downloaded speech resources and the external frameworks and libraries retain their own licenses.

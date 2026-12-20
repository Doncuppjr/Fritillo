# Install Fritillo v1.4 on the M5Stack StickS3

You need a [StickS3 (K150)](https://docs.m5stack.com/en/core/StickS3), a USB-C **data** cable and a computer. This image is for the StickS3 only. Do not use it on a StickC, StickC Plus or another ESP32 board.

**Back up anything you need first.** This full installation replaces the bootloader, partitions, existing program and saved device settings. No separate speech model or source download is required.

## Flash in a browser

1. Download [Fritillo-v1.4-StickS3.bin](https://github.com/Doncuppjr/Fritillo/releases/download/v1.4/Fritillo-v1.4-StickS3.bin). Keep the file as a .bin.
2. Connect the StickS3 to your computer. Hold the power button until the green LED blinks, then release it. Close any serial monitors.
3. Open [Espressif ESP Tool](https://espressif.github.io/esptool-js/) in desktop Chrome or Edge. In the **Program** section, choose **Connect** and select the Stick's USB serial port. Check that the chip is ESP32-S3.
4. Use one file row. Set **Flash Address** to **`0x0`** and choose the downloaded .bin. Leave mode, frequency and size on Keep. Leave **Erase all** unchecked.
5. Click **Program**. Keep the USB cable connected until writing and verification finish. Disconnect in the tool, then tap the Stick's power button once to reset.

If the port does not appear, try a different data cable and repeat step 2. If writing fails, enter download mode again and retry at 115200 baud.

## First roll

Look for the animated Fritillo title and two dice marked F. Tap A or shake to roll. The result stays locked. Hold A for 0.6 seconds until the F returns, then release it. Hold B, say “two dee twenty” and release B. Check the selection and roll again.

[Full controls and voice commands](https://github.com/Doncuppjr/Fritillo/tree/v1.4#choose-your-dice)

## Optional command line

With Python and esptool 5, run the following in the download folder. Replace PORT with your actual device port, such as COM6 or /dev/ttyACM0.

```sh
python -m pip install "esptool>=5,<6"
python -m esptool --chip esp32s3 --port PORT write-flash 0x0 Fritillo-v1.4-StickS3.bin
```

The full image starts at **0x0**. The application-only address 0x10000 is incorrect for this file.

[Button instructions and all 142 voice commands](https://github.com/Doncuppjr/Fritillo/blob/v1.4/docs/voice.md)

## Multiplayer

Flash this same release on both Sticks. Say “Pair up” and confirm with A on each, bump twice, compare codes and press A on each. [Play Liar’s Dice](https://github.com/Doncuppjr/Fritillo/tree/v1.4#liars-dice).

## Verify your download

The file is 5,242,880 bytes. Compare its SHA-256 digest to [SHA256SUMS.txt](https://github.com/Doncuppjr/Fritillo/releases/download/v1.4/SHA256SUMS.txt). Use `Get-FileHash .\Fritillo-v1.4-StickS3.bin` in PowerShell or `shasum -a 256 Fritillo-v1.4-StickS3.bin` on macOS.

Fritillo's original code and artwork are GPL-2.0-only. See the [v1.4 source and license](https://github.com/Doncuppjr/Fritillo/tree/v1.4), [Manrope notice](https://github.com/Doncuppjr/Fritillo/blob/v1.4/OFL.txt) and [voice commands](https://github.com/Doncuppjr/Fritillo/blob/v1.4/docs/commands.csv).

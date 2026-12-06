# Smart Mould Logger

Record a mould’s motion, air temperature and humidity, then compare runs to see when vibration peaks and how quickly the air cools.

| Original | Compact | Mini |
|:---:|:---:|:---:|
| [![Original enclosure with an OLED window, record button and openings for probe terminals](docs/images/original.png)](original/) | [![Compact enclosure with an OLED window and integral record button](docs/images/compact.png)](compact/) | [![Mini enclosure with sensor vents and a single record and power button](docs/images/mini.png)](mini/) |

*Enclosures shown at the same scale.*

## Highlights

- **Original** accepts two temperature probes and a strain gauge for trials where you also need to measure the mould itself.
- **Compact** captures vibration at up to 500 Hz and pairs an OLED display with a removable memory card.
- **Mini** fits the same high-rate motion capture into a 49.2 mm-long case with a single button and built-in storage.

## Compare the devices

| Feature | Original | Compact | Mini |
| --- | --- | --- | --- |
| Dimensions (L × W × H) | 87.4 × 73.2 × 27.75 mm¹ | 71 × 43.6 × 26 mm | 49.2 × 23.2 × 15.3 mm |
| Display | 128 × 64 OLED | OLED | Status LED |
| Motion sensor | 3-axis KX134 | 3-axis KX134 | 3-axis KX134 |
| Motion recording rate² | 5 Hz nominal | 1, 5, 10, 20, 250 or 500 Hz | 1, 5, 10, 20, 250 or 500 Hz |
| Air temperature and humidity | Onboard SHT45 | Onboard SHT45 | Onboard SHT45 |
| External sensor inputs | 2 Type T thermocouples and 1 strain gauge | None | None |
| Recording storage | Removable microSD | Removable microSD | 512 MB soldered storage |
| Battery pack | Akyga AKY0833 | BAK LP-443440-1S-3 | BAK LP-402025-IS-3 |
| Charging | USB-C | USB-C | USB-C |
| Controls | Power slider and record button | Power slider and record button | One button — tap to record or stop, hold for power |

¹ Original height includes the closed terminal levers. The lid sits 26.8 mm above the base underside.

² These are firmware motion capture settings. The 250 and 500 Hz modes apply to acceleration. Temperature and humidity update more slowly.

## Try a recording

You can explore two shaker runs before building a logger. On Windows, with Python 3 installed and available as `python`, follow these steps.

1. [Download the project ZIP](https://github.com/Yoshwa1/smartmould/archive/refs/heads/main.zip) and extract it.
2. Open the `viewer` folder and double-click `start-viewer.cmd`. The viewer opens in your browser. Keep the command window open while you use it.
3. Under **Viewing**, select **Sample · Baseline shaker**, then **Sample · Stronger shaker** to see how the acceleration trace changes. To inspect a run from your device, choose **Open CSV files…**.

## Build a device

Start with the assembly guide for your model. Its device folder includes the printable enclosure, PCB manufacturing files and firmware.

| Model | Assembly guide | Device files |
| --- | --- | --- |
| Original | [Fit the battery, inserts and wiring](original/enclosure/Assembly.md) | [Original files](original/) |
| Compact | [Install the OLED, board and battery](compact/enclosure/Assembly.md) | [Compact files](compact/) |
| Mini | [Fit the battery and wire the temperature adapter](mini/enclosure/Assembly.md) | [Mini files](mini/) |

Project by [Josh Ryley](https://github.com/Yoshwa1).

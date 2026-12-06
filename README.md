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
| Display | OLED | OLED | Status LED |
| Motion sensor | 3-axis | 3-axis | 3-axis |
| Motion recording | Up to 500 Hz | Up to 500 Hz | Up to 500 Hz |
| Air temperature and humidity | Onboard | Onboard | Onboard |
| External temperature | 2 probes | None | None |
| Strain measurement | 1 external gauge | None | None |
| Recording storage | Removable microSD | Removable microSD | 512 MB built-in |
| Battery capacity | 560 mAh | 600 mAh | 165 mAh |
| Charging | USB-C | USB-C | USB-C |
| Controls | Power slider and record button | Power slider and record button | One button — tap to record or stop, hold for power |

¹ Original height includes the closed terminal levers. The lid sits 26.8 mm above the base underside.

## Try a recording

You can explore two shaker runs before building a logger. On Windows, with Python 3 installed and available as `python`, follow these steps.

1. [Download the project ZIP](https://github.com/Yoshwa1/smartmould/archive/refs/heads/main.zip) and extract it.
2. Open the `viewer` folder and double-click `start-viewer.cmd`. The viewer opens in your browser. Keep the command window open while you use it.
3. The same viewer works with Original, Compact and Mini. Under **Viewing**, select **Sample · Baseline shaker**, then **Sample · Stronger shaker** to see how the acceleration trace changes. To inspect a run from your device, choose **Open CSV files…**.

## Record with a connected logger

1. In the viewer, select **Connect USB** or **Connect Bluetooth**. Open **Settings** to see the connected model and its saved recording settings. Choose the motion rate, temperature and humidity rate, and recording mode, then select **Save to logger**.
2. Return to **Viewer** and select **Start recording**. Select **Stop** to finish early or end a continuous run.
3. Under **On the logger**, select the completed run and choose **View recording**. When the transfer finishes, select **Export run … CSV** to download the file.

## Build a device

Start with the assembly guide for your model. Its device folder includes the printable enclosure, PCB manufacturing files and firmware.

| Model | Assembly guide | Device files |
| --- | --- | --- |
| Original | [Fit the battery, inserts and wiring](original/enclosure/Assembly.md) | [Original files](original/) |
| Compact | [Install the OLED, board and battery](compact/enclosure/Assembly.md) | [Compact files](compact/) |
| Mini | [Fit the battery and wire the temperature adapter](mini/enclosure/Assembly.md) | [Mini files](mini/) |

Project by [Josh Ryley](https://github.com/Yoshwa1).

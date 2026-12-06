# Smart Mould Logger

| Original | Compact | Mini |
|:---:|:---:|:---:|
| [![Original enclosure with an OLED window, record button and openings for probe terminals](docs/images/original.png)](original/) | [![Compact enclosure with an OLED window and integral record button](docs/images/compact.png)](compact/) | [![Mini enclosure with sensor vents and a single record and power button](docs/images/mini.png)](mini/) |

*Enclosures shown at the same scale.*

Smart Mould Logger records how a mould moves and how the surrounding air temperature and humidity change during a run. The Original also accepts external temperature probes and a strain gauge. Open the recorded CSV files in the [log viewer](viewer/) to plot readings over time and compare runs.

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

## Build a device

Each device folder contains its enclosure models, print files, PCB fabrication and assembly files, and firmware.

[Original build files](original/) · [Compact build files](compact/) · [Mini build files](mini/)

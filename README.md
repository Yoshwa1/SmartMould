# SmartMould Compact

A battery-powered ESP32-S3 logger that records how a mould moves and the temperature and humidity of the air around it. Press the housing button to record a run to microSD, then download the CSV over USB or Bluetooth.

![Exploded view of the upper shell, OLED, PCB, printed guard, BAK battery and tray](enclosure/images/exploded.png)

**57.2 × 36.5 mm PCB** · **71 × 43.6 × 26 mm enclosure** · **Four copper layers** · **Top-side assembly**

**Rev B, UK battery build.** The [two-logger UK shopping list](enclosure/UK-shopping-list.md) covers all loose parts. Rev B requires the new board and enclosure. The [original Akyga revision](https://github.com/Yoshwa1/smartmould-compact/tree/4960393) has a different battery connector.

## Explore the design

| Folder | Contents |
| --- | --- |
| [pcb](pcb) | [KiCad 10 project](pcb/MouldLogger-Narrow.kicad_pro), [vector schematic](pcb/schematics.pdf), and matched [Gerbers, BOM and placement file](pcb/Assembly-quote) |
| [enclosure](enclosure) | Parametric shell geometry, printable models, insert drawing and [assembly instructions](enclosure/Assembly.md) |
| [firmware](firmware) | PlatformIO project for motion sensing, ambient readings, OLED status and microSD recording |
| [viewer](viewer) | Browser tilt display, saved-run plots and CSV downloads over USB or Bluetooth |

## Inside the housing

![Closed enclosure showing the OLED window, integral button and side access openings](enclosure/images/assembled.png)

The upper half carries the logger PCB and the 128 × 32 Adafruit 4440 OLED. The display connects to J8 over I²C. The lower half holds the three-wire BAK LP-443440-1S-3 battery, which plugs into J2. A printed insulating guard sits above the pack. Four tabs capture it when the housing closes. Two diagonal M3 × 14 screws close the housing and engage inserts in the upper half.

**Print files** · [Electronics half (STL)](enclosure/Quote/Compact-B3-electronics-half.stl) · [Battery tray (STL)](enclosure/Quote/Compact-B2-battery-tray.stl) · [Battery guard (STL)](enclosure/Quote/Compact-B-battery-guard.stl) · [M3 insert drawing (PDF)](enclosure/Quote/Compact-B3-electronics-half-M3.pdf)

The exploded view uses the print geometry and KiCad board model. The OLED, battery and J2 header are represented by dimensional envelopes. Some board components have no library 3D model. Cables and screws are omitted for visibility.

## PCB gallery

![Populated top of the PCB showing the ESP32 module, USB port and microSD socket](pcb/images/pcb-3d.png)

![Rear legend plotted from the fabrication Gerber](pcb/images/rear-legend.png)

| Top copper and silkscreen | Bottom copper and board outline |
| --- | --- |
| ![Top copper layout](pcb/images/top-copper.svg) | ![Bottom copper layout](pcb/images/bottom-copper.svg) |

The corner relief leaves room for the diagonal insert boss. The top-side assembly includes the KX134-1211 accelerometer and the SHT45-AD1F-R2 ambient sensor. The OLED and its cable, battery, microSD card, printed guard and fasteners are fitted separately. [PCB design notes](pcb/DESIGN.md)

## Schematic gallery

Open the [six-sheet schematic PDF](pcb/schematics.pdf) to zoom in on pin names and component values.

| Project overview | USB-C and charging |
| --- | --- |
| ![Schematic overview](pcb/images/schematic-1.png) | ![USB and charging circuit](pcb/images/schematic-2.png) |
| **Battery gauge and 3.3 V rail** | **ESP32-S3 and controls** |
| ![Fuel gauge and power rail](pcb/images/schematic-3.png) | ![Controller and buttons](pcb/images/schematic-4.png) |
| **Acceleration and ambient sensing** | **microSD and OLED** |
| ![Accelerometer and ambient sensing](pcb/images/schematic-5.png) | ![Storage and display interfaces](pcb/images/schematic-6.png) |

## Try the viewer

Run the following from the repository root with Python 3, then open [localhost:8000](http://localhost:8000). On Windows you can also double-click the [viewer launcher](viewer/Open_Tilt_Monitor.cmd).

~~~sh
python -m http.server 8000 --bind 127.0.0.1 --directory viewer
~~~

1. Choose **Try demo** to explore the tilt display without hardware.
2. To use a logger, choose **Connect USB** with a data-capable cable or **Connect Bluetooth** in a browser supporting the corresponding Web Serial or Web Bluetooth API.
3. With microSD fitted, press the housing button to start and stop a recording. Under **Saved runs**, select **Refresh**, choose a run, then **View run** and **Download CSV**. On the card, runs are stored as `/runs/R<number>.csv`.

## Build the firmware

Install PlatformIO Core and run these commands from the repository root. The default environment is `mould_logger_compact`.

~~~sh
pio run -d firmware
pio run -d firmware -t upload
~~~

## Prototype status

USB signal quality, cold-charge inhibition, enclosed radio range and vibration endurance still need physical testing. The nominal antenna-to-shell clearance is 0.55 mm. Check battery lead clearance and record-button travel at first assembly. To share a build result, include the board revision, firmware commit and test conditions in a [project issue](https://github.com/Yoshwa1/smartmould-compact/issues).

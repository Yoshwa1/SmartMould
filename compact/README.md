# Smart Mould Logger · Compact

The Compact records motion, air temperature and humidity, with an OLED and removable microSD storage.

[Compare the devices](../README.md#compare-the-devices) · [Enclosure and print files](enclosure/print/) · [PCB manufacturing files](pcb/manufacturing/) · [Firmware](firmware/)

## Parts to order

Quantities are for one Compact. For PCB assembly, use the Gerber and drill ZIP, bill of materials and component placements from the linked manufacturing folder.

| Quantity | Item |
| --- | --- |
| 1 | Assembled four-layer, 1.6 mm Compact PCB. Specify top-side assembly including the through-hole J2 battery header. Check J1 and J2 are populated. |
| 1 set | Print one B3 electronics half, one B2 tray and one Rev B guard in nylon. Order 2 M3 × 5.8 × 0.56 inserts installed in the electronics half using its [insert drawing](enclosure/print/Compact-B3-electronics-half-M3.pdf). |
| 1 each | BAK LP-443440-1S-3 protected pack and two 30 mm strips of 1 mm battery-mounting tape, 10–12 mm wide. |
| 1 each | Adafruit 4440 OLED and SparkFun PRT-17259 100 mm Qwiic cable. |
| 1 set | 7 M2 DIN 934 nuts, 4 M2 × 5 mm pan-head OLED screws, 3 M2 × 12 mm low-profile PCB screws and 2 M3 × 14 mm ISO 7380-1 case screws. |
| 1 each | FAT32 microSD card and USB-C data cable. |

The [UK shopping list](parts/uk-shopping-list.md) gives supplier references and quantities for **two** loggers.

## Assembly

![Exploded Compact assembly showing the enclosure, electronics and battery](enclosure/images/exploded-assembly.png)

1. Inspect the two fitted inserts. Place the seven nuts in the roof recesses. Mount the OLED with the four short M2 screws and connect the Qwiic cable to J8.
2. Attach the PCB from its bare underside with the three M2 × 12 mm screws. Keep the display cable clear of the button, antenna and battery wiring.
3. Tape the battery flat in the tray with its leads leaving the left short edge toward USB. Seat the guard on its four ledges. Route the leads through the recessed channel and check J2 before connecting. Pin 1 is red (positive), pin 2 yellow (thermistor), and pin 3 black (ground).
4. Close the halves with the two M3 screws from the tray side. Check the button, switch and card ejection, then insert the microSD card. Refer to the [exploded view](enclosure/images/exploded.png) for part orientation.

[Detailed enclosure and assembly notes](enclosure/assembly-notes.md)

## Flash the firmware

1. Connect the Compact to the computer with a USB-C data cable. Switch the logger on. Close any serial monitor and disconnect the viewer.
2. Open a PlatformIO terminal at the **repository root**. Use `pio device list` to identify the logger’s port. Replace `COM7` below with that port and run the command.

   ```sh
   pio run -d compact/firmware -e mould_logger_compact -t upload --upload-port COM7
   ```

3. Wait for **SUCCESS** and let the logger restart. Open the shared viewer, connect and confirm the **Compact settings** heading. Follow the test run through to a downloaded CSV. [PlatformIO setup and bootloader recovery](../README.md#flash-the-firmware) · [Real-logger test run](../README.md#check-the-viewer-with-a-real-logger)

# Smart Mould Logger · Original

The largest logger adds external temperature and strain inputs, an OLED and removable microSD storage.

[Compare the devices](../README.md#compare-the-devices) · [Enclosure and print files](enclosure/print/) · [PCB manufacturing files](pcb/manufacturing/) · [Firmware](firmware/)

## Parts to order

Quantities are for one Original. For PCB assembly, use the Gerber and drill ZIP, bill of materials and component placements from the linked manufacturing folder.

| Quantity | Item |
| --- | --- |
| 1 | Assembled Rev D four-layer, 1.6 mm logger PCB. Confirm the via-in-pad process with the fabricator. |
| 1 set | Print the base, lid, battery guard and record button. Specify PA11-HP for the base and order 10 flanged M3 inserts fitted from the underside. Attach the [insert drawing](enclosure/print/Base-M3-inserts-drawing.pdf) to the base order. |
| 1 each | Akyga AKY0833 protected 560 mAh pack, pack-compatible 36 × 24 × 0.3 mm adhesive pad, protective lead sleeve and narrow cable tie. |
| 1 set | Adafruit 326 OLED (STEMMA QT revision), JST PHR-8 housing, 7 SPH-002T-P0.5S contacts and 7 flexible leads. |
| 1 set | 4 × M2 × 5 mm OLED screws, 4 × M3 × 10 mm countersunk guard screws, 2 × M3 × 14 mm pan-head PCB screws and 4 × M3 × 25 mm countersunk lid screws. |
| As required | Up to 2 Type T probes, 1 three-wire 350 Ω quarter-bridge strain gauge with suitable adhesive, and 2 cable ties for external leads. |
| 1 each | FAT32 microSD card and USB-C data cable. |

See the [complete one-logger BOM](parts/bill-of-materials.csv) for part numbers and fastener head limits.

## Assembly

![Exploded Original assembly showing the enclosure, electronics and battery](enclosure/images/exploded-assembly.png)

1. Check all ten inserts against the drawing. Configure the OLED for SPI by opening its J1 and J2 jumpers. Build the seven-wire J8 harness from the [schematic](pcb/schematics.pdf), leaving cavity 8 empty. Mount the OLED in the lid.
2. Bond the battery to the tray with its protected end toward the cable anchor. Sleeve the leads, secure them at the anchor and route them outboard of the guard and rear PCB posts. Fit the guard with the four short countersunk screws.
3. Verify J2 polarity before mating the plug. Pin 1 is black (ground), pin 2 yellow (thermistor), and pin 3 red (positive). Seat the PCB, fit the two rear pan-head screws and connect the OLED loom.
4. Seat the record button in the lid and close the case with the four long countersunk screws. Check button travel, switch access and cable clearance. Fit the microSD card. For external instruments, follow the [terminal wiring diagram](enclosure/images/terminal-wiring.png).

[Detailed enclosure and assembly notes](enclosure/assembly-notes.md)

## Flash the firmware

1. Connect the Original to the computer with a USB-C data cable. Switch the logger on. Close any serial monitor and disconnect the viewer.
2. Open a PlatformIO terminal at the **repository root**. Use `pio device list` to identify the logger’s port. Replace `COM7` below with that port and run the command.

   ```sh
   pio run -d original/firmware -e mould_logger_revb -t upload --upload-port COM7
   ```

3. Wait for **SUCCESS** and let the logger restart. Open the shared viewer, connect and confirm the **Original settings** heading. Follow the test run through to a downloaded CSV. [PlatformIO setup and bootloader recovery](../README.md#flash-the-firmware) · [Real-logger test run](../README.md#check-the-viewer-with-a-real-logger)

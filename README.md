# SmartMould Data Logger

Rev D is an ESP32-S3 data logger for two Type T thermocouples, one three-wire 350 Î© strain gauge, acceleration, air temperature and humidity. The paired PCB and printable enclosure use a directly accessible board-mounted power switch.

![Rev D enclosure and terminal wiring](Enclosure/RevD-Slim/Terminal-wiring.png)

- [KiCad project](PCB/MouldLogger-RevD/MouldLogger-RevD.kicad_pro) and [schematic PDF](PCB/MouldLogger-RevD/MouldLogger-RevD.pdf)
- [Rev D-I5 enclosure print files and insert drawing](Enclosure/RevD-Slim/M3-insert-option/JLC3DP-upload-Rev-D-I5) and [matching fastener and assembly guide](Enclosure/RevD-Slim/M3-insert-option/Assembly.md)
- [Original Rev D assembly and wiring](Enclosure/RevD-Slim/Assembly.md)
- [Printable parts and rotatable models](Enclosure/RevD-Slim)
- [JLCPCB quote files and order settings](PCB/MouldLogger-RevD/Assembly-quote)
- [Bill of materials](Enclosure/RevD-Slim/Logger-RevD-BOM.csv)
- [PlatformIO firmware and USB/Bluetooth viewer](Code/AccelBench). The Rev D PCB uses the `mould_logger_revb` firmware environment.

## Download a saved run

1. Flash the current firmware. From `Code/AccelBench` on the Rev D logger, run `pio run -e mould_logger_revb -t upload`. Close the serial monitor after flashing.
2. From the same directory run `python -m http.server 8000 --bind 127.0.0.1 --directory viewer`. Open `http://localhost:8000` in desktop Edge or Chrome.
3. Switch the logger on, attach a USB data cable, select **Connect USB** and choose its serial port. USB power can charge the battery during transfer. After cooler use, first let the Akyga cell warm to at least 10 °C before connecting USB.
4. Stop the recording you want to download. Under **Saved runs**, select **Refresh**, choose the run, select **View run**, then **Download CSV**. Earlier completed runs can also be retrieved while a new run is recording.

For cable-free downloads, open the viewer in a Web Bluetooth-capable browser over HTTPS or localhost, select **Connect Bluetooth**, and choose **Smart Mould**. Use the same saved-run controls. The logger uses USB serial or Bluetooth LE for file transfer.

Both firmware targets build in PlatformIO. USB and Bluetooth file retrieval have been checked with simulated transports. First-article testing on the assembled Rev D logger is pending.

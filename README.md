# SmartMould logger

Rev D is an ESP32-S3 data logger for two Type T thermocouples, one three-wire 350 Ω strain gauge, acceleration, air temperature and humidity. The paired PCB and printable enclosure use a directly accessible board-mounted power switch.

![Rev D enclosure and terminal wiring](Enclosure/RevD-Slim/Terminal-wiring.png)

- [KiCad project](PCB/MouldLogger-RevD/MouldLogger-RevD.kicad_pro) and [schematic PDF](PCB/MouldLogger-RevD/MouldLogger-RevD.pdf)
- [Rev D-I5 enclosure print files and insert drawing](Enclosure/RevD-Slim/M3-insert-option/JLC3DP-upload-Rev-D-I5) and [matching fastener and assembly guide](Enclosure/RevD-Slim/M3-insert-option/Assembly.md)
- [Original Rev D assembly and wiring](Enclosure/RevD-Slim/Assembly.md)
- [Printable parts and rotatable models](Enclosure/RevD-Slim)
- [JLCPCB quote files and order settings](PCB/MouldLogger-RevD/Assembly-quote)
- [Bill of materials](Enclosure/RevD-Slim/Logger-RevD-BOM.csv)
- [Existing PlatformIO firmware and serial viewer](Code/AccelBench). The project includes Nano ESP32 and custom logger build environments. Rev D changes are mechanical and the switch pinout is preserved. Firmware operation on assembled Rev D hardware has yet to be verified.

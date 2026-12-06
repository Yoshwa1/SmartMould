# Mini B hardware

## Current BAK 165 mAh assembly

The LP-402025-IS-3 connects through a three-way PicoBlade inline harness. Battery power goes directly to J2 pads 1 and 3. The factory NTC connects to the [USB-powered adapter](battery-adapter/SmartMould-Battery-Adapter.kicad_pro). Its hardware window output connects to J2 pad 2 and the BQ24074 TS input. The adapter occupies a 17 × 13 mm compartment alongside the plug. Use the [BAK wiring, enclosure and test procedure](../enclosure/Assembly.md) for this build.

## Earlier E-flite 300 mAh fit review

The EFLB3001S25 was considered for the original Mini B. A preliminary body envelope of 46 × 19 × 5.7 mm combines the largest dimensions from two suppliers. The original clear pocket measured 37.5 × 16.4 × 4.75 mm to the underside of the guard. The candidate exceeded it by 8.5 × 2.6 × 0.95 mm before assembly clearance. [Wheelspin measurement](https://wheelspinmodels.co.uk/i/300mah-1s-3.7v-25c-lipo-battery-266029/) · [Astra dimensions](https://www.astramodel.cz/en/catalog/e-flite/e-flite-lipo-battery-3-7v-300mah-25c-p46578.html)

Horizon specifies charging its RC batteries outside the model. The published instructions support a removable pack with an external charger. The present PCB and printed enclosure are for the earlier three-wire pack specification. An E-flite removable-pack revision would need access to the connector, a hardware means to prevent USB from charging the installed pack, and discharge and fault protection. Integrated USB charging requires a pack specified for charging in the finished device or application-specific guidance from the manufacturer. [Horizon battery instructions](https://assets.horizonhobby.com/on/demandware.static/-/Sites-horizon-master/default/dw75ace54e/Manuals/54892_Lithium_Battery_Safety.pdf)

## Board

41 × 20.1 × 1.6 mm, four layers, both sides assembled. U7 is the XTSD04GLGEAG on a 3.3 V one-bit SDMMC bus. Pin 1 DAT2, 2 DAT3, 3 CLK, 4 GND, 5 CMD, 6 DAT0, 7 DAT1 and 8 VDD. The 8 × 6 mm LGA replaces the removable socket. D2 is the front status LED, driven by GPIO21 through 1 kΩ. USB and Bluetooth carry saved runs.
The regulator, USB traces and pack charge/temperature limits require first-article verification. See the parent README for dimensions, charge setting and pack requirements. U7's land pattern uses dimensions from Adafruit's SPI Flash SD Card design under CC BY-SA 3.0. License in Logger.pretty.

## One-button power control

The LTC2954ITS8-1 (U8) runs from SYS. SW2 grounds PB. INT drives GPIO39 and R13 pulls INT up to switched 3V3. EN drives REG_EN and R9 pulls it up to SYS. R36 pulls KILL up to switched 3V3 during boot. GPIO4 pulls KILL low after the run closes and storage unmounts. C29 bypasses VIN. The 470 nF ONT capacitor gives about 3 s nominal wake qualification. The 4.7 µF PDT capacitor gives about 30 s forced-off recovery. The 100 kΩ enable pull-up draws about 40 µA at 4 V while off in addition to controller, charger and gauge currents.

The TSOT-23-8 land width is 0.45 mm on 0.65 mm pitch. Check solder lands with the assembler and timer thresholds on the first article. Test the final CSV after a 500 Hz shutdown, standby shutdown on battery and USB, off-state charging and storage failure indication. [Analog Devices datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/2954fb.pdf)

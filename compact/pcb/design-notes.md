# Smart Mould Logger · Compact Rev B

Four-layer PCB, 57.2 × 36.5 mm including the vented sensor tab. Parts mount on the top. The back silkscreen identifies the board as Smart Mould Logger and carries Josh Ryley's name. The 3.7 V BAK LP-443440-1S-3 has a 5264 three-position plug, protected cell and 10 kΩ NTC. J2 is a Molex 22-05-7035 (5268-03A) 2.50 mm right-angle through-hole header. The 250 mA charger setting is below the pack's 280 mA standard and 560 mA maximum charge currents. Firmware and the J8 I²C OLED interface carry over.

| J2 contact | Lead | Net |
| --- | --- | --- |
| 1 | Red | BAT_1S |
| 2 | Yellow | PACK_NTC, to charger TS |
| 3 | Black | GND |

Polarity follows the pack drawing (red on the left with the terminal windows visible and wires down), matched against the Molex cavity-number drawing. Verify the supplied pack on first assembly. [BAK pack drawing and ratings](https://www.farnell.com/datasheets/1666649.pdf) · [Molex cavity numbering](https://media.distrelec.com/Web/Downloads/_d/wg/5037-5043_eng_dwg.pdf) · [Header](https://www.molex.com/en-us/products/part-detail/0022057035)

Upload all three Rev B files from [Assembly-quote](manufacturing) for a 4-layer, 1.6 mm, single-design PCB with **top-side Standard assembly including through-hole J2**. Verify all 58 fitted references at parts matching. J2 uses C185225, with the placement origin at its middle pin and 90° library rotation. The SHT45 sits on the short front tab. Check pin 1 and the side-entry direction in the assembly preview. Fresh KiCad ERC, DRC and schematic parity checks passed, with no unconnected pads. The fabrication archive includes independent PTH and NPTH drills and the bottom silkscreen.

First-article checks include power polarity, charge current, charge inhibition outside 0–45 °C, sensor readings, USB transfer, radio range and vibration. The pack is rated for discharge from −20 to +60 °C; usable recording time at −10 °C requires measurement. [Enclosure and fit](../enclosure/assembly-notes.md) · [UK parts for two loggers](../parts/uk-shopping-list.md)

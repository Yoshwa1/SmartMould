# Rev D JLCPCB quote

The current ZIP, BOM and CPL are the matched Akyga AKY0833 PicoBlade revision. Replace all three files in any earlier JST-based quote.

1. Upload [the Gerber and drill ZIP](RevD-Gerbers-and-drills.zip) to the PCB quote page.
2. Select FR-4, 4 layers, 82 × 60 mm, 1.6 mm thickness, one design, Single PCB and Industrial/Consumer electronics. For the first prototype quote, use 5 PCBs. Purple solder mask and white silkscreen are suitable. Leave the selected FR4 TG135 material if offered. Choose ENIG for a flat finish on the fine-pitch pads.
3. Under advanced options, select **Epoxy-Filled & Capped** for via covering and **Confirm production files**. Ask the CAM engineer to verify the treatment described below.
4. Enable PCB Assembly and quote 2 populated boards if offered. Use the top side and include through-hole assembly. Use Standard PCBA if needed for colour, process or sourcing. Let JLCPCB add tooling rails and fiducials as required for their assembly line.
5. Upload [PCB-BOM.csv](PCB-BOM.csv) and [CPL.csv](CPL.csv). The BOM has 34 distinct manufacturer part numbers and a JLCPCB code for each. The placement file has 82 top-side designators, including the through-hole connectors. In the placement preview confirm U2 pin 1, USB-C and microSD at the side edge, both WAGO wire openings facing out, Molex 53261-0371 J2 (C293630) facing the rear edge and the SW1 actuator facing out through the front.
6. Review stock and obtain a sourcing price and lead time for any unavailable parts. Check availability against the current BOM when uploading.

## Manufacturing remark to paste into the quote

Please quote fully populated Rev D boards, including through-hole assembly for J3, J5 and J8 and surface-mount assembly for J2. Populate all board connectors and switches. Confirm epoxy filling, planarisation and copper capping of the twelve 0.20 mm plated thermal holes in ESP32 module U4 pad 41. These holes are represented as footprint pads in KiCad. The board also uses 0.30 mm routing vias. Keep connector pin and locating holes open. Please return the production files and assembly placement preview for approval.

R18, R19 and R20 require 350 Ω precision bridge completion resistors. The selected Y1636350R000T9W is 0603, ±0.01%, ±0.2 ppm/°C, JLCPCB C4240943. Please quote sourcing and lead time for all three per populated board and identify any proposed substitution before assembly. An omitted resistor leaves the strain channel incomplete.

[JLCPCB via options](https://jlcpcb.com/help/article/pcb-via-covering) · [Assembly order steps](https://jlcpcb.com/help/article/how-do-i-place-a-pcba-order) · [Global sourcing](https://jlcpcb.com/help/article/how-to-use-jlcpcb-global-sourcing-parts-service)

The keyed AKY0833 plug carries black/ground on J2-1, yellow/NTC on J2-2 and red/battery positive on J2-3. Check the first pack at its connector before mating. [Akyga pack drawing, page 5](https://elektronik.ropla.eu/pdf/stock/aky/aky0833.pdf#page=5) · [Molex receptacle cavity numbering](https://www.molex.com/content/dam/molex/molex-dot-com/products/automated/en-us/salesdrawingpdf/510/51021/510210300_sd.pdf) · [Molex right-angle header](https://www.molex.com/en-us/products/part-detail/0532610371)

## Placement preview

CPL.csv uses JLC part-specific origins and rotations. A fresh KiCad position export alone will lose the corrections. Corrected origins are used for J1, J2, J3, J5, J7, J8, SW1 and U4. Corrected rotations are used for D1, J8, U3, U5, U7, U8 and U9. The four-pole and three-pole WAGO footprints each use two solder pins per electrical terminal.

When replacing an earlier CPL, start from the new file without carrying over manual placement adjustments. Check U4 castellations, J8 pin 1, WAGO drill pairs, SW1 locating pegs and IC pin 1 in the refreshed preview. Request placement confirmation before assembly.

For a prototype without strain sensing, deselect R18, R19 and R20 in parts matching and specify that only these three positions are intentionally unpopulated. Use that instruction in place of the fully populated order remark above.

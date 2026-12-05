# Rev D JLCPCB quote

1. Upload [the Gerber and drill ZIP](RevD-Gerbers-and-drills.zip) to the PCB quote page.
2. Select FR-4, 4 layers, 82 × 60 mm, 1.6 mm thickness, one design, Single PCB and Industrial/Consumer electronics. For the first prototype quote, use 5 PCBs. Purple solder mask and white silkscreen are suitable. Leave the selected FR4 TG135 material if offered. Choose ENIG for a flat finish on the fine-pitch pads.
3. Under advanced options, select **Epoxy-Filled & Capped** for via covering and **Confirm production files**. Ask the CAM engineer to verify the treatment described below.
4. Enable PCB Assembly and quote 2 populated boards if offered. Use the top side and include through-hole assembly. Use Standard PCBA if needed for colour, process or sourcing. Let JLCPCB add tooling rails and fiducials as required for their assembly line.
5. Upload [PCB-BOM.csv](PCB-BOM.csv) and [CPL.csv](CPL.csv). The BOM has 34 distinct manufacturer part numbers and a JLCPCB code for each. The placement file has 82 top-side designators, including the through-hole connectors. In the placement preview confirm U2 pin 1, USB-C and microSD at the side edge, both WAGO wire openings facing out, J2 facing the rear edge and the SW1 actuator facing out through the front.
6. Review stock and obtain a sourcing price and lead time for any unavailable parts. JLCPCB's catalogue listed 33 of 34 selections in stock at the check on 5 December 2026. Stock and allocation can change when the files are uploaded.

## Manufacturing remark to paste into the quote

Please quote fully populated Rev D boards, including through-hole assembly for J2, J3, J5 and J8 and all board connectors and switches. Confirm epoxy filling, planarisation and copper capping of the twelve 0.20 mm plated thermal holes in ESP32 module U4 pad 41. These holes are represented as footprint pads in KiCad. The board also uses 0.30 mm routing vias. Keep connector pin and locating holes open. Please return the production files and assembly placement preview for approval.

R18, R19 and R20 require 350 Ω precision bridge completion resistors. The selected Y1636350R000T9W is 0603, ±0.01%, ±0.2 ppm/°C, JLCPCB C4240943. Please quote sourcing and lead time for all three per populated board and identify any proposed substitution before assembly. An omitted resistor leaves the strain channel incomplete.

[JLCPCB via options](https://jlcpcb.com/help/article/pcb-via-covering) · [Assembly order steps](https://jlcpcb.com/help/article/how-do-i-place-a-pcba-order) · [Global sourcing](https://jlcpcb.com/help/article/how-to-use-jlcpcb-global-sourcing-parts-service)

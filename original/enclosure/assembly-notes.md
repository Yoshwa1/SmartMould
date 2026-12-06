# Rev D-I5 insert assembly

Use all four STL files from the print folder together. The base, lid and battery guard have matching hole positions. The Rev D PCB and record button fit this revision.

## JLC3DP order

Select PA11-HP nylon for the base. On the base line select Thread Yes, Threaded Insert, Type 3 ELH1-M3*5.8*0.56-HD5.56, quantity 10 per base. Attach Base-M3-inserts-drawing.pdf to that line. Select Thread No for the lid, battery guard and record button. The supplier installs the flanged inserts from the exterior underside. All ten machine screws enter from the interior or lid side.

| Drawing locations | Joint | Machine screws |
| --- | --- | --- |
| A, B | Front lid and PCB | 2 × M3 × 25 mm, 90° countersunk |
| C, D | Rear PCB | 2 × M3 × 14 mm, pan head |
| E–H | Battery guard | 4 × M3 × 10 mm, 90° countersunk, head diameter up to 6.2 mm |
| I, J | Rear lid | 2 × M3 × 25 mm, 90° countersunk |

Countersunk screw lengths include the head. Pan-head length is measured under the head. The OLED mounting uses the original M2 fasteners.

## Assembly

Bond the AKY0833 pack to the flat tray with a pack-approved 36 × 24 × 0.3 mm pad suitable for the wrapper, nylon and cooler temperature. The 44.3 × 32.8 mm pocket allows 0.9 mm on each side of the maximum 42.5 × 31 mm pack. Orient its protected end toward the cable anchor, with the wire exit toward the switch side. The pad restrains the pouch in normal use. Rounded stops and the guard limit travel. Keep the pouch free of screw and cable-tie pressure.

The underside of the guard sits 9.2 mm above the base exterior. Above the 2 mm floor and 0.3 mm pad this leaves 6.9 mm for the pouch. At 5.5 mm pack thickness plus the supplier's maximum 10% expansion, 0.85 mm nominal clearance remains. Seat all four guard screws flush. Fit the PCB to the 13.4 mm posts.

Route the leads over the tie anchor and outboard of the right guard and rear PCB posts. Rise behind the board edge and turn forward into J2. Allow a relaxed bend at both ends and secure the sleeved bundle at the anchor. Mate the plug before seating the PCB. The nominal paths from pack exit to plug wire entry are 74.1–74.8 mm against 80 mm factory leads. Dress the remaining length along the outer wall. J2-1 is black/ground, J2-2 yellow/NTC and J2-3 red/battery positive. Check pack polarity at the plug before first connection.

![Akyga lead routing and J2 detail](images/battery-cable-route.png)

[Rotatable cutaway model](images/battery-cable-route.glb) · [Akyga pack drawing, page 5](https://elektronik.ropla.eu/pdf/stock/aky/aky0833.pdf#page=5)

The base measures 87.4 × 73.2 × 24.4 mm. The lid reaches 26.8 mm above the underside and the closed WAGO levers reach a nominal 27.75 mm. The PCB and lid both sit 1.4 mm lower than Rev D-I4. Fit the matched base and guard. All ten inserts retain the same installation profile and locations. With nominal screws, the guard screw tips are 0.8 mm inside the exterior, the rear PCB screw tips 1.0 mm and the lid screw tips 1.8 mm. Confirm actual screw lengths, seating, wire slack and pack retention on the first print before cold or vibration testing.

# Rev D slim logger

Use the Rev D PCB and these four printed parts together. The shell measures 87.4 × 72.0 × 28.2 mm. The closed WAGO levers reach 29.15 mm above the base. Including the nominal 0.7 mm switch projection, depth is 72.7 mm. The switch body and mounting pegs move 4.9 mm toward the edge of the board. The native C&K actuator projects 2.7 mm past the PCB. Check both detents and fingertip access with the first print.

## Connecting the sensors

Face the WAGO wire openings with the lid up and the power switch on your left. Read the terminals from left to right.

| Block | First terminal | Second | Third | Fourth |
| --- | --- | --- | --- | --- |
| J5 strain gauge | EXC · 3.3 V | SENSE | RET · bridge return | |
| J3 Type T thermocouples | 2+ | 2− | 1+ | 1− |

The single lead from one end of the 350 Ω gauge goes to EXC. The two wires attached to the other end go separately to SENSE and RET. With the gauge unplugged, a meter reads only lead resistance between those two wires and roughly 350 Ω from either to the single lead. RET connects to the bridge completion resistor. Use the thermocouple manufacturer's polarity markings for each probe.

The lettering is recessed 0.45 mm. The 3D view illustrates optional contrasting paint in the grooves.

## Printing and fasteners

Print one base, lid, battery guard and record button. The STL files are oriented for printing. Use 0.2 mm layers and at least three perimeters as a starting point. Clean the guide slots and countersinks and chase the pilot holes in a bare print. Support the port lintels and the plunger flange if needed. Avoid rough surfaces or sharp edges in the pack pocket.

| Position | Fasteners |
| --- | --- |
| Under-cover battery retention | Four M2.5 × 6 mm, 90° countersunk, flush with printed cover |
| PCB at antenna end | Two M3 × 6 mm pan-head screws |
| Front lid and PCB together | Two M3 × 18 mm, 90° countersunk screws through the lid sleeves and PCB |
| Rear lid | Two M2.5 × 8 mm, 90° countersunk screws |
| OLED | Four M2 × 5 mm screws, head diameter at most 3.8 mm and head height at most 1.6 mm |

## Battery retention

1. Measure the wrapped pack, its protection circuit and lead exit. Use a pack-manufacturer-approved mounting pad compatible with the wrapper, printed floor and cooler temperature. The model allows a **42 × 26 × 0.3 mm pad** between the flat floor and underside of the pack. Follow its application, dwell and removal instructions. Confirm that this pad and the available expansion space suit the chosen pack. The pad is a required separate assembly part.
2. Centre the pack in the **51.8 × 35.8 mm** tray with the leads exiting right. The bonded pad restrains movement. Rounded tray stops provide secondary lateral restraint. Protect the insulated lead bundle with sleeving at the printed tie anchor and fit a narrow cable tie around the sleeve. Leave a relaxed loop at the pack exit. Follow [the battery routing drawing](Battery-cable-route.png). Continue rearward beside the guard below the PCB, then rise behind the board on the inboard side of the rear-right lid screw. Turn forward into the rear-facing Molex 53261-0371 at J2. The Akyga AKY0833 plugs in directly. Pin 1 is ground (black), pin 2 is the thermistor (yellow) and pin 3 is battery positive (red). The cable drawing illustrates the route with the previous header. Mate it with the PCB lifted before seating the board. Verify polarity by cavity number.
3. Install the smooth full-width insulating cover on its four hard stops. The guard underside is 10.6 mm above the external floor datum. With the 2 mm floor, 0.3 mm pad and 7 mm pack, this leaves **1.3 mm of pouch headroom**. Check that the posts take the screw load and the cover clears the pouch and leads. All four screw heads must sit flush. Keep the actual pack's specified expansion allowance.
4. Fit an inert pack-size dummy before the first powered test. Check that the PCB sits level on all four posts without touching the cover. The modeled minimum from the guard top to a PCB feature above it is **0.795 mm**. Inspect actual solder tails, flush heads and any clipped leads. A board that rocks or touches the cover needs correction before the battery is fitted.

[General pouch-pack integration guidance, VARTA design tips](https://www.varta-ag.com/fileadmin/varta_storage/downloads/products/power/cellpac-blox/Technical_Handbook_CellPac_BLOX_Rev.2.0.pdf#page=27)

## Board, switch and lid

Angle the board slightly, guide the SW1 actuator through the front opening, then seat the PCB. Fasten only the two antenna-end PCB holes at this stage. Keep the front pair clear for the lid screws. Mount the OLED face-up against the lid posts and solder short low-profile signal wires. Install the record plunger from inside. Keep the J2 bend inside the rear cavity. Dress the J8 cable towards its lid relief. Check the mated plugs and wire bends with the actual harnesses. Fit the lid gently, checking that the front sleeves land on the PCB mounting rings. Tighten the two front M3 screws and two rear M2.5 screws only until seated.

Verify the slider reaches both positions, SW2 actuates without preload, the microSD ejects, USB inserts fully and all seven WAGO levers are operable. Use the right-wall tie slots for the external cables. 


## Verification

All four STLs passed watertightness, winding and positive-volume checks. The case clears a nominal switch envelope at both travel limits. The GLB uses an approximate switch body and actuator. Printed access, tolerance, cold retention and vibration performance still require a physical trial.

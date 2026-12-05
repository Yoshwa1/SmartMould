"""Nominal fit checks in the millimetre coordinates used by enclosure.py."""
import numpy as np
from manifold3d import Manifold as M
from enclosure import tray, upper, guard, box
base, lid, shield = tray(), upper(), guard()
# Top side is at 15.1 mm. The tail protrudes 3.5 - 1.6 below the laminate.
tails = [box(28.4,y-.4,11.6,.8,.8,1.9) for y in (28.3,30.8,33.3)]
# Housing and mated plug conservative rectangular envelopes (Molex 5268 print).
header = box(22.2,25.85,15.1,7.9,9.9,4.9)
plug = box(17.2,26.35,15.1,5,8.9,4.9)
sensor = box(19.25,36.65,15.1,1.5,1.5,.6)
tab = box(17,36.5,13.5,6,2.5,1.6)
cell = box(10.95,2,3,42,35,4.4)
# Polyline estimates wire length and bend space. The tube is swept conservatively
# using a sphere hull per segment. Wires and their actual bend radii need a trial.
wire_path=np.array([(10.95,19.5,5),(7,19.5,5),(3.5,26.5,6.4),(1.3,27.5,7),(1.3,27.7,15.8),
                    (3.7,29.7,18),(8,30.2,18),(13,30.8,17.7),(17.2,30.8,17.55)])
wire = M()
for a,b in zip(wire_path,wire_path[1:]):
    ends=[M.sphere(.75,16).translate(tuple(v)) for v in (a,b)]
    wire += M.batch_hull(ends)
for name,part in [('cell',cell),('J2 housing',header),('mated plug',plug),
                  ('sensor',sensor),('sensor tab',tab),('harness',wire)]+[('tail',t) for t in tails]:
    for label,other in [('tray',base),('upper',lid),('guard',shield)]:
        overlap=(part^other).volume()
        assert overlap<1e-5,(name,label,overlap)
assert (sensor^plug).volume()<1e-5
length=np.linalg.norm(np.diff(wire_path,axis=0),axis=1).sum()
assert length < 47, length
print(f'Nominal lead path {length:.1f} mm; pack wire specification 50 +/- 3 mm.')


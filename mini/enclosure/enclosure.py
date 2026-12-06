"""Mini BAK assembly in PCB millimetres. Requires manifold3d, trimesh and numpy."""
from itertools import combinations
from pathlib import Path
import numpy as np
import trimesh
from manifold3d import Manifold, Mesh

out = Path(__file__).resolve().parent

def box(x, y, z, length, width, height):
    return Manifold.cube((length, width, height)).translate((x, y, z))

floor, guard_z, board_z, seam = .8, 5.55, 8.2, 7.05
tray = box(-1.15, -1.55, 0, 49.2, 23.2, seam)
tray -= box(-.15, -.75, floor, 47.37, 21.60, seam)
# Retain the pack ends, support the cover independently and leave a lead exit.
for x in (18.20, 46.50):
    for y in (-.76, 17.12):
        tray += box(x, y, floor-.01, .70, 3.75, guard_z-floor+.01)
# Adapter rests on two insulating rails. Stops leave room for the 3-way plug.
for y in (.30, 12.25):
    tray += box(.20, y, floor-.01, 17.45, .85, .36)
# Widen the stops away from the adapter. Tie the USB-end stop into the wall.
for x in (-.80, 17.75):
    tray += box(x, .12, floor-.01, .95, 13.45, 1.65)
for y in (-.75, 13.51):
    tray += box(.10, y, floor-.01, 17.75, .75, 1.65)
# Reuse end snaps from the original control lid.
for y in (2.0, 15.7):
    for x, nose in [(-.72, -1.02), (47.18, 47.68)]:
        tray -= box(x-.12, y-.18, 3.65, .82, 2.72, 3.45)
        tray -= box(nose-.09, y-.16, 4, .56, 2.67, .94)

guard = box(.55, -.54, guard_z, 46.40, 21.18, .65)
# Route the four adapter connections up beside the USB end.
guard -= box(.50, 1, guard_z-.10, 5.8, 12.2, 1)
for x in (5, 22, 39):
    for y in (-.1, 19.60):
        guard += box(x, y, guard_z+.64, 1.6, .63, board_z-guard_z-.64)
# Anti-lift feet meet the adapter's unpopulated long-edge strips.
for x in (7.3, 12.3):
    for y in (-.50, 13.10):
        guard += box(x, y, 2.95, 1.10, 1.00, guard_z-2.95+.01)
# Extra supports at the USB end keep the thin separator out of the adapter bay.
for y in (-.53, 19.80):
    tray += box(.58, y, floor-.01, 1.2, .74, guard_z-floor+.01)

original = trimesh.load_mesh(out / 'source' / 'control-lid.stl')
lid = Manifold(Mesh(original.vertices.astype(np.float32),
                    original.faces.astype(np.uint32))).mirror((0,1,0))
for y in (-1.55, 20.65):
    lid += box(-1.15, y, seam, 49.2, 1, 1)

# Open all three slots outwards, preserving the spring tab and its actuator.
slot = .60
# Match the inherited STL's single-precision coordinates at the shared faces.
button_left, button_right, button_tip, button_root = np.array(
    [9.01, 12.35, 2.71, 8.45], dtype=np.float32).astype(float)
for x in (button_left-slot, button_right):
    lid -= box(x, button_tip-slot, 14.55, slot, button_root-button_tip+slot, 1)
lid -= box(button_left-slot, button_tip-slot, 14.55,
           button_right-button_left+2*slot, slot, 1)

parts = {'Tray':tray, 'Battery-cover':guard, 'Lid':lid}
# Conservative rectangular fit envelopes. Adapter parts terminate inside the
# rail footprint; reserve 1.65 mm above its populated face. Plug faces across bay.
adapter = box(.45,.3,1.15,17,13,1.60) + box(.85,.70,2.75,16.2,12.2,1.65)
plug = box(2,14.4,.85,14.5,5.9,4.2)
pack = box(19.20,-.45,floor,27,21,4.3)
board = box(0,0,board_z,41,20.1,1.6)
solids = dict(parts, adapter=adapter, connector=plug, pack=pack, board=board)
for (a, first),(b, second) in combinations(solids.items(),2):
    assert (first ^ second).volume()<.001, (a,b)
for name, solid in parts.items():
    assert len(solid.decompose()) == 1, name
    raw = solid.mirror((0,1,0)).to_mesh()
    mesh = trimesh.Trimesh(raw.vert_properties[:,:3], raw.tri_verts)
    assert mesh.is_watertight and mesh.is_volume, name
    mesh.export(out / 'print' / (name+'.stl'))
assembly = trimesh.util.concatenate([trimesh.load_mesh(out/'print'/(n+'.stl')) for n in parts])
assert np.allclose(assembly.extents, [49.2,23.2,15.3], atol=.001)
print('Assembly bounds (mm):', assembly.extents.round(2))

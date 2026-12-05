"""Build the optional insert base and reinforced guard using the parent Rev D generator."""
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
# Load an isolated copy so the original Rev D generator retains its dimensions.
import importlib.util
spec = importlib.util.spec_from_file_location("insert_geometry", HERE.parent / "enclosure.py")
rev = importlib.util.module_from_spec(spec)
spec.loader.exec_module(rev)
HEIGHT_REDUCTION = 1.4
rev.PCB_Z -= HEIGHT_REDUCTION
rev.PCB_TOP -= HEIGHT_REDUCTION
rev.SEAM -= HEIGHT_REDUCTION
rev.GUARD_UNDERSIDE -= HEIGHT_REDUCTION

CENTRES = [(8, 7.2), (71, 7.2), (8, 59.2), (71, 59.2)]

# Rear shafts pass behind the PCB. Guard shafts flank the pouch.
REAR_LID = [(27,66), (60,66)]
GUARD = [(x,y) for x in (8.5,71.6) for y in (19.3,47.1)]

def outer_profile():
    """One constant perimeter for the floor, vertical walls and lid."""
    rear = rev.rounded(0, rev.FRONT, 0, rev.WIDTH, rev.DEPTH, 1, 4)
    front = rev.rounded(0, 0, 0, rev.WIDTH, 12, 1, 1.5)
    return (rear + front).hull().slice(.5)

def insert_lid():
    lid = rev.lid(outline=outer_profile(), rear_screws=(), service_key_shift=-3)
    for x,y in REAR_LID:
        lid -= rev.cylinder(x,y,rev.SEAM-.1,1.7,rev.LID+.2)
        lid -= rev.Manifold.cylinder(1.5,1.7,3.2,circular_segments=48).translate((x,y,rev.SEAM+rev.LID-1.5))
    return lid

def insert_base():
    profile = outer_profile()
    envelope = profile.extrude(rev.SEAM)
    solid = rev.case(outline=profile, front_face=0, rear_screws=(), guard_screws=(),
                     cell_size=(42.5,31), lead_opening=(16.8,26.5))
    # Shallow finger recess exposes the native actuator at both travel stops.
    solid -= rev.box(8.5,-.1,rev.PCB_TOP-2,17,1.5,9)
    for x, y in CENTRES:
        solid += rev.cylinder(x,y,0,6.1,8)
        solid += rev.Manifold.cylinder(3,6.1,3.25,circular_segments=48).translate((x,y,8))
    for x,y in GUARD + REAR_LID:
        # Maintain the insert wall at the floor, then narrow the post to give
        # the cables and battery pocket clearance at their working height.
        solid += rev.cylinder(x,y,0,6.1,1.2)
        solid += rev.Manifold.cylinder(.9,6.1,5.2,circular_segments=48).translate((x,y,1.2))
        solid += rev.cylinder(x,y,2,5.2,6)
    for x,y in GUARD:
        solid += rev.Manifold.cylinder(rev.GUARD_UNDERSIDE-8,5.2,4.0,circular_segments=48).translate((x,y,8))
    for x,y in REAR_LID:
        solid += rev.Manifold.cylinder(3,5.2,2.65,circular_segments=48).translate((x,y,8))
        shaft = rev.cylinder(x,y,11,2.65,rev.SEAM-11)
        solid += shaft - rev.box(x-3,y-4,11,6,1.7,rev.SEAM-11)
    for x,y in CENTRES + GUARD + REAR_LID:
        solid -= rev.cylinder(x,y,-.1,1.7,rev.SEAM+.2)
        solid -= rev.cylinder(x,y,-.1,1.9,7.9)
        solid -= rev.cylinder(x,y,-.1,2.8,.9)
    return solid ^ envelope

def reinforced_guard():
    z = rev.GUARD_UNDERSIDE
    solid = rev.rounded(8.2,15,z,63.6,36.4,rev.GUARD_THICKNESS,3)
    for x,y in GUARD:
        solid += rev.cylinder(x,y,z,4.15,rev.GUARD_THICKNESS)
        solid -= rev.cylinder(x,y,z-.1,1.7,rev.GUARD_THICKNESS+.2)
        solid -= rev.Manifold.cylinder(1.5,1.7,3.2,circular_segments=48).translate((x,y,z+rev.GUARD_THICKNESS-1.5))
    # Ribs lie outside the cell pocket at the sides; original pouch ceiling,
    # top face and countersinks stay at their design elevations.
    for x in (9.2,68.5):
        solid += rev.rounded(x,25,rev.GUARD_UNDERSIDE-.8,2,15,.9,.8)
    # Open the exit below the right guard edge for the three factory leads.
    channel = rev.rounded(60.7,19.9,z-.1,13,6.5,.7,2)
    solid -= channel - rev.cylinder(71.6,19.3,z-.2,4.3,1)
    return solid

if __name__ == '__main__':
    rev.OUT = HERE / 'JLC3DP-upload-Rev-D-I5'
    rev.OUT.mkdir(exist_ok=True)
    base,guard,lid = insert_base(),reinforced_guard(),insert_lid()
    for a,b in [(base,guard),(base,lid),(guard,lid)]:
        assert (a^b).volume()<1e-5
    rev.export('Base-M3-inserts',base.simplify(.002))
    rev.export('Lid-M3-inserts',lid,True)
    rev.export('Battery-guard-PA11',guard)

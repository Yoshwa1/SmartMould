"""Mini B. All dimensions in mm, in top-side PCB coordinates. Run with build123d."""
from pathlib import Path
from build123d import Align, Box, Plane, Pos, export_stl
def box(x,y,z,w,d,h):
    return Pos(x,y,z)*Box(w,d,h,align=(Align.MIN,)*3)

def rim(z,h):
    outside=box(-1.15,-.6,z,49.2,21.3,h)
    inside=box(-.15,.32,z-.05,47.37,19.46,h+.1)
    return outside-inside

floor=.80
seam=7.05
board_z=8.20
roof=14.67
base=box(-1.15,-.6,0,49.2,21.3,floor)+rim(floor,seam-floor)
lid=rim(seam,roof-seam)+box(-1.15,-.6,roof,49.2,21.3,15.30-roof)
# Locating pocket and separator. The lead bundle exits at the front of the pouch.
pocket=box(1.85,1.15,floor,39.0,17.8,4.75)-box(2.6,1.85,floor-.05,37.5,16.4,5.15)
pocket-=box(1.7,6.5,floor,1.1,7.0,5.15)
base+=pocket
guard=box(2.05,1.35,5.55,38.6,17.4,.65)
# Edge columns retain the cover, with spacing for passive components under the PCB.
for x in (6.3,36):
    for y in (1.4,18.1):
        guard+=box(x,y,6.19,1.2,.55,1.84)
# The PCB drops onto perimeter lands in the base. Tabs tie each land into a wall.
for x in (5,22,39):
    for y in (-.1,19.60):
        base+=box(x,y,.75,1.6,.63,board_z-.75)
# Cut the receiver for the board in the lid, leaving a local thin wall at edge level.
pcb=box(0,0,board_z,41,20.1,1.6)
lid-=box(-.17,-.17,board_z-.06,41.34,20.44,1.83)
# Under-edge support columns pass through this lid relief.
for x in (5,22,39):
    for y in (-.1,19.60):lid-=box(x-.12,y-.12,seam-.05,1.84,.87,board_z-seam+.14)
# USB-C, status LED and SHT45 ambient ports.
lid-=box(-1.4,3.85,8.10,2.7,11.1,5.65)
lid-=box(5.1,1.1,14.55,1.8,1.8,1)
for x in (1.0,2.55,4.1):lid-=box(x,.85,14.55,.65,2.85,1)
# Flush REC flexure. The two side slots and end slot free the actuator.
for x in (8.55,12.35):lid-=box(x,2.25,14.56,.46,6.2,1)
lid-=box(8.55,2.25,14.56,4.26,.46,1)
lid+=box(10.1,3.4,14.25,1.2,1.2,.50)
# Four inward-deflecting snap tongues on the end walls. Catches stay inside the outside faces.
for rear in (False,True):
    x=47.18 if rear else -.72
    for y in (2.0,15.7):
        base-=box(x-.12,y-.18,3.65,.82,2.72,seam-3.6)
        lid+=box(x,y,3.95,.55,2.35,seam-3.89)
        # The base aperture receives the short outward-facing catch.
        nose=x+.50 if rear else x-.30
        base-=box(nose-.09,y-.16,4.0,.56,2.67,.94)
        lid+=box(nose,y,4.16,.35,2.35,.60)
cell=box(2.85,2.05,floor,37.0,16.0,4.3)
def overlap(a,b):
    common=a.intersect(b)
    return 0 if common is None else sum(s.volume for s in common.solids())
for name,a,b in [('tray/lid',base,lid),('tray/cover',base,guard),('lid/cover',lid,guard),
                 ('pouch/tray',cell,base),('pouch/cover',cell,guard),('pcb/tray',pcb,base),('pcb/lid',pcb,lid)]:
    assert overlap(a,b)<.001,(name,overlap(a,b))
out=Path(__file__).resolve().parent
for name,part in [('Tray',base),('Lid',lid),('Battery-cover',guard)]:
    assert len(part.solids())==1,(name,len(part.solids()))
    bounds=part.bounding_box()
    assert bounds.min.X>=-1.1501 and bounds.max.X<=48.0501
    assert bounds.min.Y>=-.6001 and bounds.max.Y<=20.7001
    assert bounds.min.Z>=-.0001 and bounds.max.Z<=15.3001
    if name == 'Lid': export_stl(part.mirror(Plane.XZ),str(out/'control-lid.stl'))
print('Overall envelope 49.20 x 21.30 x 15.30 mm. Three connected solids; nominal assembly checks passed.')

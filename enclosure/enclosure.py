"""UK battery revision. Main shell with local cell and wire pockets. Input XY follows the top-side KiCad drawing (Y down).
All dimensions in mm. The two printable solids are mirrored to physical CAD Y.
"""
from pathlib import Path
import json
import numpy as np
import trimesh
from manifold3d import Manifold as M, CrossSection
OUT=Path(__file__).resolve().parent/'Quote'
SEAM,PCB,ROOF,TOP=11.8,13.5,24,26
INSERTS=((4.8,4.8),(63.95,34.45))
BOARD=((5.7,25.3),(13.2,5.5),(55.7,34.3))
def box(x,y,z,w,d,h):
    return M.cube((w,d,h)).translate((x,y,z))
def post(x,y,z,r,h):
    return M.cylinder(h,r,circular_segments=72).translate((x,y,z))
def shape(x,y,z,w,d,h,r):
    return CrossSection.square((w-2*r,d-2*r)).offset(r,circular_segments=64).extrude(h).translate((x+r,y+r,z))
def shell(z,h):
    return shape(-2.5,-2,z,71,43.6,h,3.5)
def inside(z,h):
    return shape(2,2,z,64.5,35,h,1.5) + shape(-.5,25.8,z,7,4,h,1) + shape(16.6,33,z,8.8,6.6,h,1)
def tray():
    part=shell(0,SEAM)-inside(2,SEAM)
    for x,y in INSERTS:
        part+=post(x,y,0,4.3,SEAM)
        if x<10:
            part+=box(1.8,1.8,0,4.7,4.7,SEAM)
        else:
            part+=box(x-1.7,y-1.7,0,4.7,4.7,SEAM)
        part-=post(x,y,-.1,1.7,SEAM+.2)
        part-=post(x,y,-.1,3.05,2.3)
    # Local widening below the seam; the original port and screw datums stay fixed.
    part+=shape(8,-2,z=0,w=49,d=43,h=SEAM,r=2)
    pocket=shape(10.6,1.55,2,42.95,35.9,SEAM,0.45)
    part-=pocket
    # Open cable exit at the centre of the cell's short edge.
    part-=box(7.7,13.2,2,3.5,12.6,SEAM)
    # Vertical entry for the drop-in guard. Shoulders support the guard,
    # while four tabs are captured by the electronics half at the seam.
    part-=box(10.0,1.25,8.65,44.15,36.5,4)
    for x in (13,48):
        for y in (-.1,35.8):
            part-=box(x-.25,y-.25,8.65,5.5,3.8,4)
    # Main pocket extends below the shield; support its ends outside the cell.
    for x in (10.0,53.55):
        for y in (2.0,31.0):
            part+=box(x,y,2,0.55,6,6.65)
    # Opposite free corners locate the seam in shear.
    for x,y in ((2.3,31),(57,2.3)):
        part+=box(x-1,y-1,SEAM-2.0,7,3,2.0)
        part+=box(x,y,SEAM-.2,6,2.2,1.6)
    return part
def guard():
    panel=shape(10.25,1.55,8.65,43.65,35.9,2,0.8)
    for x in (13,48):
        for y in (-.1,35.8):
            panel+=box(x,y,8.65,5,3.3,2.95)
    return panel

def nut_pocket(x,y):
    # DIN 934 M2, 4 mm across flats, entered from outside the roof.
    return M.cylinder(2.1,4.25/3**0.5,circular_segments=6).translate((x,y,24.10))

def nut_seat(x,y):
    # The hex corners need a continuous bearing floor inside the roof.
    return M.cylinder(1.6,3.05,circular_segments=6).translate((x,y,22.55))

def upper():
    part=shell(SEAM,TOP-SEAM)-inside(SEAM-.1,ROOF-SEAM+.1)
    for x,y in INSERTS:
        part+=post(x,y,SEAM,4.3,ROOF-SEAM+.05)
        part-=post(x,y,SEAM-.01,1.9,7.01)
        part-=post(x,y,SEAM-.01,2.8,.81)
    for x,y in BOARD:
        part+=post(x,y,PCB+1.6,2.2,ROOF-PCB-1.55)
        part+=nut_seat(x,y)
        part-=post(x,y,PCB+1.55,1.12,12)
        part-=nut_pocket(x,y)
    # Independent side openings on three walls.
    part-=box(-3,10.7,PCB+.15,6,13,5.8)
    part-=box(16.1,-2.5,PCB+0.7,16.8,5.5,4.8)
    part-=box(6.2,36,SEAM-.1,8.9,6,PCB+5.9-SEAM)
    # Recess the inner face for the fixed switch body while retaining the outer web.
    part-=box(6.2,36,SEAM-.1,10.4,1.65,PCB+5.9-SEAM)
    for x in (17.9,20.5,23.1):part-=box(x,38.5,PCB+1.4,1.3,4,4.4)
    # OLED 4440 mounting pattern. Its physical PCB +Y points toward KiCad -Y.
    ox,oy=21,25.8
    part-=shape(ox+1.7,oy-15.6,ROOF-.1,23.9,8.1,2.3,.8)
    for x in (ox+2.54,ox+30.48):
        for y in (oy-2.54,oy-19.05):
            part+=post(x,y,22.3,2.25,1.8)
            part+=nut_seat(x,y)
            part-=post(x,y,22.25,1.12,4)
            part-=nut_pocket(x,y)
    # A flush integral button. The slots leave the full 2 mm roof at the root.
    for x in (10.5,16.45):part-=box(x,8.5,23.9,.85,14.2,2.2)
    part-=box(10.5,8.5,23.9,6.8,.85,2.2)
    part+=post(13.9,11.4,PCB+4.34,1.5,ROOF-PCB-4.29)
    return part
if __name__=='__main__':
    base,lid,shield=tray(),upper(),guard()
    cell=box(10.95,2.0,3,42,35,4.4)
    for a,b in ((cell,base),(cell,shield),(shield,lid),(shield,base)):
        assert (a^b).volume()<1e-5
    rings=[ring.round(3).tolist() for ring in lid.slice(11.9).to_polygons()]
    (OUT.parent/"seam-outline.json").write_text(json.dumps(rings,separators=(",",":")))
    assert (base^lid).volume()<1e-5
    for name,part in [('Compact-B2-battery-tray',base),('Compact-B3-electronics-half',lid),('Compact-B-battery-guard',shield)]:
        assert len(part.decompose())==1
        part=part.mirror((0,1,0))
        m=part.to_mesh()
        mesh=trimesh.Trimesh(np.asarray(m.vert_properties)[:,:3],np.asarray(m.tri_verts),process=True)
        assert mesh.is_volume
        if name.endswith('half'):
            mesh.apply_transform(trimesh.transformations.rotation_matrix(np.pi,(1,0,0)))
        mesh.apply_translation(-mesh.bounds[0])
        mesh.export(OUT/(name+'.stl'))
        print(name,mesh.extents)

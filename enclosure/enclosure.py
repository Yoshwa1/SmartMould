"""68.5 x 39 housing. Input XY follows the top-side KiCad drawing (Y down).
All dimensions in mm. The two printable solids are mirrored to physical CAD Y.
"""
from pathlib import Path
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
    return shape(0,0,z,68.5,39,h,3.5)
def inside(z,h):
    return shape(2,2,z,64.5,35,h,1.5)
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
    # Cell bed, side rails and insulating cover retention. Cable exits at left.
    # Recessed slots in continuous side rails hold the 0.4 mm PET guard.
    for y in (0,35.4):
        part+=box(10,y,1.95,44,3.6,9.85)
        part+=box(10,2.3 if y==0 else 35.4,11.7,44,1.3,1.2)
        inward=2.6 if y==0 else 34.3
        part+=box(10,inward,8.15,44,2.1,2.05)
        part+=box(10,inward,10.85,44,2.1,2.05)
    part+=box(53.7,3.6,1.95,2.2,31.8,4.3)
    for y in (3.6,29.7):part+=box(8.4,y,1.95,2.2,5.7,4.3)
    # Opposite free corners locate the seam in shear.
    for x,y in ((2.3,31),(57,2.3)):
        part+=box(x-1,y-1,SEAM-2.0,7,3,2.0)
        part+=box(x,y,SEAM-.2,6,2.2,1.6)
    return part
def upper():
    part=shell(SEAM,TOP-SEAM)-inside(SEAM-.1,ROOF-SEAM+.1)
    for x,y in INSERTS:
        part+=post(x,y,SEAM,4.3,ROOF-SEAM+.05)
        part-=post(x,y,SEAM-.01,1.9,7.01)
        part-=post(x,y,SEAM-.01,2.8,.81)
    for x,y in BOARD:
        part+=post(x,y,PCB+1.6,2.2,ROOF-PCB-1.55)
        part-=post(x,y,PCB+1.55,.85,4.65)
    # Independent side openings on three walls.
    part-=box(-1,10.7,PCB+.15,4,13,5.8)
    part-=box(16.1,-1,PCB+0.7,16.8,4,4.8)
    part-=box(6.2,36,SEAM-.1,10.4,4,PCB+5.9-SEAM)
    for x in (18.5,21.5,24.5):part-=box(x,36,PCB+1.4,1.4,4,4.4)
    # OLED 4440 mounting pattern. Its physical PCB +Y points toward KiCad -Y.
    ox,oy=21,25.8
    part-=shape(ox+1.7,oy-15.6,ROOF-.1,23.9,8.1,2.3,.8)
    for x in (ox+2.54,ox+30.48):
        for y in (oy-2.54,oy-19.05):
            part+=post(x,y,22.3,2.25,1.8)
            part-=post(x,y,22.25,.83,2.35)
    # A flush integral button. The slots leave the full 2 mm roof at the root.
    for x in (10.5,16.45):part-=box(x,8.5,23.9,.85,14.2,2.2)
    part-=box(10.5,8.5,23.9,6.8,.85,2.2)
    part+=post(13.9,11.4,PCB+4.34,1.5,ROOF-PCB-4.29)
    return part
if __name__=='__main__':
    base,lid=tray(),upper()
    assert (base^lid).volume()<1e-5
    for name,part in [('Narrow-Battery-tray',base),('Narrow-Electronics-half',lid)]:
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








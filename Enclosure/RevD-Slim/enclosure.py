"""Generate the Rev D case in mm. Requires manifold3d, numpy and trimesh.
Coordinates match the board STEP, translated by PCB_X, PCB_Y and PCB_Z.
"""
from pathlib import Path
import numpy as np
import trimesh
from manifold3d import CrossSection, Manifold

OUT = Path(__file__).resolve().parent
WIDTH, DEPTH, SEAM = 87.4, 72.0, 25.8
FRONT = 1.2  # Retain the PCB assembly datum while trimming the front wall.
WALL, FLOOR, LID = 2.2, 2.0, 2.4
PCB_X, PCB_Y, PCB_Z = 3.0, 3.2, 14.8
PCB_TOP = PCB_Z + 1.6
CELL_X, CELL_Y, CELL_Z = 50., 34., 7.
CELL_CENTRE = (40., 33.2)
REAR_SCREWS = [(5,68.7), (83,68.7)]
FRONT_SCREWS = [(PCB_X + x, PCB_Y + 4) for x in (5,68)]
GUARD_UNDERSIDE = 10.6
GUARD_THICKNESS = 1.6
GUARD_SCREWS = [(x, y) for x in (11.2,68.8) for y in (19.3,47.1)]
OLED_ORIGIN = (15., 28.)
REC = (PCB_X+53, PCB_Y+44)
def box(x,y,z,a,b,c):
    return Manifold.cube((a,b,c)).translate((x,y,z))
def cylinder(x,y,z,r,h):
    return Manifold.cylinder(h,r,circular_segments=48).translate((x,y,z))
def rounded(x,y,z,w,d,h,r):
    section=CrossSection.square((w-2*r,d-2*r)).offset(r,circular_segments=48)
    return section.extrude(h).translate((x+r,y+r,z))
def pilot(x,y,bottom,top,outer,inner,depth):
    return cylinder(x,y,bottom,outer,top-bottom)-cylinder(x,y,top-depth,inner,depth+1)

TERMINAL_OPENINGS = [(32.5,51.6), (14.,29.6)]

def case(outline=None, front_face=FRONT, rear_screws=REAR_SCREWS, guard_screws=GUARD_SCREWS,
         cell_size=(CELL_X,CELL_Y), lead_opening=None):
    outer = rounded(0,FRONT,0,WIDTH,DEPTH,SEAM,4) if outline is None else outline.extrude(SEAM)
    shell=outer-rounded(WALL,2.6,FLOOR,85.8-WALL,71-2.6,SEAM,2)
    for x,y in rear_screws:
        shell+=pilot(x,y,0,SEAM,3.75,1.05,8)
    for x in (5,68):
        for y in (4,56):
            shell+=pilot(PCB_X+x,PCB_Y+y,0,PCB_Z,3.25,1.25,7)
    # Port mouths include finger/plug clearance through the full wall.
    shell-=box(-1,PCB_Y+46-7.6,PCB_TOP-.65,5,15.2,6)
    shell-=box(-1,PCB_Y+22-9,PCB_TOP-.75,5,18,5.8)
    # Finger access to the board switch, including the body nose and both stops.
    shell-=box(10,front_face-1,PCB_TOP-.5,14,4+FRONT-front_face,6)
    # Rounded side stops leave the lead exit open on the right.
    bx,by=CELL_CENTRE
    x0,x1=bx-cell_size[0]/2-.9,bx+cell_size[0]/2+.9
    y0,y1=by-cell_size[1]/2-.9,by+cell_size[1]/2+.9
    for y in (y0-1.5,y1):
        shell+=rounded(x0-1.5,y,FLOOR-.2,x1-x0+3,1.5,4,.65)
    shell+=rounded(x0-1.5,y0,FLOOR-.2,1.5,y1-y0,4,.65)
    opening = lead_opening or (y0+6,y1-6)
    for lower,upper in ((y0-(.3 if lead_opening else 0),opening[0]),(opening[1],y1+(.3 if lead_opening else 0))):
        if upper-lower >= 1.5:
            shell+=rounded(x1,lower,FLOOR-.2,1.5,upper-lower,4,.65)
    for x,y in guard_screws:
        shell+=pilot(x,y,0,GUARD_UNDERSIDE,3.0,1.05,6)
    # Transverse cable-tie passage above the floor, outside the pouch envelope.
    anchor=rounded(70,30.7,FLOOR-.1,8,5,4,1)
    shell+=anchor-box(72.35,30.2,FLOOR+.35,3.3,6,1.65)
    # Wire openings extend up to the seam so the lid can be removed with leads fitted.
    for low,high in TERMINAL_OPENINGS:
        shell-=box(66,low,PCB_TOP-.35,WIDTH-65,high-low,SEAM)
        # Cable-tie attachment below each terminal group.
        for y in ((low+high)/2-3,(low+high)/2+3):
            shell-=box(WIDTH-WALL-1,y-1.8,PCB_TOP-5.0,WALL+2,3.6,2)
    # Local reading direction follows the viewer facing each wall.
    for word, x, y, z, angle in [
        ('POWER', 17, front_face, 10.8, 0),
        ('USB-C', 0, PCB_Y+46, 9.8, -90),
        ('MICRO SD', 0, PCB_Y+22, 9.8, -90),
        ('TEMP', WIDTH, 42.05, 5.5, 90),
        ('STRAIN', WIDTH, 21.8, 5.5, 90),
    ]:
        shell -= lettering(word).rotate((90,0,0)).rotate((0,0,angle)).translate((x,y,z))
    return shell

def battery_guard():
    # Smooth full-face barrier between the pouch and PCB solder joints.
    plate=rounded(8.2,15.,GUARD_UNDERSIDE,63.6,36.4,GUARD_THICKNESS,3)
    # The right edge is open below the plate for the lead exit.
    for x,y in GUARD_SCREWS:
        plate-=cylinder(x,y,GUARD_UNDERSIDE-.2,1.4,2.2)
        plate-=Manifold.cylinder(1.25,1.38,2.63,circular_segments=48).translate((x,y,GUARD_UNDERSIDE+GUARD_THICKNESS-1.24))
    return plate

# Centre-line glyphs keep the smallest engraved feature at 0.56 mm.
# One stroke is a sequence of points on a two-by-four unit grid.
STROKES = {
    'A': ['002420', '0222'], 'B': ['00041423221202', '12212000'],
    'C': ['2314040301001021'], 'D': ['00041423211000'],
    'E': ['24040020', '0212'], 'G': ['2314040301001020212212'],
    'I': ['041424', '1410', '001020'], 'J': ['2421100001'],
    'L': ['040020'], 'M': ['0004122420'], 'N': ['00042024'], 'O': ['03041424232010000103'],
    'P': ['00041423221202'], 'R': ['00041423221202', '1220'],
    'S': ['24140403021221201000'], 'T': ['0424','1410'],
    'U': ['0401102124'], 'W': ['0400112024'], '1': ['03141410','0020'],
    '2': ['03142322110020'], '3': ['0424231222211000'],
    '4': ['240222','2420'], '8': ['0314232212020303','0212212010000102'],
    'X': ['0024','0420'], '+': ['0222','1014'], '-': ['0222'], ' ': []
}

def lettering(word, height=3.0):
    section = CrossSection()
    advance = height * .83
    width = height * .52
    origin = -((len(word) - 1) * advance + width) / 2
    for i, ch in enumerate(word):
        for path in STROKES[ch]:
            points = [(origin+i*advance+width*int(a)/2, height*int(b)/4)
                      for a,b in zip(path[::2], path[1::2])]
            for a,b in zip(points,points[1:]):
                if a != b:
                    ends = [CrossSection.circle(.28, 12).translate(pt) for pt in (a,b)]
                    section += CrossSection.batch_hull(ends)
    return section.extrude(.55).translate((0,0,-.45))

def lid(outline=None, rear_screws=REAR_SCREWS, service_key_shift=0):
    plate=(rounded(0,FRONT,SEAM,WIDTH,DEPTH,LID,4) if outline is None
           else outline.extrude(LID).translate((0,0,SEAM)))
    for x,y in rear_screws:
        plate-=cylinder(x,y,SEAM-1,1.45,LID+2)
        plate-=Manifold.cylinder(1.2,1.4,2.6,circular_segments=48).translate((x,y,SEAM+LID-1.19))
    # Front lid fasteners also retain the PCB against the base posts.
    for x,y in FRONT_SCREWS:
        plate+=cylinder(x,y,PCB_TOP,3.05,SEAM-PCB_TOP+.3)
        plate-=cylinder(x,y,PCB_TOP-.2,1.65,SEAM+LID-PCB_TOP+.5)
        plate-=Manifold.cylinder(1.55,1.6,3.15,circular_segments=48).translate((x,y,SEAM+LID-1.54))
    # Blind recesses for low-profile mated PH plugs and their lead exits.
    for x,y,w,h in [(24,16,14,11),(37,4,24,12)]:
        plate-=rounded(x,y,SEAM-.1,w,h,1.05,1.5)
    # Four short tabs locate the seam while clearing jack clips and antenna.
    for x in (17,59):
        for y in (2.95,FRONT+DEPTH-3.8):
            plate+=box(x,y,SEAM-1.6,10,1.3,1.8)
    ox,oy=OLED_ORIGIN
    plate-=rounded(ox+14.605-11.65,oy+19.401-6.3,SEAM-1,23.3,12.6,LID+2,.8)
    for x in (2.54,26.67):
        for y in (2.54,29.21):
            plate+=cylinder(ox+x,oy+y,SEAM-3.1,2.05,3.3)
            plate-=cylinder(ox+x,oy+y,SEAM-3.2,.82,4.35)
    # Continuous edge cutouts leave clearance for the complete lever sweep.
    for low,high in TERMINAL_OPENINGS:
        plate-=box(65,low,SEAM-1,WIDTH-64,high-low,LID+2)
    # Match the seven terminal centres to the KiCad through-hole pad rows.
    for word,centre in [('EXC',18.2), ('SENSE',21.7), ('RET',25.2),
                        ('2+',36.7), ('2-',40.2), ('1+',43.7), ('1-',47.2)]:
        height=2.45
        half_width=((len(word)-1)*.83+.52)*height/2
        plate-=lettering(word,height).translate((63.9-half_width,centre-height/2,SEAM+LID))
    plate-=lettering('RECORD').translate((55.5,52.4,SEAM+LID))
    # Service key reads upright when the removed lid is turned over.
    for word,x,y in [('J2 BAT',22,69), ('J8 OLED',49,69),
                     ('SW3 BOOT',22,63), ('SW4 RESET',49,63)]:
        plate -= lettering(word,2.6).rotate((180,0,0)).translate((x+service_key_shift,y,SEAM))
    for x in (29.5,32.5,35.5,38.5):
        plate-=rounded(x-.75,3.5,SEAM-1,1.5,7.4,LID+2,.74)
    # Sleeve guides the button. A flange on the plunger retains it in the lid.
    x,y=REC
    plate+=cylinder(x,y,SEAM-2.6,4.3,2.8)
    plate-=cylinder(x,y,SEAM-3,2.85,9)
    return plate

def record_plunger():
    x,y=REC
    tip=PCB_TOP+2.5+.2
    seat=SEAM-2.6
    return (cylinder(x,y,tip,1.6,seat-tip-.9)
            +cylinder(x,y,seat-1.1,3.65,1.1)
            +cylinder(x,y,seat-.1,2.5,SEAM+LID+.9-seat+.1))

def export(name,part,flip=False):
    assert len(part.decompose())==1 and part.volume()>0, name
    if flip: part=part.rotate((180,0,0))
    low=part.bounding_box()[:3]
    part=part.translate(tuple(-v for v in low))
    m=part.to_mesh()
    mesh=trimesh.Trimesh(vertices=m.vert_properties[:,:3],faces=m.tri_verts,process=True)
    mesh.export(OUT/(name+'.stl'))
    saved=trimesh.load_mesh(OUT/(name+'.stl'))
    assert saved.is_watertight and saved.is_winding_consistent and saved.volume>0, name
    print(name,saved.bounds[1].round(2),len(saved.faces))

if __name__=='__main__':
    parts=[case(),lid(),battery_guard(),record_plunger()]
    for i,a in enumerate(parts):
        for b in parts[:i]: assert (a^b).volume()<.0001, 'parts intersect'
    for name,part,flip in zip(['Base','Lid','Battery-guard','Record-button'],parts,[False,True,False,True]):
        export(name,part,flip)

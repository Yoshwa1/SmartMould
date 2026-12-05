from pathlib import Path
from reportlab.lib.pagesizes import A4
from reportlab.pdfgen.canvas import Canvas

def write_drawing(folder,length,width):
    sheet=Canvas(str(folder/'Narrow-Electronics-half-M3.pdf'),pagesize=A4)
    sheet.setTitle('Narrow logger | Housing insert installation')
    def label(x,y,size,txt,bold=False):
        sheet.setFont('Helvetica-Bold' if bold else 'Helvetica',size)
        sheet.drawString(x,y,txt)
    label(45,780,20,'Housing insert installation',True)
    label(45,750,12,'Narrow-Electronics-half.stl   /   Open face toward viewer')
    label(45,725,11,'MJF nylon. All dimensions in mm. View orientation matches the STL from above.')
    x,y,k=55,410,min(480/length,6.4)
    sheet.roundRect(x,y,length*k,width*k,3.5*k)
    for a,b in ((4.8,4.8),(length-4.55,width-4.55)):
        cx,cy=x+a*k,y+b*k
        for r in (4.30,2.8,1.9):sheet.circle(cx,cy,k*r)
        sheet.line(cx-5.4*k,cy,cx+5.4*k,cy)
        sheet.line(cx,cy-5.4*k,cx,cy+5.4*k)
    label(x,y-24,11,'Datum (0, 0) at lower left, using the straight outer faces.')
    label(45,325,14,'Install 2 brass M3 inserts from the open seam face.',True)
    lines=[
      f'Outer footprint {length:g} x {width:g}. Bore centres (X, Y): (4.8, 4.8) and ({length-4.55:g}, {width-4.55:g}).',
      'JLC3DP option M3 x 5.8 x 0.56. Install flush with the seam face.',
      'Each blind hole: diameter 3.80, depth 7.00 measured from the seam face.',
      'Entry recess: diameter 5.60, depth 0.80. Post outside diameter: 8.60.',
      'Install only in the two marked diagonal bosses. Leave PCB and OLED pilots plain.',
      'The matching battery tray takes clearance screws only.'
    ]
    for i,line in enumerate(lines):label(45,294-i*24,11,line)
    sheet.showPage();sheet.save()


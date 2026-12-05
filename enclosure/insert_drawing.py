from pathlib import Path
from reportlab.lib.pagesizes import A4
from reportlab.pdfgen.canvas import Canvas
import json
HERE=Path(__file__).resolve().parent
def write_drawing():
    sheet=Canvas(str(HERE/'Quote/Compact-B3-electronics-half-M3.pdf'),pagesize=A4)
    sheet.setTitle('Smart Mould Logger | Rev B housing inserts')
    def label(x,y,size,txt,bold=False):
        sheet.setFont('Helvetica-Bold' if bold else 'Helvetica',size)
        sheet.drawString(x,y,txt)
    label(46,775,22,'Smart Mould Logger',True)
    label(46,745,14,'Rev B3 electronics half  /  M3 insert installation')
    label(46,710,11,'Compact-B3-electronics-half.stl    |    Open seam facing the viewer    |    Dimensions in mm')
    ox,oy,k=59,370,6.4
    for ring in json.loads((HERE/'seam-outline.json').read_text()):
        path=sheet.beginPath()
        path.moveTo(ox+(ring[0][0]+2.5)*k,oy+(ring[0][1]+2)*k)
        for x,y in ring[1:]:path.lineTo(ox+(x+2.5)*k,oy+(y+2)*k)
        path.close();sheet.drawPath(path)
    for i,(x,y) in enumerate(((7.30,6.80),(66.45,36.45)),1):
        X,Y=ox+x*k,oy+y*k
        sheet.line(X-4*k,Y,X+4*k,Y);sheet.line(X,Y-4*k,X,Y+4*k)
        label(X+(-63 if i==2 else 28),Y+8,12,f'M3 ({i})',True)
    label(46,330,13,'Install two M3 x 5.8 x 0.56 inserts flush from this face.',True)
    for i,line in enumerate([
        'Datum is the lower-left corner of the STL bounding box in the view above.',
        'Bore centres (X, Y): (1) 7.30, 6.80 mm     (2) 66.45, 36.45 mm.',
        'Blind bore diameter 3.80 mm, depth 7.00 mm. Entry diameter 5.60 mm, depth 0.80 mm.',
        'Boss outside diameter 8.60 mm. Leave all seven M2 nut pockets and holes plain.',
        'Upper part footprint 71.0 x 43.6 mm. Issue B3. Units mm. View not to scale.']):
        label(46,299-i*24,10,line)
    sheet.showPage();sheet.save()
if __name__=='__main__':write_drawing()

from pcbkit.pcb import Pcb
from design import s
b=Pcb("SmartMould-Battery-Adapter.kicad_pcb",layers=2)
b.outline(100,100,117,113)
b.update(s)
b.place({"U1":(107,106),"Q1":(113.3,106.5),
"C1":(108.5,102,0),"R1":(104.7,101.2),"R2":(105.2,103),
"R3":(101.9,105.8,90),"R4":(106,110.4),"R5":(112.0,101.3),
"R6":(113.2,103.3),"R7":(111.2,110.9),
"TP1":(101.5,101.4),"TP2":(101.5,109.4),"TP3":(115.5,101.6),"TP4":(115.5,111.4)})
import pcbnew
for f in b.board.GetFootprints(): f.Reference().SetLayer(pcbnew.F_Fab)
b.save()

from pcbkit.schematic import Schematic
s = Schematic("SmartMould-Battery-Adapter", title="BAK 165 mAh pack temperature interlock", rev="A")
sense = "Pack temperature window"
control = "Charger interlock"
def part(ref, symbol, value, footprint, pins, block=sense):
    s.part(ref, symbol, value, block=block, footprint=footprint,
           pins={str(i+1): net for i, net in enumerate(pins)})

def resistor(ref, value, a, b, block=sense):
    part(ref,"Device:R",value,"Resistor_SMD:R_0603_1608Metric",[a,b],block)

part("U1","Therm:TLV7042","TLV7042DGKR","Package_SO:VSSOP-8_3x3mm_P0.65mm",
     ["VALID","HOT_REF","SENSOR","GND","COLD_REF","SENSOR","VALID","VBUS"])
part("C1","Device:C","100nF","Capacitor_SMD:C_0603_1608Metric",["VBUS","GND"])
resistor("R1","10.0k 0.1%","VBUS","SENSOR")
resistor("R2","33.2k 0.1%","VBUS","COLD_REF")
resistor("R3","29.4k 0.1%","COLD_REF","HOT_REF")
resistor("R4","37.4k 0.1%","HOT_REF","GND")
resistor("R5","22k","VBUS","VALID",control)
resistor("R6","220k","VALID","GND",control)
part("Q1","Transistor_FET:2N7002","2N7002","Package_TO_SOT_SMD:SOT-23",["VALID","GND","SW_RETURN"],control)
resistor("R7","10.0k 1%","SW_RETURN","CHARGER_TS",control)
for ref,net in [("TP1","VBUS"),("TP2","GND"),("TP3","SENSOR"),("TP4","CHARGER_TS")]:
    part(ref,"Connector:TestPoint",net,"TestPoint:TestPoint_Pad_D1.5mm",[net],control)
s.flag("VBUS","GND")
s.note(sense,"BAK thermistor between SENSOR and GND. Excitation and thresholds track USB voltage.")
s.note(control,"Both comparators must release VALID to enable the 10k termination at Mini J2-2.")
if __name__=="__main__":
    s.write("SmartMould-Battery-Adapter.kicad_sch")

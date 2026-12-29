"""Writes a readable schematic: one box per part, a net label on every pin, grouped by function."""
import sys,uuid,math; sys.path.insert(0,'.'); import design as D
U=lambda:str(uuid.uuid4()); esc=lambda s:s.replace('"',"'")
PN={'U5':{1:'GND',2:'3V3',3:'EN',4:'IO4',5:'IO5',6:'IO6',7:'IO7',8:'IO15',9:'IO16',10:'IO17',11:'IO18',12:'IO8',13:'IO19/D-',14:'IO20/D+',17:'IO9',18:'IO10',19:'IO11',20:'IO12',21:'IO13',22:'IO14',23:'IO21',24:'IO47',25:'IO48',27:'IO0',28:'IO35',31:'IO38',32:'IO39',33:'IO40',34:'IO41',35:'IO42',36:'RXD0',37:'TXD0',38:'IO2',39:'IO1',40:'GND',41:'EP'},
'U1':{1:'IO1',2:'GND',3:'IO2',4:'IO2',5:'VBUS',6:'IO1'},'U2':{1:'GND',2:'VOUT',3:'VIN1',4:'PR1',5:'MODE',6:'VIN2',7:'VOUT',8:'ST'},'U3':{1:'VOUT',2:'L2',3:'PGND',4:'L1',5:'VIN',6:'EN',7:'PS',8:'VINA',9:'GND',10:'FB',11:'EP'},
'U4':{1:'FB',2:'EN',3:'VIN',4:'GND',5:'SW',6:'VOUT'},'U6':{**{i+1:f'CH{i}' for i in range(8)},9:'DGND',10:'CS',11:'DIN',12:'DOUT',13:'CLK',14:'AGND',15:'VREF',16:'VDD'},
'U7':{1:'PL',2:'CP',3:'D4',4:'D5',5:'D6',6:'D7',8:'GND',9:'Q7',10:'DS',11:'D0',12:'D1',13:'D2',14:'D3',15:'CE',16:'VCC'},'U10':{1:'VIN',2:'GND',3:'EN',5:'VOUT'},
'U9':{1:'GND',2:'HP_R',3:'GND',5:'VDDA',6:'HP_L',7:'AGND',10:'VAG',15:'MIC',16:'MIC_BIAS',18:'CPFILT',20:'VDDIO',21:'SYS_MCLK',23:'LRCLK',24:'SCLK',25:'DOUT',26:'DIN',27:'SDA',29:'SCL',30:'VDDD',31:'ADR0',32:'MODE',33:'EP'}}
PN['U8']=PN['U7']; led={1:'DOUT',2:'VSS',3:'DIN',4:'VDD'}; fet={1:'G',2:'S',3:'D'}
def pname(ref,n):
    d=PN.get(ref) or (led if ref[0]=='D' and ref[1].isdigit() else fet if ref[0]=='Q' else {})
    return d.get(int(n),n) if n.isdigit() else n
G=1.27
libs=[];inst=[];wires=[];texts=[];sid=U()
def key(n): return (0,int(n)) if n.isdigit() else (1,n)
def sym(ref):
    p=D.P[ref]; ns=sorted(p['nets'],key=key); two=len(ns)==2; h=math.ceil(len(ns)/2); L=ns[:h]; Rr=ns[h:]
    nm=[pname(ref,n) for n in ns]; hw=G*max(2 if two else 4,math.ceil((max(len(pname(ref,n)) for n in L)+max([len(pname(ref,n)) for n in Rr] or [0]))*.62+1)); top=G*(h+(0 if two else 1))/1
    pins=[]
    for side,col in((0,L),(1,Rr)):
        for i,n in enumerate(col): y=(h-1)*G-i*2*G; x=(-hw-2*G) if side==0 else (hw+2*G); pins.append((n,x,y,0 if side==0 else 180))
    ht=h*G+ (0 if two else 0)
    body=''.join(f'(pin passive line (at {x:.2f} {y:.2f} {a}) (length {2*G:.2f}) (name "{esc(pname(ref,n))}" (effects (font (size 1 1)))) (number "{n}" (effects (font (size 1 1)))))\n' for n,x,y,a in pins)
    libs.append(f'(symbol "board:{ref}" (pin_names (offset 0.5){" hide" if two else ""}) (in_bom yes) (on_board yes)\n(property "Reference" "{ref}" (at 0 0 0) (effects (font (size 1.27 1.27))))\n(property "Value" "{esc(p["value"])}" (at 0 0 0) (effects (font (size 1.27 1.27))))\n(property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))\n(property "Datasheet" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))\n(symbol "{ref}_1_1"\n(rectangle (start {-hw:.2f} {ht:.2f}) (end {hw:.2f} {-ht:.2f}) (stroke (width 0.2) (type default)) (fill (type background)))\n{body}))')
    return pins,hw,ht
groups={}
for r,p in D.P.items(): groups.setdefault(p['group'],[]).append(r)
PW,PH=1189,841
x0=15; y=20; colw=0; X=x0
def snap(v): return round(v/G)*G
for g,refs in groups.items():
    refs=sorted(refs,key=lambda r:(r[0] not in 'UJ',r[0],int(''.join(c for c in r if c.isdigit()))))
    if y>PH-150: X+=colw+20; y=20; colw=0
    texts.append((g,X,y)); y+=8; cx=X; rowh=0
    for r in refs:
        pins,hw,ht=sym(r); m=max([len(v) for v in D.P[r]['nets'].values()])*1.05+4; w=2*(hw+2*G+m)+4
        if cx+w>X+375 and cx>X: cx=X; y+=rowh+3; rowh=0
        if y+2*ht+12>PH-12: X+=395; cx=X; y=28; rowh=0
        px,py=snap(cx+w/2),snap(y+ht+5); p=D.P[r]
        inst.append(f'(symbol (lib_id "board:{r}") (at {px:.2f} {py:.2f} 0) (unit 1) (in_bom yes) (on_board yes) (uuid {U()})\n(property "Reference" "{r}" (at {px:.2f} {py-ht-3:.2f} 0) (effects (font (size 1.27 1.27) bold)))\n(property "Value" "{esc(p["value"])}" (at {px:.2f} {py-ht-1.2:.2f} 0) (effects (font (size 1 1))))\n(property "Footprint" "{p["fp"]}" (at {px:.2f} {py:.2f} 0) (effects (font (size 1 1)) hide))\n(property "Datasheet" "" (at {px:.2f} {py:.2f} 0) (effects (font (size 1 1)) hide))\n(property "MPN" "{esc(p["mpn"])}" (at {px:.2f} {py:.2f} 0) (effects (font (size 1 1)) hide))\n'+''.join(f'(pin "{n}" (uuid {U()}))' for n,*_ in pins)+f'\n(instances (project "controller" (path "/{sid}" (reference "{r}") (unit 1)))))')
        for n,a,b,ang in pins:
            wires.append(f'(global_label "{p["nets"][n]}" (shape passive) (at {px+a:.2f} {py-b:.2f} {180 if ang==0 else 0}) (effects (font (size 1 1)) (justify {"right" if ang==0 else "left"})) (uuid {U()}))')
        cx+=w; rowh=max(rowh,2*ht+9)
    y+=rowh+12; colw=max(colw,375)
out=f'(kicad_sch (version 20230121) (generator eeschema)\n(uuid {sid})\n(paper "A0")\n(title_block (title "Xbox 360 shell controller board") (rev "A draft") (comment 1 "Generated from pcb/design.py. Not built or tested."))\n(lib_symbols\n'+'\n'.join(libs)+'\n)\n'+'\n'.join(wires)+'\n'+'\n'.join(f'(text "{t}" (at {a:.2f} {b:.2f} 0) (effects (font (size 3.5 3.5) (thickness 0.6) bold) (justify left bottom)) (uuid {U()}))' for t,a,b in texts)+'\n'+'\n'.join(inst)+'\n(sheet_instances (path "/" (page "1")))\n)\n'
open('./controller.kicad_sch','w').write(out)

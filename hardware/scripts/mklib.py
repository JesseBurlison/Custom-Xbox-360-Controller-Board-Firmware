import os
L='./lib.pretty'
def w(n,body,attr='smd'):
    open(f'{L}/{n}.kicad_mod','w').write(f'(footprint "{n}" (version 20221018) (generator controller_board) (layer "F.Cu") (attr {attr})\n  (fp_text reference "REF**" (at 0 0) (layer "F.SilkS") hide (effects (font (size 0.8 0.8) (thickness 0.12))))\n  (fp_text value "{n}" (at 0 2) (layer "F.Fab") hide (effects (font (size 0.8 0.8) (thickness 0.12))))\n{body})\n')
def smd(n,x,y,a,b,layers='"F.Cu" "F.Paste" "F.Mask"',sh='rect',ex=''): return f'  (pad "{n}" smd {sh} (at {x:.3f} {y:.3f}) (size {a:.3f} {b:.3f}) (layers {layers}){ex})\n'
def th(n,x,y,d,p,sh='circle'): return f'  (pad "{n}" thru_hole {sh} (at {x:.3f} {y:.3f}) (size {p:.3f} {p:.3f}) (drill {d:.3f}) (layers "*.Cu" "*.Mask"))\n'
def np_(x,y,d): return f'  (pad "" np_thru_hole circle (at {x:.3f} {y:.3f}) (size {d:.3f} {d:.3f}) (drill {d:.3f}) (layers "*.Cu" "*.Mask"))\n'
def rect(x0,y0,x1,y1,l,wd=.1): return f'  (fp_rect (start {x0:.3f} {y0:.3f}) (end {x1:.3f} {y1:.3f}) (stroke (width {wd}) (type solid)) (fill none) (layer "{l}"))\n'
def circle(x,y,r,l,wd=.12): return f'  (fp_circle (center {x:.3f} {y:.3f}) (end {x+r:.3f} {y:.3f}) (stroke (width {wd}) (type solid)) (fill none) (layer "{l}"))\n'
# interleaved contact for a conductive rubber dome; gold finish, no solder paste
def btn(n,s):
    h=s/2; b=''; m='"F.Cu" "F.Mask"'; bus=.5; k=int((s-.5)//.9)+1; x0=-(k-1)*.9/2
    b+=smd(1,0,-h+bus/2,s,bus,m)+smd(2,0,h-bus/2,s,bus,m)
    for i in range(k):
        L=s-bus-.4; x=x0+i*.9; b+=smd(1 if i%2==0 else 2,x,(-h+L/2) if i%2==0 else (h-L/2),.5,L,m)
    w(n,b+rect(-h-.25,-h-.25,h+.25,h+.25,'F.CrtYd',.05))
btn('BTN_70',7.0); btn('BTN_60',6.0); btn('BTN_45',4.6)
# RKJXV-pattern stick, relative to its axis (x right, y down): Magommo's published adapter
b=''
for i,x in((11,2.5),(12,0),(13,-2.5)): b+=th(f'A{i}',x,-8.73,1.1,1.65)
for i,y in((11,-2.5),(12,0),(13,2.5)): b+=th(f'B{i}',-8.73,y,1.1,1.65)
b+=th('A1',5.75,3.25,1.3,1.95)+th('B1',10.25,3.25,1.3,1.95)+th('C1',5.75,-3.25,1.3,1.95)+th('D1',10.25,-3.25,1.3,1.95)
for x in(-5,5):
    for y in(-6.325,6.325): b+=np_(x,y,1.6)
for y in(-4.3,4.3): b+=np_(0,y,1.65)
b+=rect(-9.8,-9.8,11.4,7.6,'F.CrtYd',.05)+circle(0,0,6.6,'F.SilkS')
w('STICK_RKJXV',b,'through_hole')
# battery contact pads and wire pads
w('BATT_PADS',smd(1,-4,0,4,6)+smd(2,4,0,4,6)+rect(-6.3,-3.3,6.3,3.3,'F.CrtYd',.05)+'  (fp_text user "+" (at -4 -4.2) (layer "F.SilkS") (effects (font (size 1.4 1.4) (thickness 0.2))))\n  (fp_text user "-" (at 4 -4.2) (layer "F.SilkS") (effects (font (size 1.4 1.4) (thickness 0.2))))\n')
w('WIRE2',th(1,-1.75,0,1.0,2.4)+th(2,1.75,0,1.0,2.4)+rect(-3.2,-1.5,3.2,1.5,'F.CrtYd',.05),'through_hole')
w('TP4',''.join(smd(i+1,0,-3.81+2.54*i,1.6,1.6,'"F.Cu" "F.Mask"') for i in range(4))+rect(-1.1,-4.9,1.1,4.9,'F.CrtYd',.05))
# USB4800: x positions and pad sizes from GCT's drawing text; the y positions are my reading of it
b=''
for ns,x,wd in((('A1','B12'),-3.2,.6),(('A4','B9'),-2.4,.6),(('B8',),-1.75,.3),(('A5',),-1.25,.3),(('B7',),-.75,.3),(('A6',),-.25,.3),(('A7',),.25,.3),(('B6',),.75,.3),(('A8',),1.25,.3),(('B5',),1.75,.3),(('B4','A9'),2.4,.6),(('B1','A12'),3.2,.6)):
    for n in ns: b+=smd(n,x,0,wd,1.25)
b+=np_(-3.3,-2.1,.8)+np_(3.3,-2.1,.8)
for x in(-4.61,4.61):
    for y in(-1.76,-5.70): b+=f'  (pad "S1" thru_hole oval (at {x} {y}) (size 1.0 2.0) (drill oval 0.6 1.6) (layers "*.Cu" "*.Mask"))\n'
b+=rect(-5.3,-7.0,5.3,.9,'F.CrtYd',.05)+rect(-4.47,-8.6,4.47,-.3,'F.Fab')
w('USB4800_DRAFT',b,'through_hole')

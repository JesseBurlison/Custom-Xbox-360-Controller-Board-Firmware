import pcbnew,sys,re,math
from pcbnew import FromMM as M, VECTOR2I as V
src,ses,out=sys.argv[1:4]
b=pcbnew.LoadBoard(src); s=open(ses).read()
t=re.findall(r'"[^"]*"|\(|\)|[^\s()]+',s); st=[[]]
for x in t:
    if x=='(': st.append([])
    elif x==')': y=st.pop(); st[-1].append(y)
    else: st[-1].append(x.strip('"'))
r=st[0][0]
def find(n,k): return [c for c in n if isinstance(c,list) and c and c[0]==k]
rt=find(r,'routes')[0]; res=find(rt,'resolution')[0]; U=int(res[2])*({'um':1000,'mm':1,'mil':39.37}[res[1]])   # units per mm
L={'F.Cu':pcbnew.F_Cu,'B.Cu':pcbnew.B_Cu,'GND':pcbnew.In1_Cu,'3V3':pcbnew.In2_Cu}
P=lambda x,y:V(M(float(x)/U),M(-float(y)/U)); nt=b.GetNetsByName(); nv=nw=0
for n in find(find(rt,'network_out')[0],'net'):
    net=nt[n[1]]
    for w in find(n,'wire'):
        p=find(w,'path')[0]; c=p[3:]; q=[P(c[i],c[i+1]) for i in range(0,len(c),2)]
        for a,e in zip(q,q[1:]):
            k=pcbnew.PCB_TRACK(b); k.SetStart(a); k.SetEnd(e); k.SetWidth(M(float(p[2])/U)); k.SetLayer(L[p[1]]); k.SetNet(net); b.Add(k); nw+=1
    for v in find(n,'via'):
        m=re.search(r'_(\d+):(\d+)_um',v[1]); k=pcbnew.PCB_VIA(b); k.SetPosition(P(v[2],v[3])); k.SetWidth(M(int(m[1])/1000)); k.SetDrill(M(int(m[2])/1000)); k.SetNet(net); b.Add(k); nv+=1
import json
from shapely.geometry import Polygon,box
from shapely.ops import unary_union
sys.path.insert(0,'.'); import design as D
PO=Polygon(json.load(open('./poly.json'))['poly'])
con=[box(p['pos'][0]-h,p['pos'][1]-h,p['pos'][0]+h,p['pos'][1]+h) for p in D.P.values() if 'BTN_' in p['fp'] for h in [int(p['fp'][-2:])/20+.4]]
for l in(pcbnew.F_Cu,pcbnew.B_Cu):
    a=PO.buffer(-.5)
    z=pcbnew.ZONE(b); z.SetLayer(l); z.SetNet(nt['GND']); o=z.Outline(); o.NewOutline()
    for x,y in list(a.exterior.coords)[:-1]: o.Append(M(100+x),M(100-y))
    z.SetLocalClearance(M(.2)); z.SetMinThickness(M(.2)); z.SetThermalReliefGap(M(.2)); z.SetThermalReliefSpokeWidth(M(.25)); z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS); b.Add(z)
# wide copper for the power nets; the fill keeps clear of everything else by itself
W=[('VSYS','B',[(26,24),(47.5,24),(47.5,43),(26,43)],5),('3V3','B',[(37.5,26.5),(48,26.5),(48,37),(37.5,37)],6),('BB_L1','B',[(41.5,32),(46,32),(46,41),(42.2,41)],9),('BB_L2','B',[(38,32),(42,32),(41.9,41),(38,41)],9),
 ('LED_SW','B',[(23,29.5),(29.8,29.5),(29.8,33),(23,33)],8),('5V_LED','B',[(24.5,25),(32.5,25),(32.5,32),(29,32),(28,29),(24.5,29)],7),
 ('5V_LED','F',[(-10.5,18.6),(29,18.6),(29,38),(12,38),(9,37.2),(-9,37.2)],4),('VBAT','F',[(-19,8.5),(8,8.5),(8,18),(24,18),(24,33),(37,33),(37,41),(27,41),(20,34),(12,19.5),(-19,19.5)],3),
 ('BATT_IN','B',[(-14,6.8),(-2,6.8),(-2,13.2),(-14,13.2)],8),('BATT_F','B',[(-16,10),(-9.5,10),(-9.5,16),(-16,16)],7),('VUSB','B',[(21,26),(37,26),(37,40),(30,40)],4),('VBUS','F',[(2,36.5),(30,30),(30,26),(20,26),(2,34)],2)]
for n,l,pg,pr in W:
    z=pcbnew.ZONE(b); z.SetLayer(pcbnew.F_Cu if l=='F' else pcbnew.B_Cu); z.SetNet(nt[n]); o=z.Outline(); o.NewOutline()
    for x,y in pg: o.Append(M(100+x),M(100-y))
    z.SetLocalClearance(M(.15)); z.SetPadConnection(pcbnew.ZONE_CONNECTION_FULL); z.SetAssignedPriority(pr); z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS); b.Add(z)
for z in b.Zones(): z.SetMinThickness(M(.2))
pcbnew.ZONE_FILLER(b).Fill(b.Zones()); b.BuildConnectivity(); print('segments',nw,'vias',nv)
pcbnew.SaveBoard(out,b); pcbnew.WriteDRCReport(b,out.replace('.kicad_pcb','.drc.txt'),pcbnew.EDA_UNITS_MILLIMETRES,True)

import pcbnew,sys,json; sys.path.insert(0,'.'); import design as D
from pcbnew import FromMM as M
from shapely.geometry import Polygon,Point,LineString,box
b=pcbnew.LoadBoard(sys.argv[1]); PW=['VBUS','VUSB','VSYS','VBAT','BATT_IN','BATT_F','5V_LED','LED_SW','BB_L1','BB_L2','MOT_BIG_N','MOT_SMALL_N','JACK_L','JACK_R']
mm=lambda v:(pcbnew.ToMM(v.x),pcbnew.ToMM(v.y)); LY=[pcbnew.F_Cu,pcbnew.B_Cu]
PO=Polygon([(100+x,100-y) for x,y in json.load(open('poly.json'))['poly']]); ob={l:[] for l in LY}
for t in b.GetTracks():
    a,e=mm(t.GetStart()),mm(t.GetEnd()); w=pcbnew.ToMM(t.GetWidth())/2
    g=Point(a).buffer(w) if t.Type()==pcbnew.PCB_VIA_T or a==e else LineString([a,e]).buffer(w)
    for l in LY:
        if t.IsOnLayer(l): ob[l].append([g,t.GetNetname(),t])
for f in b.GetFootprints():
    for p in f.Pads():
        for l in LY:
            if p.IsOnLayer(l) :
                ps=pcbnew.SHAPE_POLY_SET(); p.TransformShapeToPolygon(ps,l,0,M(.005))
                for k in range(ps.OutlineCount()): ob[l].append([Polygon([mm(ps.Outline(k).CPoint(i)) for i in range(ps.Outline(k).PointCount())]).buffer(0),p.GetNetname(),None])
            if p.GetDrillSize().x>0 and not p.GetNetname(): ob[l].append([Point(mm(p.GetPosition())).buffer(pcbnew.ToMM(p.GetDrillSize().x)/2+.07),'',None])
holes=[Point(100+x,100-y).buffer(d/2) for x,y,d in D.HOLES]
con=[box(100+p['pos'][0]-h,100-p['pos'][1]-h,100+p['pos'][0]+h,100-p['pos'][1]+h) for p in D.P.values() if 'BTN_' in p['fp'] for h in [int(p['fp'][-2:])/20+.2]]
n=0
for rnd in range(2):
    for l in LY:
        for o in ob[l]:
            t=o[2]
            if t is None or t.Type()==pcbnew.PCB_VIA_T or o[1] not in PW: continue
            a,e=mm(t.GetStart()),mm(t.GetEnd()); s=LineString([a,e]) if a!=e else Point(a)
            d=min([g.distance(s) for g,nn,_ in ob[l] if nn!=o[1]]+[PO.exterior.distance(s)-.18]+[h.distance(s)-.18 for h in holes]+([c.distance(s) for c in con] if l==pcbnew.F_Cu else []))
            w=min(1.5,2*(d-.14)); 
            if w>pcbnew.ToMM(t.GetWidth())+.02: t.SetWidth(M(float(int(w*100)/100))); o[0]=s.buffer(w/2); n+=1
# parallel vias where power changes layer
nt=b.GetNetsByName(); add=0
for v in [t for t in b.GetTracks() if t.Type()==pcbnew.PCB_VIA_T and t.GetNetname() in PW]:
    c=mm(v.GetPosition())
    for dx,dy in((.6,0),(-.6,0),(0,.6),(0,-.6),(.45,.45),(-.45,.45),(.45,-.45),(-.45,-.45)):
        q=(c[0]+dx,c[1]+dy); g=Point(q).buffer(.25); s=LineString([c,q]).buffer(.2)
        if not PO.buffer(-.55).contains(g) or any(h.distance(g)<.35 for h in holes+con): continue
        if any(x.distance(g)<.14 or x.distance(s)<.14 for l in LY for x,nn,_ in ob[l] if nn!=v.GetNetname()): continue
        if any(x.distance(g)<.08 for l in LY for x,nn,t in ob[l] if t is None and nn==v.GetNetname()): continue
        if any(Point(mm(t.GetPosition())).distance(Point(q))<.52 for t in b.GetTracks() if t.Type()==pcbnew.PCB_VIA_T): continue
        k=pcbnew.PCB_VIA(b); k.SetPosition(pcbnew.VECTOR2I(M(q[0]),M(q[1]))); k.SetWidth(M(.5)); k.SetDrill(M(.25)); k.SetNet(nt[v.GetNetname()]); b.Add(k)
        for l in LY:
            tr=pcbnew.PCB_TRACK(b); tr.SetStart(v.GetPosition()); tr.SetEnd(k.GetPosition()); tr.SetWidth(M(.4)); tr.SetLayer(l); tr.SetNet(nt[v.GetNetname()]); b.Add(tr); ob[l].append([s,v.GetNetname(),tr]); ob[l].append([g,v.GetNetname(),k])
        add+=1; break
for z in list(b.Zones()):
    if z.GetNetname() in('VBAT','VBUS') : b.Remove(z)
print('widened',n,'extra vias',add); pcbnew.ZONE_FILLER(b).Fill(b.Zones()); pcbnew.SaveBoard(sys.argv[2],b); pcbnew.WriteDRCReport(b,sys.argv[2].replace('.kicad_pcb','.drc.txt'),pcbnew.EDA_UNITS_MILLIMETRES,True)

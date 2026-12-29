import pcbnew,math,sys,json
sys.path.insert(0,'.'); import design as D
from pcbnew import FromMM as M, VECTOR2I as V
OX,OY=100,100
def pt(x,y): return V(M(OX+x),M(OY-y))
b=pcbnew.BOARD(); b.SetCopperLayerCount(4)
ds=b.GetDesignSettings(); ds.SetBoardThickness(M(1.2))
ds.m_TrackMinWidth=M(.127); ds.m_ViasMinSize=M(.45); ds.m_MinThroughDrill=M(.2); ds.m_MinClearance=M(.127); ds.m_CopperEdgeClearance=M(.3); ds.m_HoleClearance=M(.2); ds.m_HoleToHoleMin=M(.25)
nets={}
for p in D.P.values():
    for n in p['nets'].values():
        if n not in nets: ni=pcbnew.NETINFO_ITEM(b,n); b.Add(ni); nets[n]=ni
ns=ds.m_NetSettings; dn=ns.m_DefaultNetClass; dn.SetTrackWidth(M(.15)); dn.SetClearance(M(.13)); dn.SetViaDiameter(M(.5)); dn.SetViaDrill(M(.25))
POWER=['VBUS','VUSB','VSYS','VBAT','BATT_IN','BATT_F','5V_LED','LED_SW','BB_L1','BB_L2','MOT_BIG_N','MOT_SMALL_N']
pw=pcbnew.NETCLASS('Power'); pw.SetTrackWidth(M(.25)); pw.SetClearance(M(.13)); pw.SetViaDiameter(M(.5)); pw.SetViaDrill(M(.25)); ns.m_NetClasses['Power']=pw
for n in POWER: ns.m_NetClassPatternAssignments.append((n,'Power')) if hasattr(ns,'m_NetClassPatternAssignments') else None
# outline
pts=[]
for o in D.OUTLINE:
    if o[0]=='U': pts.append(o)
    else: pts.append(o)
def line(a,c):
    s=pcbnew.PCB_SHAPE(b); s.SetShape(pcbnew.SHAPE_T_SEGMENT); s.SetStart(pt(*a)); s.SetEnd(pt(*c)); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(M(.1)); b.Add(s)
prev=None; first=None; poly=[]
def go(p):
    global prev,first
    if prev is None: first=p
    elif math.dist(prev,p)>1e-6: line(prev,p)
    prev=p; poly.append(p)
for o in pts:
    if o[0]=='U':
        _,cx,cy,r=o; dn=cy>0; a=(cx-r,cy) if dn else (cx+r,cy); c=(cx+r,cy) if dn else (cx-r,cy); go(a)
        s=pcbnew.PCB_SHAPE(b); s.SetShape(pcbnew.SHAPE_T_ARC); s.SetArcGeometry(pt(*a),pt(cx,cy-r if dn else cy+r),pt(*c)); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(M(.1)); b.Add(s)
        for k in range(1,16): t=(math.pi if dn else 0)+math.pi*k/16; poly.append((cx+r*math.cos(t),cy+r*math.sin(t)))
        prev=c; poly.append(c)
    else: go(o)
line(prev,first)
for x,y,d in D.HOLES:
    s=pcbnew.PCB_SHAPE(b); s.SetShape(pcbnew.SHAPE_T_CIRCLE); s.SetCenter(pt(x,y)); s.SetEnd(pt(x+d/2,y)); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(M(.1)); b.Add(s)
from shapely.geometry import Polygon,Point,box
from shapely import affinity
PO=Polygon(poly); inner=PO.buffer(-.55)
def load(fp):
    l,n=fp.split(':'); d='./lib.pretty' if l=='lib' else f'/usr/share/kicad/footprints/{l}.pretty'; f=pcbnew.FootprintLoad(d,n); assert f,fp; f.SetFPID(pcbnew.LIB_ID(l,n)); return f
def crt(f):
    lay=pcbnew.B_CrtYd if f.IsFlipped() else pcbnew.F_CrtYd; f.BuildCourtyardCaches() if hasattr(f,'BuildCourtyardCaches') else None
    ps=f.GetCourtyard(lay)
    if ps.OutlineCount():
        o=ps.Outline(0); q=[(pcbnew.ToMM(o.CPoint(i).x)-OX,OY-pcbnew.ToMM(o.CPoint(i).y)) for i in range(o.PointCount())]; return Polygon(q).buffer(0)
    bb=f.GetBoundingBox(False,False); return box(pcbnew.ToMM(bb.GetLeft())-OX,OY-pcbnew.ToMM(bb.GetBottom()),pcbnew.ToMM(bb.GetRight())-OX,OY-pcbnew.ToMM(bb.GetTop()))
def thpads(f):
    out=[]
    for p in f.Pads():
        if p.GetDrillSize().x>0: q=p.GetPosition(); out.append(Point(pcbnew.ToMM(q.x)-OX,OY-pcbnew.ToMM(q.y)).buffer(max(pcbnew.ToMM(p.GetSize().x),pcbnew.ToMM(p.GetSize().y))/2+.2))
    return out
occ={'F':[],'B':[Point(x,y).buffer(r) for x,y,r in D.BACK_KEEPOUT]}; fps={}
def place(ref,x,y,rot,side):
    p=D.P[ref]; f=fps.get(ref)
    if f is None:
        f=load(p['fp']); f.SetReference(ref); f.SetValue(p['value']); b.Add(f); fps[ref]=f
        for pad in f.Pads():
            n=p['nets'].get(pad.GetNumber())
            if n: pad.SetNet(nets[n])
        for n in p['nets']: assert f.FindPadByNumber(n),(ref,n)
        f.Reference().SetVisible(True); f.Reference().SetTextSize(pcbnew.VECTOR2I(M(.7),M(.7))); f.Reference().SetTextThickness(M(.12)); f.Value().SetVisible(False)
    f.SetPosition(pt(x,y))
    if side=='B' and not f.IsFlipped(): f.Flip(f.GetPosition(),False)
    f.SetOrientationDegrees(rot); return f
warn=[]
for ref,p in D.P.items():
    if not p['pos']: continue
    f=place(ref,*p['pos']); s=p['pos'][3]; g=crt(f)
    for o in occ[s]:
        a=g.intersection(o).area
        if a>.05: warn.append((ref,round(a,2)))
    occ[s].append(g)
    for t in thpads(f): occ['F' if s=='B' else 'B'].append(t)
print('fixed-part overlaps',warn)
# antenna keep-out is in the module footprint; keep small parts out of it too
occ['B'].append(box(49.3,-1.5,56.5,18.5))
bad=[]
order=[r for r,p in D.P.items() if not p['pos']]; order.sort(key=lambda r:(0 if D.P[r]['fp'].startswith(('Diode','Inductor','Resistor_SMD:R_Array')) or '1206' in D.P[r]['fp'] else 1))
for ref in order:
    a,pn=D.P[ref]['near']; pad=fps[a].FindPadByNumber(pn).GetPosition(); ax,ay=pcbnew.ToMM(pad.x)-OX,OY-pcbnew.ToMM(pad.y)
    side='B' if (fps[a].IsFlipped() or a[0] in 'J') else 'B'
    best=None
    tree=occ[side]
    for rad in [k*.35 for k in range(0,60)]:
        n=max(1,int(2*math.pi*rad/.5))
        for k in range(n):
            t=2*math.pi*k/n; x,y=ax+rad*math.cos(t),ay+rad*math.sin(t)
            if not inner.contains(Point(x,y)): continue
            for rot in(0,90):
                f=place(ref,x,y,rot,side); g=crt(f)
                if not inner.contains(g) or any(g.buffer(.18).intersects(o) for o in tree): continue
                best=(x,y,rot,g); break
            if best: break
        if best: break
    if not best: bad.append(ref); continue
    tree.append(best[3])
print('unplaced',bad)
for r in fps.values(): pass
seen=set()

# ---- hook every surface-mount GND and 3V3 pad to its inner plane with a short track and a via ----
from shapely.geometry import LineString
from shapely.strtree import STRtree
CL=.15
def padpoly(p,l):
    ps=pcbnew.SHAPE_POLY_SET(); p.TransformShapeToPolygon(ps,l,0,M(.01))
    out=[]
    for k in range(ps.OutlineCount()):
        o=ps.Outline(k); out.append(Polygon([(pcbnew.ToMM(o.CPoint(i).x)-OX,OY-pcbnew.ToMM(o.CPoint(i).y)) for i in range(o.PointCount())]).buffer(0))
    return out
obs=[]   # (geom, net, layers)
holes=[]
for f in fps.values():
    for p in f.Pads():
        q=p.GetPosition(); c=(pcbnew.ToMM(q.x)-OX,OY-pcbnew.ToMM(q.y))
        ls=[l for l in(pcbnew.F_Cu,pcbnew.B_Cu) if p.IsOnLayer(l)]
        for l in ls:
            for g in padpoly(p,l): obs.append((g,p.GetNetname(),l))
        if p.GetDrillSize().x>0: holes.append((Point(c).buffer(max(pcbnew.ToMM(p.GetDrillSize().x),pcbnew.ToMM(p.GetDrillSize().y))/2),p.GetNetname()))
small=[g for g,n,l in obs if min(g.bounds[2]-g.bounds[0],g.bounds[3]-g.bounds[1])<1.6]
KO=[box(48.5,-1.5,57,18.5)]+[Point(x,y).buffer(d/2) for x,y,d in D.HOLES]
contact=[box(x-s/2-.3,y-s/2-.3,x+s/2+.3,y+s/2+.3) for x,y,s in[(p['pos'][0],p['pos'][1],int(p['fp'][-2:])/10) for p in D.P.values() if 'BTN_' in p['fp']]]
okv=PO.buffer(-.6); nofan=[]; nf=0
def clear_via(c,net):
    v=Point(c).buffer(.25); 
    if not okv.contains(v) or any(k.distance(v)<.35 for k in KO) or any(k.intersects(v) for k in contact): return False
    if any(g.distance(v)<CL for g,n,l in obs if n!=net): return False
    if any(g.distance(v)<.08 for g in small): return False   # keep vias out of small pads, or they steal solder
    if any(h.distance(Point(c).buffer(.125))<.3 for h,n in holes): return False
    return True
def clear_tr(a,c,net,l,w): 
    t=LineString([a,c]).buffer(w/2); return not any(g.distance(t)<CL for g,n,ll in obs if ll==l and n!=net)
c3=fps['U3'].GetPosition()
for p in fps['U3'].Pads():
    if p.GetNumber() in('3','7','9'):
        q=p.GetPosition(); e=V(c3.x+int((q.x-c3.x)*.45),q.y); tr=pcbnew.PCB_TRACK(b); tr.SetStart(q); tr.SetEnd(e); tr.SetWidth(M(.24)); tr.SetLayer(pcbnew.B_Cu); tr.SetNet(nets['GND']); tr.SetLocked(True); b.Add(tr)
for ref,f in fps.items():
    for p in f.Pads():
        net=p.GetNetname()
        if ref=='U3' and p.GetNumber() in('3','7','9'): continue
        if net not in('GND','3V3') or p.GetDrillSize().x>0 or p.GetNumber()=='' : continue
        if ref=='U5' and p.GetNumber()=='41': continue
        q=p.GetPosition(); a=(pcbnew.ToMM(q.x)-OX,OY-pcbnew.ToMM(q.y)); l=pcbnew.B_Cu if f.IsFlipped() else pcbnew.F_Cu
        sz=p.GetBoundingBox(); big=min(pcbnew.ToMM(sz.GetWidth()),pcbnew.ToMM(sz.GetHeight())); w=.3 if big>.5 else .2
        done=False
        if 'BTN_' in D.P[ref]['fp']:   # contacts: one via per pad group, outside the contact
            if (ref,p.GetNumber()) in seen: continue
        for rad in [.45+.1*k for k in range(0,34)]:
            for k in range(24):
                t=2*math.pi*k/24; c=(a[0]+rad*math.cos(t),a[1]+rad*math.sin(t))
                if clear_via(c,net) and clear_tr(a,c,net,l,w):
                    tr=pcbnew.PCB_TRACK(b); tr.SetStart(pt(*a)); tr.SetEnd(pt(*c)); tr.SetWidth(M(w)); tr.SetLayer(l); tr.SetNet(nets[net]); tr.SetLocked(True); b.Add(tr)
                    v=pcbnew.PCB_VIA(b); v.SetPosition(pt(*c)); v.SetWidth(M(.5)); v.SetDrill(M(.25)); v.SetNet(nets[net]); v.SetLocked(True); b.Add(v)
                    g=Point(c).buffer(.25); obs+=[(g,net,pcbnew.F_Cu),(g,net,pcbnew.B_Cu),(LineString([a,c]).buffer(w/2),net,l)]; holes.append((Point(c).buffer(.125),net)); done=True; nf+=1; break
            if done: break
        if 'BTN_' in D.P[ref]['fp'] and done: seen.add((ref,p.GetNumber()))
        if not done: nofan.append((ref,p.GetNumber(),net))
print('plane vias',nf,'pads still needing one',nofan)
def zone(net,layer,pr=0):
    z=pcbnew.ZONE(b); z.SetLayer(layer); z.SetNet(nets[net]); o=z.Outline(); o.NewOutline()
    for x,y in PO.buffer(-.4).exterior.coords[:-1]: o.Append(M(OX+x),M(OY-y))
    z.SetLocalClearance(M(.2)); z.SetMinThickness(M(.2)); z.SetThermalReliefGap(M(.2)); z.SetThermalReliefSpokeWidth(M(.3)); z.SetAssignedPriority(pr); z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS); b.Add(z); return z
b.SetLayerName(pcbnew.In1_Cu,'GND'); b.SetLayerName(pcbnew.In2_Cu,'3V3')
zone('GND',pcbnew.In1_Cu); zone('3V3',pcbnew.In2_Cu)
b.SetLayerType(pcbnew.In1_Cu,pcbnew.LT_POWER); b.SetLayerType(pcbnew.In2_Cu,pcbnew.LT_POWER)
b.SetFileName('./placed.kicad_pcb'); pcbnew.SaveBoard('./placed.kicad_pcb',b)
json.dump({'poly':poly},open('./poly.json','w'))
for d in list(b.GetDrawings()):
    if d.GetLayer()==pcbnew.Edge_Cuts: b.Remove(d)
q=PO.buffer(-.22,join_style=2); q=q if q.geom_type=='Polygon' else max(q.geoms,key=lambda g:g.area); q=q.simplify(.01); cs=list(q.exterior.coords)
for a,c in zip(cs,cs[1:]): line(a,c)
for x,y,d in D.HOLES:
    s=pcbnew.PCB_SHAPE(b); s.SetShape(pcbnew.SHAPE_T_CIRCLE); s.SetCenter(pt(x,y)); s.SetEnd(pt(x+d/2+.22,y)); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(M(.1)); b.Add(s)
print('dsn',pcbnew.ExportSpecctraDSN(b,'./board.dsn'))

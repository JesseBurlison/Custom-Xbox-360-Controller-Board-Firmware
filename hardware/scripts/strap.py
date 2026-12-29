import pcbnew,sys,math,heapq,json; sys.path.insert(0,'.'); import design as D
from pcbnew import VECTOR2I as V
M=lambda v:pcbnew.FromMM(float(v))
from shapely.geometry import Polygon,Point,LineString,box
import numpy as np
b=pcbnew.LoadBoard(sys.argv[1]); nt=b.GetNetsByName(); mm=lambda v:(pcbnew.ToMM(v.x),pcbnew.ToMM(v.y)); LY=[pcbnew.F_Cu,pcbnew.B_Cu]
PO=Polygon([(100+x,100-y) for x,y in json.load(open('poly.json'))['poly']]); holes=[Point(100+x,100-y).buffer(d/2) for x,y,d in D.HOLES]
con=[box(100+p['pos'][0]-h,100-p['pos'][1]-h,100+p['pos'][0]+h,100-p['pos'][1]+h) for p in D.P.values() if 'BTN_' in p['fp'] for h in [int(p['fp'][-2:])/20+.2]]
ob={l:[] for l in LY}; th=[]
for t in b.GetTracks():
    a,e=mm(t.GetStart()),mm(t.GetEnd()); w=pcbnew.ToMM(t.GetWidth())/2; v=t.Type()==pcbnew.PCB_VIA_T
    g=Point(a).buffer(w) if v or a==e else LineString([a,e]).buffer(w)
    for l in LY:
        if t.IsOnLayer(l): ob[l].append((g,t.GetNetname(),v))
    if v: th.append((Point(a),t.GetNetname(),.25))
for f in b.GetFootprints():
    for p in f.Pads():
        for l in LY:
            if p.IsOnLayer(l):
                ps=pcbnew.SHAPE_POLY_SET(); p.TransformShapeToPolygon(ps,l,0,M(.005))
                for k in range(ps.OutlineCount()): ob[l].append((Polygon([mm(ps.Outline(k).CPoint(i)) for i in range(ps.Outline(k).PointCount())]).buffer(0),p.GetNetname(),'pad'))
        if p.GetDrillSize().x>0: th.append((Point(mm(p.GetPosition())),p.GetNetname(),pcbnew.ToMM(p.GetSize().x)/2))
def vias(net,ref,num,want,rmax=5):
    f=b.FindFootprintByReference(ref); c=[mm(p.GetPosition()) for p in f.Pads() if p.GetNumber()==num][0]; got=[]; l=pcbnew.B_Cu
    # start points: anywhere already on this net's copper close by
    src=[c]+[mm(t.GetPosition()) for t in b.GetTracks() if t.GetNetname()==net and t.IsOnLayer(l) and math.dist(mm(t.GetPosition()),c)<4]
    cand=sorted(((math.dist(s,c)+r,s,(s[0]+r*math.cos(k*math.pi/12),s[1]+r*math.sin(k*math.pi/12))) for s in src for r in np.arange(.55,3.2,.15) for k in range(24)),key=lambda z:z[0])
    for _,s,q in cand:
        if len(got)>=want: break
        g=Point(q).buffer(.25)
        if not PO.buffer(-.55).contains(g) or any(h.distance(g)<.35 for h in holes+con) or any(math.dist(q,o)<.6 for o in got) or any(p.distance(Point(q))<.52 for p,_,r in th): continue
        if any(x.distance(g)<.14 for L in LY for x,n,_ in ob[L] if n!=net) or any(k=='pad' and x.distance(g)<.08 for x,n,k in ob[l] if n==net): continue
        w=None
        for ww in(.8,.6,.4,.3):
            tr=LineString([s,q]).buffer(ww/2)
            if not any(x.distance(tr)<.14 for x,n,_ in ob[l] if n!=net): w=ww; break
        if not w: continue
        v=pcbnew.PCB_VIA(b); v.SetPosition(V(M(q[0]),M(q[1]))); v.SetWidth(M(.5)); v.SetDrill(M(.25)); v.SetNet(nt[net]); b.Add(v)
        t=pcbnew.PCB_TRACK(b); t.SetStart(V(M(s[0]),M(s[1]))); t.SetEnd(v.GetPosition()); t.SetWidth(M(w)); t.SetLayer(l); t.SetNet(nt[net]); b.Add(t)
        for L in LY: ob[L].append((g,net,True))
        ob[l].append((LineString([s,q]).buffer(w/2),net,False)); th.append((Point(q),net,.25)); got.append(q)
    return got
def strap(net,A,Z,width,pr):
    a,z=vias(net,*A,5),vias(net,*Z,5); print(net,'vias',len(a),len(z))
    G=.25; bad=[p for p,n,_ in th if n=='3V3']; X0,Y0=40,50; NX,NY=int(122/G),int(68/G); T=np.zeros((NY,NX),bool); cost=np.ones((NY,NX))
    yy,xx=np.mgrid[0:NY,0:NX]; px,py=X0+(xx+.5)*G,Y0+(yy+.5)*G
    for p in bad: T|=np.hypot(px-p.x,py-p.y)<width/2+.55
    for p,n,r in th:
        if n!=net: cost+=3*(np.hypot(px-p.x,py-p.y)<width/2+r)
    for h in holes: T|=np.hypot(px-h.centroid.x,py-h.centroid.y)<width/2+2.6*(h.area>10)+1.2*(h.area<=10)+.3
    inn=PO.buffer(-.5-width/2); from shapely import vectorized as sv; T|=~sv.contains(inn,px,py)
    c=lambda q:(int((np.mean([k[1] for k in q])-Y0)/G),int((np.mean([k[0] for k in q])-X0)/G)); s,e=c(a),c(z)
    for q in(s,e): T[max(0,q[0]-6):q[0]+7,max(0,q[1]-6):q[1]+7]=False
    d={s:0};pq=[(0,s)];par={}
    while pq:
        dd,u=heapq.heappop(pq)
        if u==e: break
        if dd>d[u]: continue
        for dj,di in((0,1),(1,0),(0,-1),(-1,0),(1,1),(1,-1),(-1,1),(-1,-1)):
            v=(u[0]+dj,u[1]+di)
            if 0<=v[0]<NY and 0<=v[1]<NX and not T[v]:
                nd=dd+math.hypot(dj,di)*cost[v]
                if nd<d.get(v,1e9): d[v]=nd; par[v]=u; heapq.heappush(pq,(nd,v))
    if e not in par: print('  no path at width',width); return False
    p=[e]
    while p[-1] in par: p.append(par[p[-1]])
    ln=LineString([(X0+(i+.5)*G,Y0+(j+.5)*G) for j,i in p]).simplify(.3); from shapely.ops import unary_union
    sh=unary_union([ln.buffer(width/2)]+[LineString(sorted(q)+[ln.interpolate(0) if False else q[0]]).convex_hull.buffer(.5) for q in(a,z)]); sh=sh if sh.geom_type=='Polygon' else max(sh.geoms,key=lambda g:g.area)
    zn=pcbnew.ZONE(b); zn.SetLayer(pcbnew.In2_Cu); zn.SetNet(nt[net]); o=zn.Outline(); o.NewOutline()
    for x,y in list(sh.exterior.coords)[:-1]: o.Append(M(x),M(y))
    zn.SetLocalClearance(M(.2)); zn.SetMinThickness(M(.2)); zn.SetPadConnection(pcbnew.ZONE_CONNECTION_FULL); zn.SetAssignedPriority(pr); b.Add(zn)
    print('  strip',round(ln.length,1),'mm long,',width,'mm wide'); return True
for w in(3.5,3,2.5,2,1.5):
    if strap('VBAT',('Q1','2'),('U2','6'),w,20): break
pcbnew.ZONE_FILLER(b).Fill(b.Zones()); b.BuildConnectivity(); pcbnew.SaveBoard(sys.argv[2],b); pcbnew.WriteDRCReport(b,sys.argv[2].replace('.kicad_pcb','.drc.txt'),pcbnew.EDA_UNITS_MILLIMETRES,True)

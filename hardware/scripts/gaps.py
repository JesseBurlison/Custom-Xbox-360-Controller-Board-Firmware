# closes leftover connections on the routed board with a two-layer A* search
import pcbnew,sys,math,heapq,json,re,numpy as np
from pcbnew import FromMM as M,VECTOR2I as V
sys.path.insert(0,'.'); import design as D
from shapely.geometry import Polygon,Point,LineString,box
from scipy import ndimage as nd
src,out=sys.argv[1:3]; b=pcbnew.LoadBoard(src); G=.05; W=.15; CL=.135; VR=.25
PO=Polygon(json.load(open('poly.json'))['poly']); X0,Y0=-60,-18; NX=int(122/G); NY=int(68/G)
mm=lambda v:(pcbnew.ToMM(v.x)-100,100-pcbnew.ToMM(v.y)); LY=[pcbnew.F_Cu,pcbnew.B_Cu]
yy,xx=np.mgrid[0:NY,0:NX]; 
def ras(shape,buf,arr):
    g=shape.buffer(buf); 
    for p in(g.geoms if hasattr(g,'geoms') else [g]):
        x0,y0,x1,y1=p.bounds; i0,i1=max(0,int((x0-X0)/G)),min(NX,int((x1-X0)/G)+2); j0,j1=max(0,int((y0-Y0)/G)),min(NY,int((y1-Y0)/G)+2)
        if i1<=i0 or j1<=j0: continue
        from skimage.draw import polygon as dp
        c=np.array(p.exterior.coords); r,cc=dp((c[:,1]-Y0)/G-j0-.5,(c[:,0]-X0)/G-i0-.5,(j1-j0,i1-i0)); arr[j0:j1,i0:i1][r,cc]=True
def poly(it,l):
    ps=pcbnew.SHAPE_POLY_SET(); it.TransformShapeToPolygon(ps,l,0,M(.005)); return [Polygon([mm(ps.Outline(k).CPoint(i)) for i in range(ps.Outline(k).PointCount())]).buffer(0) for k in range(ps.OutlineCount())]
def items():
    o=[]
    for t in b.GetTracks():
        a,e=mm(t.GetStart()),mm(t.GetEnd()); w=pcbnew.ToMM(t.GetWidth())/2
        if t.Type()==pcbnew.PCB_VIA_T: 
            for l in LY: o.append((Point(a).buffer(w),t.GetNetname(),l))
            o.append((Point(a).buffer(pcbnew.ToMM(t.GetDrill())/2),t.GetNetname(),'hole'))
        else: o.append((LineString([a,e]).buffer(w) if a!=e else Point(a).buffer(w),t.GetNetname(),t.GetLayer()))
    for f in b.GetFootprints():
        for p in f.Pads():
            for l in LY:
                if p.IsOnLayer(l): o+=[(g,p.GetNetname(),l) for g in poly(p,l)]
            if p.GetDrillSize().x>0: o.append((Point(mm(p.GetPosition())).buffer(max(pcbnew.ToMM(p.GetDrillSize().x),pcbnew.ToMM(p.GetDrillSize().y))/2),p.GetNetname(),'hole'))
    return o
KO=[box(48.7,-1,57,18)]
def route(net,A,B):
    """A, B: lists of (geom, layer) copper pieces to join"""
    it=items(); T=[np.zeros((NY,NX),bool) for _ in LY]; Vb=np.zeros((NY,NX),bool)
    inside=np.zeros((NY,NX),bool); ras(PO,-.3-W/2,inside); vin=np.zeros((NY,NX),bool); ras(PO,-.3-VR,vin)
    for i in range(2): T[i]|=~inside
    Vb|=~vin
    for x,y,d in D.HOLES:
        for i in range(2): ras(Point(x,y).buffer(d/2),.3+W/2,T[i])
        ras(Point(x,y).buffer(d/2),.3+VR,Vb)
    for k in KO:
        for i in range(2): ras(k,.05,T[i])
        ras(k,VR,Vb)
    for g,n,l in it:
        if l=='hole': ras(g,.26+.125,Vb); 
        if n==net: 
            continue
        if l=='hole':
            for i in range(2): ras(g,.2+W/2,T[i])
        else: ras(g,CL+W/2,T[LY.index(l)]); ras(g,CL+VR,Vb)
    for g,n,l in it:
        if n==net and l==pcbnew.B_Cu or n==net and l==pcbnew.F_Cu:
            if min(g.bounds[2]-g.bounds[0],g.bounds[3]-g.bounds[1])<1.2 and g.area>.1: ras(g,VR+.05,Vb)
    for p in D.P.values():
        if 'BTN_' in p['fp']: h=int(p['fp'][-2:])/20; ras(box(p['pos'][0]-h,p['pos'][1]-h,p['pos'][0]+h,p['pos'][1]+h),.2+VR,Vb)
    S=[np.zeros((NY,NX),bool) for _ in LY]; E=[np.zeros((NY,NX),bool) for _ in LY]
    for g,l in A: ras(g,-.02,S[LY.index(l)])
    for g,l in B: ras(g,-.02,E[LY.index(l)])
    for i in range(2): T[i]&=~(S[i]|E[i]) | False
    ex=np.argwhere(E[0]|E[1]); ec=ex.mean(0); er=np.hypot(*(ex-ec).T).max()
    H=lambda j,i:max(0,math.hypot(j-ec[0],i-ec[1])-er)
    dist={};pq=[];par={}
    for l in range(2):
        for j,i in np.argwhere(S[l]): dist[(l,j,i)]=0; heapq.heappush(pq,(H(j,i),0,l,j,i))
    N=[(0,1,1),(1,0,1),(0,-1,1),(-1,0,1),(1,1,1.4142),(1,-1,1.4142),(-1,1,1.4142),(-1,-1,1.4142)]
    while pq:
        f,d,l,j,i=heapq.heappop(pq)
        if d>dist.get((l,j,i),1e9): continue
        if E[l][j,i]:
            path=[(l,j,i)]
            while path[-1] in par: path.append(par[path[-1]])
            return path[::-1]
        for dj,di,c in N:
            jj,ii=j+dj,i+di
            if 0<=jj<NY and 0<=ii<NX and not T[l][jj,ii]:
                nd_=d+c
                if nd_<dist.get((l,jj,ii),1e9): dist[(l,jj,ii)]=nd_; par[(l,jj,ii)]=(l,j,i); heapq.heappush(pq,(nd_+H(jj,ii),nd_,l,jj,ii))
        if not Vb[j,i] and not T[1-l][j,i]:
            nd_=d+30
            if nd_<dist.get((1-l,j,i),1e9): dist[(1-l,j,i)]=nd_; par[(1-l,j,i)]=(l,j,i); heapq.heappush(pq,(nd_+H(j,i),nd_,1-l,j,i))
    return None
def clusters(net):
    it=[(g,l) for g,n,l in items() if n==net and l!='hole']; vias=[Point(mm(t.GetStart())) for t in b.GetTracks() if t.Type()==pcbnew.PCB_VIA_T and t.GetNetname()==net]
    vias+=[Point(mm(p.GetPosition())) for f in b.GetFootprints() for p in f.Pads() if p.GetNetname()==net and p.GetDrillSize().x>0]
    par=list(range(len(it)))
    def fd(a):
        while par[a]!=a: a=par[a]
        return a
    for a in range(len(it)):
        for c in range(a):
            if it[a][1]==it[c][1] and it[a][0].intersects(it[c][0]): par[fd(a)]=fd(c)
    for v in vias:
        k=[a for a in range(len(it)) if it[a][0].contains(v)]
        for a in k[1:]: par[fd(a)]=fd(k[0])
    cl={}
    for a in range(len(it)): cl.setdefault(fd(a),[]).append(it[a])
    return sorted(cl.values(),key=lambda c:-sum(g.area for g,_ in c))
nt=b.GetNetsByName()
P=lambda s:V(M(float(100+X0+(s[2]+.5)*G)),M(float(100-(Y0+(s[1]+.5)*G))))
def join(net):
    added=[]
    for _ in range(14):
        c=clusters(net)
        if len(c)<2: return True,added
        p=route(net,c[-1],[q for k in c[:-1] for q in k])
        if not p: return False,added
        seg=[p[0]]
        for a,q,z in zip(p,p[1:],p[2:]):
            if q[0]!=a[0] or z[0]!=q[0] or (q[1]-a[1],q[2]-a[2])!=(z[1]-q[1],z[2]-q[2]): seg.append(q)
        seg.append(p[-1])
        for a,q in zip(seg,seg[1:]):
            t=None
            if a[0]!=q[0]: t=pcbnew.PCB_VIA(b); t.SetPosition(P(a)); t.SetWidth(M(.5)); t.SetDrill(M(.25))
            elif a[1:]!=q[1:]: t=pcbnew.PCB_TRACK(b); t.SetStart(P(a)); t.SetEnd(P(q)); t.SetWidth(M(W)); t.SetLayer(LY[a[0]])
            if t: t.SetNet(nt[net]); b.Add(t); added.append(t)
    return False,added
def lift(net): ts=[t for t in b.GetTracks() if t.GetNetname()==net and not t.IsLocked()]; [b.Remove(t) for t in ts]; return ts
left=[]
for net in sys.argv[3].split(','):
    ok,ad=join(net); print(net,ok,flush=True)
    if ok: continue
    for v in sys.argv[4].split(','):
        if v==net: continue
        old=lift(v); ok1,a1=join(net); ok2,a2=(join(v) if ok1 else (False,[]))
        print('  lift',v,ok1,ok2,flush=True)
        if ok1 and ok2: ok=True; break
        for t in a1+a2: b.Remove(t)
        for t in old: b.Add(t)
    if not ok: left.append(net)
print('still open',left)
pcbnew.ZONE_FILLER(b).Fill(b.Zones()); pcbnew.SaveBoard(out,b); pcbnew.WriteDRCReport(b,out.replace('.kicad_pcb','.drc.txt'),pcbnew.EDA_UNITS_MILLIMETRES,True)

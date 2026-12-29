# resistance between two pads of a net, from a 0.15 mm resistor grid over the real copper (1 oz outer layers)
import pcbnew,sys,math,numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.linalg import spsolve
b=pcbnew.LoadBoard(sys.argv[1]); LY=[pcbnew.F_Cu,pcbnew.In2_Cu,pcbnew.B_Cu]; RS=[.0005,.001,.0005]; G=.15; X0,Y0=40,50; NX,NY=int(122/G),int(68/G)
from skimage.draw import polygon as dp
def ras(ps,arr):
    for k in range(ps.OutlineCount()):
        o=ps.Outline(k); c=np.array([(pcbnew.ToMM(o.CPoint(i).x),pcbnew.ToMM(o.CPoint(i).y)) for i in range(o.PointCount())]); r,cc=dp((c[:,1]-Y0)/G-.5,(c[:,0]-X0)/G-.5,(NY,NX)); arr[r,cc]=True
        for h in range(ps.HoleCount(k)):
            q=ps.Hole(k,h); c=np.array([(pcbnew.ToMM(q.CPoint(i).x),pcbnew.ToMM(q.CPoint(i).y)) for i in range(q.PointCount())]); r,cc=dp((c[:,1]-Y0)/G-.5,(c[:,0]-X0)/G-.5,(NY,NX)); arr[r,cc]=False
def R(net,a,z):
    cu=[np.zeros((NY,NX),bool) for _ in LY]; via=[]
    for zn in b.Zones():
        if zn.GetNetname()==net and zn.GetLayer() in LY: ras(zn.GetFilledPolysList(zn.GetLayer()),cu[LY.index(zn.GetLayer())])
    its=[t for t in b.GetTracks() if t.GetNetname()==net]+[p for f in b.GetFootprints() for p in f.Pads() if p.GetNetname()==net]
    for t in its:
        for i,l in enumerate(LY):
            if not t.IsOnLayer(l): continue
            if isinstance(t,pcbnew.PAD): ps=pcbnew.SHAPE_POLY_SET(); t.TransformShapeToPolygon(ps,l,0,pcbnew.FromMM(.01)); ras(ps,cu[i])
            else:
                from shapely.geometry import LineString,Point
                a_,e_=t.GetStart(),t.GetEnd(); a_=(pcbnew.ToMM(a_.x),pcbnew.ToMM(a_.y)); e_=(pcbnew.ToMM(e_.x),pcbnew.ToMM(e_.y)); h=max(pcbnew.ToMM(t.GetWidth())/2,.12)
                q=(Point(a_) if a_==e_ else LineString([a_,e_])).buffer(h); c=np.array(q.exterior.coords); r,cc=dp((c[:,1]-Y0)/G-.5,(c[:,0]-X0)/G-.5,(NY,NX)); cu[i][r,cc]=True
        d=t.GetDrill() if isinstance(t,pcbnew.PCB_VIA) else (t.GetDrillSize().x if isinstance(t,pcbnew.PAD) else 0)
        if d: q=t.GetPosition(); via.append((int((pcbnew.ToMM(q.y)-Y0)/G),int((pcbnew.ToMM(q.x)-X0)/G)))
    idx=-np.ones((3,NY,NX),int); m=np.stack(cu); idx[m]=np.arange(m.sum()); I=[];J=[];g=[]
    for l in range(3):
        for A,B in((idx[l][:,:-1],idx[l][:,1:]),(idx[l][:-1],idx[l][1:])): k=(A>=0)&(B>=0); I+=list(A[k]);J+=list(B[k]);g+=[1/RS[l]]*k.sum()
    for j,i in via:
        for p,q in((0,1),(1,2),(0,2)):
            if idx[p,j,i]>=0 and idx[q,j,i]>=0: I.append(idx[p,j,i]);J.append(idx[q,j,i]);g.append(1/.0012)
    def pad(r):
        f=b.FindFootprintByReference(r[0]); n=[]
        for p in f.Pads():
            if p.GetNumber()==r[1]:
                c=p.GetPosition(); j,i=int((pcbnew.ToMM(c.y)-Y0)/G),int((pcbnew.ToMM(c.x)-X0)/G); n+=[idx[l,j,i] for l in range(3) if idx[l,j,i]>=0]
        return n
    N=int(m.sum()); I,J,g=map(np.array,(I,J,g)); L=coo_matrix((np.r_[-g,-g],(np.r_[I,J],np.r_[J,I])),(N,N)).tolil(); L=coo_matrix((np.r_[-g,-g,g,g],(np.r_[I,J,I,J],np.r_[J,I,I,J])),(N,N)).tocsr()
    sa,sz=pad(a),pad(z); big=1e7; D=np.full(N,1e-9); D[sz]+=big; D[sa]+=0; rhs=np.zeros(N); rhs[sa]=1/len(sa)
    from scipy.sparse import diags
    v=spsolve(L+diags(D),rhs); return v[sa].mean()*1000
for net,a,z,amp in(('BATT_IN',('J2','1'),('F2','1'),1.2),('BATT_F',('F2','2'),('Q1','3'),1.2),('VBAT',('Q1','2'),('U2','6'),1.2),('VSYS',('U2','2'),('U3','5'),1.0),('VSYS',('U2','2'),('L2','1'),.6),('VSYS',('U2','2'),('J8','1'),.3),('VSYS',('U2','2'),('J9','1'),.3),('VUSB',('F1','2'),('U2','3'),1.0),('VBUS',('J1','A4'),('F1','1'),1.0),('5V_LED',('U4','6'),('D7','4'),.2),('BB_L1',('U3','4'),('L1','1'),1.5),('BB_L2',('U3','2'),('L1','2'),1.5),('LED_SW',('U4','5'),('L2','2'),.8)):
    try: r=R(net,a,z); print(f'{net:8s} {a[0]}->{z[0]}: {r:6.1f} mOhm, {r*amp:5.0f} mV at {amp} A')
    except Exception as e: print(net,a,z,'?',e)

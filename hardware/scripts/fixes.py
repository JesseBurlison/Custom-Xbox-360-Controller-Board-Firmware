# after the outside review: clear all copper layers under the antenna, and bring values in line with design.py
import pcbnew,sys; sys.path.insert(0,'.'); import design as D
b=pcbnew.LoadBoard(sys.argv[1]); M=lambda v:pcbnew.FromMM(float(v))
z=pcbnew.ZONE(b); z.SetIsRuleArea(True); z.SetDoNotAllowCopperPour(True); z.SetDoNotAllowTracks(False); z.SetDoNotAllowVias(False); z.SetDoNotAllowPads(False); z.SetDoNotAllowFootprints(False); z.SetZoneName('antenna'); z.SetLayer(pcbnew.In1_Cu)
o=z.Outline(); o.NewOutline()
for x,y in((48.2,-4),(60,-4),(60,23),(48.2,23)): o.Append(M(100+x),M(100-y))
b.Add(z); n=[]
for f in b.GetFootprints():
    p=D.P[f.GetReference()] if f.GetReference() in D.P else None
    if p and f.GetValue()!=p['value']: n.append((f.GetReference(),f.GetValue(),p['value'])); f.SetValue(p['value'])
    if p and p['value'].startswith('DNP'): f.SetAttributes(f.GetAttributes()|pcbnew.FP_EXCLUDE_FROM_BOM|pcbnew.FP_EXCLUDE_FROM_POS_FILES)
pcbnew.ZONE_FILLER(b).Fill(b.Zones()); print(n)
from shapely.geometry import Polygon,box
for l in(pcbnew.F_Cu,pcbnew.In1_Cu,pcbnew.In2_Cu,pcbnew.B_Cu):
    a=0
    for q in b.Zones():
        if q.GetIsRuleArea() or q.GetLayer()!=l: continue
        s=q.GetFilledPolysList(l)
        for k in range(s.OutlineCount()): c=s.Outline(k); a+=Polygon([(pcbnew.ToMM(c.CPoint(i).x)-100,100-pcbnew.ToMM(c.CPoint(i).y)) for i in range(c.PointCount())]).buffer(0).intersection(box(48.7,0,55,17)).area
    print(b.GetLayerName(l),'poured copper under the antenna',round(a,1),'mm2')
pcbnew.SaveBoard(sys.argv[2],b); pcbnew.WriteDRCReport(b,sys.argv[2].replace('.kicad_pcb','.drc.txt'),pcbnew.EDA_UNITS_MILLIMETRES,True)

#!/usr/bin/env python3
"""Neutral-pose occupancy screen. Requires numpy and vtk. Does not qualify hardware.

Covers imported STL solids, 7 bearing bore gauges and 14 component envelopes.
Finite samples can miss thin clashes. No cables, screws, latch coupon, servo ears,
horns, retaining collars, attachment hardware, adhesive, or load/thermal model.
"""
import vtk, numpy as np
from pathlib import Path
from vtk.util.numpy_support import vtk_to_numpy
from itertools import combinations
ROOT=Path(__file__).resolve().parents[1]
s=.20
meshes={}
def add(n,m,at=(0,0,0),head=False,angle=(0,0,0),off=0):
 if isinstance(m,str):
  r=vtk.vtkSTLReader(); r.SetFileName(str(ROOT/m));r.Update()
 elif isinstance(m,vtk.vtkAlgorithm):
  r=m;r.Update()
 else:r=vtk.vtkCubeSource();r.SetXLength(m[0]);r.SetYLength(m[1]);r.SetZLength(m[2]);r.Update()
 T=vtk.vtkTransform(); T.Translate(*at)
 if head:T.RotateX(90)
 for a,v in zip(angle,[T.RotateX,T.RotateY,T.RotateZ]):v(a)
 if off:T.Translate(0,0,off)
 t=vtk.vtkTransformPolyDataFilter();t.SetInputConnection(r.GetOutputPort());t.SetTransform(T);t.Update()
 assert t.GetOutput().GetNumberOfCells(),n
 l,u=np.array(t.GetOutput().GetBounds()).reshape(3,2).T
 start,end=(np.floor(l/s).astype(int),np.ceil(u/s).astype(int))
 p=vtk.vtkPolyDataToImageStencil();p.SetInputConnection(t.GetOutputPort());p.SetOutputOrigin(*((start+.461)*s));p.SetOutputSpacing(s,s,s);p.SetOutputWholeExtent(0,int((end-start)[0]-1),0,int((end-start)[1]-1),0,int((end-start)[2]-1));p.Update()
 d=vtk.vtkImageStencilToImage();d.SetInputConnection(p.GetOutputPort());d.SetInsideValue(1);d.SetOutsideValue(0);d.SetOutputScalarTypeToUnsignedChar();d.Update()
 a=vtk_to_numpy(d.GetOutput().GetPointData().GetScalars()).reshape(tuple(end-start),order='F').copy()
 meshes[n]=start,end,a
for n,z in zip('body_front body_rear floor tray servo_deck bearing_bridge carrier collar dock_male dock_female'.split(),[0,0,0,11.5,41.5,53,53,65,66.7,69.8]):add(n,'STL/'+n+'.stl',(0,0,z))
for n,pt,d in [('LiPo',(0,0,6.85),(42,37,8)),('C3',(0,-19,17.5),(25,21,7)),('MAX',(0,9,17.5),(20,19,7)),('coin',(0,-23,42),(12,6,12)),('SG90',(25.5,0,28),(14,26,29)),('OLED',(0,8.95,98),(32,4.1,35.5)),('mic',(0,15,111.5),(15,4,12)),('TTP',(0,-9.1,115.5),(14,12,3)),('header',(0,2.1,112),(16,9,6))]:add(n,d,pt)
for n in ['Bas_on','Bas_arka_YAN','Pleksi','Speaker','OLED_sag','OLED_sol']:add(n,str(next((ROOT/'head/STL').glob(n+'*.stl'))),(19.65*(('sag' in n)-('sol' in n)),6.4 if 'OLED' in n else 0,98),True)
for n,p,rot in [('core',(0,0,53),(0,90,0)),('yaw',(0,0,53),(0,0,11.25)),('transfer',(25.5,0,53),(0,-90,0)),('vertical',(25.5,0,53),(180,0,11.25))]:add(n,'STL/gear_test.stl',p,angle=rot,off=4.2)
add("base_rim","STL/base_rim.stl",(0,0,-2.2))
for n,pt,d in [
 ("SG90_L",(-25.5,0,28),(14,26,29)),("charger",(0,0,26),(18,30,7)),
 ("boost",(0,0,37),(18,35,9)),("MOSFET",(0,23,25.5),(15,10,7)),
 ("capacitor",(0,-23,26),(18,10,9))]:
 add(n,d,pt)
for n,p,rot in [
 ("core_L",(0,0,53),(0,-90,0)),
 ("transfer_L",(-25.5,0,53),(0,90,0)),
 ("vertical_L",(-25.5,0,53),(180,0,11.25))]:
 add(n,"STL/gear_test.stl",p,angle=rot,off=4.2)
for x in [-31.1,-14.2,-10.9,0,10.9,14.2,31.1]:
 gauge=vtk.vtkCylinderSource()
 gauge.SetRadius(3.5);gauge.SetHeight(3);gauge.SetResolution(96)
 add(f"bearing_{x}",gauge,(x,0,53 if x else 64.3),angle=(0,0,90) if x else (90,0,0))
lines=[
 "MINO v0.4 neutral-pose occupancy screen — not physical acceptance",
 f"Grid {s} mm; {len(meshes)} solids and envelopes; {len(meshes)*(len(meshes)-1)//2} pairs.",
 "Seven gear STLs, vertical gear phase 11.25 deg. Seven 7×3 mm bearing gauges.",
 "Finite resolution, one neutral pose only. Not a clearance, contact or tooth mesh proof.",
 "Excludes fasteners, retaining hardware, servo ears/horns, latch coupon, wiring and adhesives."
]
failures=0
for i,j in combinations(meshes,2):
 a,b,u=meshes[i];c,d,v=meshes[j];l=np.maximum(a,c);h=np.minimum(b,d)
 if np.min(h-l)<=0:continue
 x=u[tuple(map(slice,l-a,h-a))]&v[tuple(map(slice,l-c,h-c))]
 if x.any():
  failures+=1
  lines.append(f"FAIL {i}/{j}: sampled overlap {x.sum()*s**3:.3f} mm³")
lines.append(f"Overlapping pairs sampled: {failures}")

# The upper assembly is placed after closing the body, as are the floor and rim.
# A swept volume along Y is exactly a cumulative union on each voxel column.
core = ["tray","servo_deck","bearing_bridge","carrier","LiPo","C3","MAX","coin",
        "SG90","SG90_L","charger","boost","MOSFET","capacitor","core","yaw",
        "transfer","vertical","core_L","transfer_L","vertical_L"]
core.extend(name for name in meshes if name.startswith("bearing_"))
for shell, step in [("body_front",1),("body_rear",-1)]:
    a,b,u=meshes[shell]
    swept=np.maximum.accumulate(u[:,::step,:],axis=1)[:,::step,:]
    hits=[]
    for part in core:
        c,d,v=meshes[part]
        l=np.maximum(a,c)
        h=np.minimum(b,d)
        if np.min(h-l)<=0:continue
        if np.any(swept[tuple(map(slice,l-a,h-a))]&v[tuple(map(slice,l-c,h-c))]):
            hits.append(part)
    failures += len(hits)
    lines.append(f"{shell} straight Y insertion against {len(core)} fixed envelopes/parts: {hits or 'no sampled overlap'}")
# Back cap moves forward (+Y) onto the head after fitting bare modules.
cap="Bas_arka_YAN"
a,b,u=meshes[cap]
swept=np.maximum.accumulate(u[:,::-1,:],axis=1)[:,::-1,:]
hits=[]
for part in ["Bas_on","Speaker","OLED_sag","OLED_sol","OLED","mic","TTP","header","dock_female"]:
    c,d,v=meshes[part]
    l=np.maximum(a,c)
    h=np.minimum(b,d)
    if np.min(h-l)<=0:continue
    if np.any(swept[tuple(map(slice,l-a,h-a))]&v[tuple(map(slice,l-c,h-c))]):
        hits.append(part)
failures += len(hits)
lines.append(f"Rear head cap insertion against nine parts: {hits or 'no sampled overlap'}")

# Nominal cylindrical clearance gauges only. An actual self-tapper cuts its thread.
fixed=list(meshes)
for x,z,seat,join in [(x,17,-4,0) for x in (-35.3,35.3)] + [
        (x,z,-8.25,-4) for x in (-26.7,26.7) for z in (85.5,110.5)]:
    hits=[]
    for diameter,y0,y1 in [(4.2,-36,seat),(2,seat,join),(1.6,join,join+4)]:
        gauge=vtk.vtkCylinderSource()
        gauge.SetRadius(diameter/2)
        gauge.SetHeight(y1-y0)
        gauge.SetResolution(96)
        add("access",gauge,(x,(y0+y1)/2,z))
        a,b,u=meshes["access"]
        for part in fixed:
            c,d,v=meshes[part]
            l=np.maximum(a,c)
            h=np.minimum(b,d)
            if np.min(h-l)<=0:continue
            if np.any(u[tuple(map(slice,l-a,h-a))]&v[tuple(map(slice,l-c,h-c))]):
                hits.append(part)
    failures += len(hits)
    lines.append(f"Rear access gauges Ø4.2/2.0/1.6 mm at X{x}, Z{z}: {hits or 'no sampled overlap'}")
lines.append("Excludes fixtures, real screws, wires, driver handles, tolerances and torque.")
print("\n".join(lines))
(ROOT/"tests"/"MONTAJ_V04.txt").write_text("\n".join(lines)+"\n",encoding="utf-8")
if failures:raise SystemExit(1)

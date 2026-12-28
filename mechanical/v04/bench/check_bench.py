#!/usr/bin/env python3
"""Physical test fixture, neutral-pose CAD check (not load, dynamic or physical acceptance)."""
from pathlib import Path
from itertools import combinations
from collections import Counter
import struct
import numpy as np
import vtk
from vtk.util.numpy_support import vtk_to_numpy
D=Path(__file__).resolve().parent;R=D.parent
S=.2; meshes={}
def occupancy(name,source,at=(0,0,0),rot=(0,0,0),offset=0):
    if isinstance(source,Path):
        src=vtk.vtkSTLReader();src.SetFileName(str(source));src.Update()
    else:src=source;src.Update()
    t=vtk.vtkTransform();t.Translate(*at)
    for a,f in zip(rot,[t.RotateX,t.RotateY,t.RotateZ]):f(a)
    if offset:t.Translate(0,0,offset)
    tf=vtk.vtkTransformPolyDataFilter();tf.SetInputConnection(src.GetOutputPort());tf.SetTransform(t);tf.Update()
    low,high=np.array(tf.GetOutput().GetBounds()).reshape(3,2).T
    a,b=np.floor(low/S).astype(int),np.ceil(high/S).astype(int)
    p=vtk.vtkPolyDataToImageStencil();p.SetInputConnection(tf.GetOutputPort());p.SetOutputOrigin(*((a+.47)*S))
    p.SetOutputSpacing(S,S,S);p.SetOutputWholeExtent(0,int(b[0]-a[0]-1),0,int(b[1]-a[1]-1),0,int(b[2]-a[2]-1));p.Update()
    sc=vtk.vtkImageStencilToImage();sc.SetInputConnection(p.GetOutputPort());sc.SetInsideValue(1);sc.SetOutsideValue(0);sc.SetOutputScalarTypeToUnsignedChar();sc.Update()
    arr=vtk_to_numpy(sc.GetOutput().GetPointData().GetScalars()).reshape(tuple(b-a),order='F').copy()
    meshes[name]=(a,b,arr)
def overlap(p,q):
    a,b,u=meshes[p];c,d,v=meshes[q]
    l=np.maximum(a,c);h=np.minimum(b,d)
    if np.any(h<=l):return 0
    return int((u[tuple(map(slice,l-a,h-a))]&v[tuple(map(slice,l-c,h-c))]).sum())
def mesh_info(path):
    r=vtk.vtkSTLReader();r.SetFileName(str(path));r.Update()
    m=r.GetOutput();edge=vtk.vtkFeatureEdges();edge.SetInputData(m);edge.BoundaryEdgesOn();edge.NonManifoldEdgesOn();edge.FeatureEdgesOff();edge.ManifoldEdgesOff();edge.Update()
    mass=vtk.vtkMassProperties();mass.SetInputData(m);mass.Update()
    conn=vtk.vtkPolyDataConnectivityFilter();conn.SetInputData(m);conn.SetExtractionModeToAllRegions();conn.Update()
    bounds=np.array(m.GetBounds()).reshape(3,2)
    return edge.GetOutput().GetNumberOfCells(),mass.GetVolume(),conn.GetNumberOfExtractedRegions(),bounds[:,1]-bounds[:,0]
lines=["MINO v0.4.1 bench add-on / digital check only",f"Grid {S:.1f} mm, neutral only, no energized servo, head, real fastener, strength or wire strain model."]
errors=[]
assert {p.stem for p in (D/'STL').glob('*.stl')}=={'stand','rail','bridge_fixture','servo_gauge','cable_gauge','bearing_gauge'}
for p in sorted((D/'STL').glob('*.stl')):
    e,v,c,d=mesh_info(p);ok=(e==0 and v>0 and c==(2 if p.stem=="bridge_fixture" else 1))
    lines.append(f"{'PASS' if ok else 'FAIL'} mesh {p.name}: dimensions {[round(float(x),2) for x in d]} mm; {v:.1f} mm³; open/nonmanifold {e}; regions {c}")
    if not ok:errors.append(p.name)
occupancy('stand',D/'STL/stand.stl')
for s in [-1,1]:
    occupancy(f'rail{s}',D/'STL/rail.stl',(s*22.65,-18.25,41))
occupancy('bearing_bridge',D/'STL/bridge_fixture.stl',(0,0,53))
occupancy('carrier',R/'STL/carrier.stl',(0,0,53))
for s in [-1,1]:
    for n,at,rot in [('core',(0,0,53),(0,s*90,0)),('transfer',(s*25.5,0,53),(0,-s*90,0)),('vertical',(s*25.5,0,53),(180,0,11.25))]:
        occupancy(f'{n}{s}',R/'STL/gear_test.stl',at,rot,4.2)
occupancy('yaw',R/'STL/gear_test.stl',(0,0,53),(0,0,11.25),4.2)
for x in [-31.1,-14.2,-10.9,0,10.9,14.2,31.1]:
    cyl=vtk.vtkCylinderSource();cyl.SetRadius(3.5);cyl.SetHeight(3);cyl.SetResolution(96)
    occupancy(f'bearing_{x}',cyl,(x,0,53 if x else 64.3),(0,0,90) if x else (90,0,0))
names=list(meshes)
hits=[(a,b,overlap(a,b)) for a,b in combinations(names,2) if overlap(a,b)]
lines.append(f"Neutral mesh checks: {len(names)} solids, {len(names)*(len(names)-1)//2} pairs; sampled overlap count {len(hits)}")
for a,b,n in hits:lines.append(f"FAIL {a}/{b}: {n*S**3:.3f} mm³")
errors.extend(hits)
def gauge(name,x,y,z0,z1,d,parts):
    cyl=vtk.vtkCylinderSource();cyl.SetRadius(d/2);cyl.SetHeight(z1-z0);cyl.SetResolution(96)
    occupancy('gauge',cyl,(x,y,(z0+z1)/2),(90,0,0)) # see cylinder orientation fix below
    # VTK default cylinder axis Y; rotate about X: +Y -> +Z
    h=[p for p in parts if overlap('gauge',p)]
    lines.append(f"{'PASS' if not h else 'FAIL'} {name}: Ø{d:g} at X{x:g}, Y{y:g}; {'overlap '+str(h) if h else 'no sampled overlap'}")
    if h:errors.append(name)
    del meshes['gauge']
for s in [-1,1]:
    for u in [-6,6]:
        x=s*22.65+u
        gauge('stand pilot',x,-23,32.2,41,1.5,['stand'])
        gauge('rail clearance',x,-23,41,45,2.2,names)
        gauge('rail driver access',x,-23,45,69,4.2,names)
    for x in [s*14.2,s*31.1]:
        gauge('bridge bolt clearance',x,-15,41,48,2.2,names)
        gauge('bridge driver access',x,-15,48,69,4.2,names)
        gauge('bridge nut access',x,-15,38,41,4.5,names)
# Reproduce the issue on the original v0.4.1 production bridge. This is a diagnosis,
# not an accepted alternative; the original STL is unchanged.
occupancy('original_bridge',R/'STL/bearing_bridge.stl',(0,0,53))
oldhits=[]
for x in [-31.1,-14.2,14.2,31.1]:
    cyl=vtk.vtkCylinderSource();cyl.SetRadius(2.1);cyl.SetHeight(21);cyl.SetResolution(96)
    occupancy('orig_gauge',cyl,(x,-10.5,58.5),(90,0,0))
    h=[p for p in ['original_bridge','carrier'] if overlap('orig_gauge',p)]
    if h:oldhits.append((x,h))
    del meshes['orig_gauge']
lines.append(f"DIAGNOSIS original production bridge: {len(oldhits)} sampled Ø4.2 driver-access conflicts at Y=-10.5: {oldhits}.")
lines.append("Bench-only extension moves fasteners to Y=-15 and preserves original bearing axes. Original production STL unchanged.")
lines.append("Note: 0.2mm samples may miss narrow interference. Gear tooth contact, actual thread engagement, fixture strength, moving sweep and servo load are unresolved.")
(D/'DOGRULAMA.txt').write_text('\n'.join(lines)+'\n')
print('\n'.join(lines))
if errors:raise SystemExit(1)

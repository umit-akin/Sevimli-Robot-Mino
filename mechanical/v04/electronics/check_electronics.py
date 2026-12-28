#!/usr/bin/env python3
"""Electronics accessory, static voxel clearance. Requires numpy, vtk, scipy.
Loads existing v0.4.1 solids and nominal envelopes; no old report overwritten.
Not a motion, wire bending, electrical or load acceptance test.
"""
from pathlib import Path
import numpy as np
import vtk
from scipy.ndimage import distance_transform_edt
from itertools import combinations
D=Path(__file__).resolve().parent; ROOT=D.parent
# Existing model construction is the shared source of nominal coordinates.
src=ROOT/'tests/check_assembly.py'
ns={'__file__':str(src)}
exec(compile(src.read_text().split('lines=[')[0],str(src),'exec'),ns)
meshes=ns['meshes'];add=ns['add'];s=ns['s']
add('new_tray','electronics/STL/tray.stl',(0,0,11.5))
del meshes['tray']
errors=[]; lines=['MINO v0.4.1 electronics accessory: digital checks only','0.2 mm voxel grid, neutral pose, assumed module envelopes.']
for p in sorted((D/'STL').glob('*.stl')):
 r=vtk.vtkSTLReader();r.SetFileName(str(p));r.Update()
 e=vtk.vtkFeatureEdges();e.SetInputConnection(r.GetOutputPort());e.BoundaryEdgesOn();e.NonManifoldEdgesOn();e.FeatureEdgesOff();e.ManifoldEdgesOff();e.Update()
 c=vtk.vtkPolyDataConnectivityFilter();c.SetInputConnection(r.GetOutputPort());c.SetExtractionModeToAllRegions();c.Update()
 ok=e.GetOutput().GetNumberOfCells()==0 and c.GetNumberOfExtractedRegions()==1
 lines.append(f"{'PASS' if ok else 'FAIL'} {p.name}: closed edges={e.GetOutput().GetNumberOfCells()}, connected solids={c.GetNumberOfExtractedRegions()}")
 if not ok:errors.append(p.name)
def overlap(p,q):
 a,b,u=meshes[p];c,d,v=meshes[q];l=np.maximum(a,c);h=np.minimum(b,d)
 if np.any(h<=l):return 0
 return int((u[tuple(map(slice,l-a,h-a))]&v[tuple(map(slice,l-c,h-c))]).sum())
hits=[(n,overlap('new_tray',n)) for n in meshes if n!='new_tray' and overlap('new_tray',n)]
lines.append(f"Replacement tray: {len(meshes)-1} comparisons, sampled overlaps: {hits or 'none'}")
errors.extend(hits)
# Verify that four M2 axes remain open and blind mount pilot doesn't enter battery side.
for x in [-25.5,25.5]:
 for y in [-15.5,15.5]:
  g=vtk.vtkCylinderSource();g.SetRadius(1);g.SetHeight(1.8);g.SetResolution(64)
  add('gauge',g,(x,y,12.4),angle=(90,0,0))
  h=overlap('new_tray','gauge');lines.append(f"{'FAIL' if h else 'PASS'} M2 clearance at X{x}, Y{y}")
  if h:errors.append('M2')
  del meshes['gauge']
for x in [-15.5,15.5]:
 for y in [-22,-6,12]:
  g=vtk.vtkCylinderSource();g.SetRadius(.75);g.SetHeight(2.8);g.SetResolution(64)
  add('gauge',g,(x,y,15.2),angle=(90,0,0))
  h=overlap('new_tray','gauge')
  lines.append(f"{'FAIL' if h else 'PASS'} pilot at X{x}, Y{y}, blind bore check")
  if h:errors.append('pilot')
  del meshes['gauge']
# Wire path begins above MAX and finishes just inside the head. Split branches afterwards.
# Center points are not a cut length and do not show the necessary moving service loop.
pts=np.array([[0,13,24],[0,13,32],[0,11.5,40],[0,11.5,48],[0,12.5,55],
 [0,11,63],[0,9,70],[0,8.7,77]])
branch=np.array([[0,8.7,77],[0,13,80],[0,15,85]])
l=(np.array([-20,-5,20])/s).astype(int);h=(np.array([20,28,90])/s).astype(int)
def obstacle(exclude):
 occ=np.zeros(tuple(h-l),bool)
 for k,(a,b,u) in meshes.items():
  if k in exclude:continue
  i=np.maximum(l,a);j=np.minimum(h,b)
  if np.any(j<=i):continue
  occ[tuple(map(slice,i-l,j-l))]|=u[tuple(map(slice,i-a,j-a))].astype(bool)
 return distance_transform_edt(~occ,sampling=s)
def route_min(d,points):
 v=np.concatenate([np.linspace(a,b,max(2,1+int(np.linalg.norm(b-a)/.08))) for a,b in zip(points,points[1:])])
 i=(v/s-l-.461).round().astype(int)
 dd=d[tuple(i.T)];j=dd.argmin()
 return float(dd[j]),v[j]
excluded={'charger','boost','MOSFET','capacitor','coin'}
dist=obstacle(excluded)
r,p=route_min(dist,pts);margin=r-s*np.sqrt(3)-1.4
lines.append(f"Neutral trunk, compact bench configuration: nearest occupied voxel center {r:.2f} mm at {p.round(2).tolist()}; Ø2.8 probe estimated grid-adjusted radial reserve {margin:.2f} mm.")
lines.append("Ø2.8 is a geometric probe, NOT a claim that ten real wires fit. Calibrate actual bundle OD with cable gauge.")
if margin<.6:errors.append('trunk reserve')
r,p=route_min(dist,branch)
lines.append(f"Head branch candidate: min voxel center distance {r:.2f} mm, split individual leads; no bundled harness approved beyond Z77.")
del dist
r,p=route_min(obstacle(set()),pts)
lines.append(f"All original power envelopes installed: min center distance {r:.2f} mm at {p.round(2).tolist()}. {'BLOCKED' if r<1.4 else 'not resolved'}; do NOT fit the original stacked power cards with this cable route.")
if r>=1.4:errors.append('expected stack interference not reproduced')
# Revised full-stack reservation: boost rearward 8 mm; charger +0.9 mm Z for
# a 1.4 mm shelf; coin flat in battery-side void. Two measured rack rail prototypes.
for n in ('boost','charger','coin'):del meshes[n]
add('boost',(18,35,9),(0,-8,37))
add('charger',(18,30,7),(0,0,26.9))
add('coin',(12,12,4),(27.5,0,6.5))
for x,k in [(-15.5,'L'),(15.5,'R')]:
 add('riser_'+k,'electronics/STL/riser_'+k+'.stl',(x,0,16.8))
changed={'boost','charger','coin','riser_L','riser_R'}
pairs=[(a,b) for a,b in combinations(meshes,2) if a in changed or b in changed]
hits=[(a,b,overlap(a,b)) for a,b in pairs if overlap(a,b)]
lines.append(f"Revised reserved power rack: {len(pairs)} comparisons, sampled overlaps {hits or 'none'}")
errors.extend(hits)
for x,k in [(-15.5,'L'),(15.5,'R')]:
 for rad,z0,z1 in [(1,16.8,18.8),(2.0,18.8,40.5)]:
  g=vtk.vtkCylinderSource();g.SetRadius(rad);g.SetHeight(z1-z0);g.SetResolution(64)
  add('gauge',g,(x,-6,(z0+z1)/2),angle=(90,0,0))
  hits=[n for n in meshes if n!='gauge' and overlap(n,'gauge')]
  lines.append(f"{'FAIL' if hits else 'PASS'} rack {k} Ø{2*rad:g} access Z{z0}..{z1}: {hits or 'clear'}")
  errors.extend(hits);del meshes['gauge']
for shell,step in [('body_front',1),('body_rear',-1)]:
 a,b,u=meshes[shell];swept=np.maximum.accumulate(u[:,::step,:],axis=1)[:,::step,:]
 hits=[]
 for n in changed|{'new_tray'}:
  c,d,v=meshes[n];l0=np.maximum(a,c);h0=np.minimum(b,d)
  if np.any(h0<=l0):continue
  if np.any(swept[tuple(map(slice,l0-a,h0-a))]&v[tuple(map(slice,l0-c,h0-c))]):hits.append(n)
 lines.append(f"{'FAIL' if hits else 'PASS'} {shell} straight Y insertion, revised six parts: {hits or 'clear'}")
 errors.extend(hits)
full_pts=np.array([[13.5,15,24],[13.5,16,31],[9,14,35],[0,13,39],[0,12.8,44],[0,12.5,55],[0,11,63],[0,9,70],[0,8.7,77]])
r,p=route_min(obstacle(set()),full_pts);margin=r-s*np.sqrt(3)-1.4
lines.append(f"Revised neutral trunk: min center distance {r:.2f} mm at {p.round(2).tolist()}; Ø2.8 grid-adjusted radial reserve {margin:.2f} mm.")
if margin<.6:errors.append('revised trunk')
lines.append('No dynamic cable loop, actual PCB, screws, clips, connectors, antenna, acoustic, power or thermal validation. Keep servo disarmed. Printed clip and power coupon only measure-to-fit.')
(D/'DOGRULAMA.txt').write_text('\n'.join(lines)+'\n')
print('\n'.join(lines))
if errors:raise SystemExit(1)

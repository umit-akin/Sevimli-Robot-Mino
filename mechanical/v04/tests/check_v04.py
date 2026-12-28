#!/usr/bin/env python3
"""Digital-only geometry checks for the experimental MINO v0.4, not a hardware acceptance test."""
from pathlib import Path
from itertools import product,combinations
from collections import Counter
import math,re,struct
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
def stl(path):
 raw=path.read_bytes()
 if len(raw)>=84 and 84+50*struct.unpack_from('<I',raw,80)[0]==len(raw):
  n=struct.unpack_from('<I',raw,80)[0]
  dt=np.dtype([('n','<f4',(3,)),('v','<f4',(3,3)),('a','<u2')])
  return np.frombuffer(raw,dt,count=n,offset=84)['v'].astype(float)
 return np.array([[float(x) for x in r] for r in re.findall(rb'vertex\s+([\-\d.eE+]+)\s+([\-\d.eE+]+)\s+([\-\d.eE+]+)',raw)]).reshape(-1,3,3)
def meshcheck(path):
 v=stl(path); e=Counter()
 for tri in v:
  pts=[tuple(np.round(p,5)) for p in tri]
  for i in range(3):e[tuple(sorted((pts[i],pts[(i+1)%3])))]+=1
 bad=sum(n!=2 for n in e.values())
 vol=np.sum(np.einsum('ij,ij->i',v[:,0],np.cross(v[:,1],v[:,2])))/6
 assert len(v) and bad==0 and vol>0,(path.name,bad,vol)
 return v,v.max(axis=(0,1))-v.min(axis=(0,1)),vol
def cat(a,b,c,d,t):return .5*((2*b)+(-a+c)*t+(2*a-5*b+4*c-d)*t*t+(-a+3*b-3*c+d)*t**3)
sections=[[0,64,54],[2,70,59],[7,75,64],[17,76,66],[29,75,65],[40,73.5,62],[49,72,60],[55,72,56],[59,69,51],[63,52,43],[66,39,38]]
def profile(z):
 for i in range(len(sections)-1):
  a,b=sections[i],sections[i+1]
  if a[0]<=z<=b[0]:
   t=(z-a[0])/(b[0]-a[0])
   return [cat(sections[max(0,i-1)][k],a[k],b[k],sections[min(len(sections)-1,i+2)][k],t) for k in (1,2)]
 raise ValueError(z)
def load(c,d):
 return [tuple(c[i]+s[i]*d[i]/2 for i in range(3)) for s in product((-1,1),repeat=3)]
def position_index(x,y,z):
 w,d=profile(z)
 return (abs(x)/(w/2-1.8))**2.65+(abs(y)/(d/2-1.8))**2.65
def signed_overlap(a,b):
 c,d=a;g,h=b
 return [min(c[i]+d[i]/2,g[i]+h[i]/2)-max(c[i]-d[i]/2,g[i]-h[i]/2) for i in range(3)]
env={
 'LiPo':((0,0,6.85),(42,37,8)),
 'C3':((0,-19,17.5),(25,21,7)),
 'MAX98357A':((0,9,17.5),(20,19,7)),
 'charger':((0,0,26),(18,30,7)),
 'boost':((0,0,37),(18,35,9)),
 'MOSFET':((0,23,25.5),(15,10,7)),
 'capacitor':((0,-23,26),(18,10,9)),
 'SG90 L':((-25.5,0,28),(14,26,29)),
 'SG90 R':((25.5,0,28),(14,26,29)),
 'coin':((0,-23,42),(12,6,12)),
}
lines=['# MINO v0.4 digital validation (not physical)']
failed=[]
for p in sorted([*ROOT.glob('STL/*.stl'),*ROOT.glob('head/STL/*.stl')]):
 if '.new.' in p.name or '.fix.' in p.name or '.final.' in p.name:continue
 try:
  _,d,v=meshcheck(p);lines.append(f'PASS mesh {p.name}: {d.round(2)} mm, {v:.0f} mm³; closed edges')
 except AssertionError as e:failed.append(str(e));lines.append(f'FAIL mesh {e}')
for name,(c,d) in env.items():
 # Include many intermediate z values, conservative bounding box, not wiring/fasteners.
 idx=max(position_index(c[0]+sx*d[0]/2,c[1]+sy*d[1]/2,z) for sx,sy in product((-1,1),repeat=2) for z in np.linspace(c[2]-d[2]/2,c[2]+d[2]/2,21))
 lines.append(f'{"PASS" if idx<=1 else "FAIL"} body envelope {name}: max normalized profile {idx:.3f}')
 if idx>1:failed.append(name+' intersects shell')
for (a,va),(b,vb) in combinations(env.items(),2):
 overlap=signed_overlap(va,vb)
 if min(overlap)>0.0001:failed.append(a+' vs '+b);lines.append(f'FAIL envelope collision {a}/{b}: {overlap}')
lines.append(f'Checked {len(env)*(len(env)-1)//2} AABB pairs; estimated module envelopes only.')
# Kinematics: rotate sampled actual head mesh about the horizontal carrier pitch axis,
# with yaw about head's local Z. Require no head point below the top of body.
pts=np.concatenate([stl(p).reshape(-1,3) for p in (ROOT/'head/STL/Bas_on_prototip_MIKROFON.stl',ROOT/'head/STL/Bas_arka_YAN_IZGARA_PROTOTIP.stl',ROOT/'head/STL/Pleksi_3mm_Formlu_REFERANS.stl')])
xyz=pts[:,[0,2,1]].copy();xyz[:,1]*=-1;xyz[:,2]+=98-53
minimum=1e9
for p in range(-8,9):
 for y in range(-15,16):
  pp,yy=map(math.radians,(p,y))
  # yaw around local output axis, then pitch carrier about X
  ry=xyz[:,0]*math.sin(yy)+xyz[:,1]*math.cos(yy)
  z=53+ry*math.sin(pp)+xyz[:,2]*math.cos(pp)
  minimum=min(minimum,float(z.min()))
clear=minimum-66
lines.append(f'{"PASS" if clear>0 else "FAIL"} digital head/body height clearance: {clear:.2f} mm across 527 poses (head shell only, not collar/servos/wires).')
if clear<=0:failed.append('head/body pose collision')
# Axial spaces (nominal).
a=14.2-1.5-(10.9+1.4);b=(25.5-(6.4+2.95))-(14.2+1.5)
lines.append(f'{"PASS" if min(a,b)>0 else "FAIL"} input bearing nominal axial gaps: {a:.2f}, {b:.2f} mm.')
if min(a,b)<=0:failed.append('bearing gaps')
# Approximate tooth interference screening (analytical profile/pitch cone only).
# It is NOT exact bevel contact simulation or load validation.
r=6.4;base=r*math.cos(math.radians(20));tip=r+.8;rt=r-1.;small=r-2.2
def inv(rad):
 t=np.sqrt(np.maximum(0,(rad/base)**2-1));return np.degrees(t-np.arctan(t))
def gear(ax,ay,az,phase):
 norm=np.maximum(az/r,.01)
 rad=np.sqrt(ax*ax+ay*ay)/norm
 ang=(np.degrees(np.arctan2(ay,ax))-phase+11.25)%22.5-11.25
 half=90/16-.20/(2*r)*180/math.pi+inv(np.array(r))-inv(np.maximum(rad,base))
 teeth=(az>=small)&(az<=r)&((rad<=rt)|((rad<=tip)&(np.abs(ang)<=half)))
 hub=(az>=r-.15)&(az<=r+2.95)&(np.sqrt(ax*ax+ay*ay)<=3.45)
 return (teeth|hub)&(np.sqrt(ax*ax+ay*ay)>=1.575)
q=np.arange(3.8,7.8,.20);v=np.arange(-2,2.01,.20)
X,Y,Z=np.meshgrid(q,v,q,indexing='ij')
results=[]
for ph in np.arange(0,22.5,1.125):
 vals=[]
 for rot in np.arange(0,22.5,2.25):
  vals.append(float(np.count_nonzero(gear(X,Y,Z,rot)&gear(-Z,Y,X,ph-rot)))*.2**3)
 results.append((max(vals),float(ph)))
ov,phase=min(results)
lines.append(f'{"WARN" if ov>0 else "PASS_SCREEN_ONLY"} approximate bevel pair voxel overlap max {ov:.3f} mm³ (best phase sampled {phase:.3f} degrees). Mesh/contact is unqualified even if zero; print bench fixture or source measured matched gears; NEVER arm from this alone.')
if failed:lines.append('REQUIRES CORRECTION: '+', '.join(failed))
else:lines.append('Digital mesh, component envelopes, shell pose and axial checks passed; no physical/electrical certification.')
(ROOT/'tests'/'DOGRULAMA_V04.txt').write_text('\n'.join(lines)+'\n')
print('\n'.join(lines))
if failed:raise SystemExit(1)

#!/usr/bin/env python3
"""Checks estimated AABB envelopes and sampled tilt sweep. Not physical fit/FEM/electrical verification."""
import csv, itertools, math, pathlib, re, struct
from collections import Counter
ROOT=pathlib.Path(__file__).resolve().parent
src=(ROOT/'MINO_C3.scad').read_text()
head_z=78.
rows={}
for group in ('base_E','head_E'):
    chunk=src.split(group+'=[',1)[1].split('];',1)[0]
    data=[]
    for name,center,size,col in re.findall(r'\["([^"]+)",\s*\[([^\]]+)\],\s*\[([^\]]+)\],"([^"]+)"\]',chunk):
        def num(t):
            t=t.strip()
            if t.startswith('head_z'):return head_z+float(t[len('head_z'):] or '0')
            return float(t)
        data.append((name,[num(t) for t in center.split(',')],[num(t) for t in size.split(',')]))
    rows[group]=data
assert len(rows['base_E'])==10 and len(rows['head_E'])==4
def corners(c,s):
    return itertools.product(*[(x-v/2,x+v/2) for x,v in zip(c,s)])
def inside_round(x,y,w,d,r):
    ax,ay=abs(x),abs(y)
    if ax>w/2+1e-6 or ay>d/2+1e-6:return False
    return (max(0,ax-(w/2-r))**2+max(0,ay-(d/2-r))**2)<=r*r+1e-6
checks=[]
for group,data in rows.items():
    for name,c,s in data:
        allowed=all(inside_round(x,y,56.4,52.4,6.2) and 2<=z<=47 for x,y,z in corners(c,s)) if group=='base_E' else all(inside_round(x,y,44.4,36.4,5.2) and 62.8<=z<=93.2 for x,y,z in corners(c,s))
        checks.append((f'{name}: cavity',allowed))
    for a,b in itertools.combinations(data,2):
        gap=[abs(x-y)-(u+v)/2 for x,y,u,v in zip(a[1],b[1],a[2],b[2])]
        checks.append((f'{a[0]} / {b[0]}: box clearance',max(gap)>=-1e-6))
# Verify post clearance for envelopes (corner post cylindrical, estimated)
for name,c,s in rows['base_E']:
    for x,y in [(25,22.5),(-25,22.5),(25,-22.5),(-25,-22.5)]:
        d=math.hypot(max(0,abs(x-c[0])-s[0]/2),max(0,abs(y-c[1])-s[1]/2))
        checks.append((f'{name}: post {x},{y}',d>=2.9-1e-6))
# Tilt axis y=2,z=78; evaluate the complete head bounding box + front bezel.
clear=100.
for i in range(-130,131):
    a=math.radians(i/10)
    for y,z in itertools.product([-21.8,20],[-17,17]):
        zz=78+(y-2)*math.sin(a)+z*math.cos(a)
        clear=min(clear,zz-54.8) # yoke bridge upper plane
checks.append(('Head sweep ±13° over yoke bridge (conservative bezel bounding box)',clear>=1))
# Binary or ASCII STL, manifold paired edges and positive oriented total volume.
expected={'body','lid','tray1','tray2','head_front','head_back','visor_bezel','yoke','horn_disc','tilt_saddle','head_joiner','tolerance_coupon'}
files=sorted((ROOT/'STL').glob('*.stl'))
checks.append(('STL inventory', {p.stem for p in files}==expected))
for p in files:
    data=p.read_bytes(); edges=Counter(); triangles=[]
    if len(data)>=84 and len(data)==84+50*struct.unpack_from('<I',data,80)[0]:
        for off in range(84,len(data),50):
            v=struct.unpack_from('<12fH',data,off)[3:12]
            triangles.append(tuple(tuple(round(x,5) for x in v[i:i+3]) for i in (0,3,6)))
    else:
        verts=[]
        for line in data.decode().splitlines():
            s=line.split()
            if len(s)==4 and s[0]=='vertex':
                verts.append(tuple(round(float(v),5) for v in s[1:]))
                if len(verts)%3==0:triangles.append(tuple(verts[-3:]))
    volume=0; nondegenerate=True
    for a,b,c in triangles:
        edges.update(tuple(sorted((u,v))) for u,v in ((a,b),(b,c),(c,a)))
        nondegenerate &= len({a,b,c})==3
        volume += (a[0]*(b[1]*c[2]-b[2]*c[1])+a[1]*(b[2]*c[0]-b[0]*c[2])+a[2]*(b[0]*c[1]-b[1]*c[0]))/6
    checks.append((p.name+': non-empty, paired edges',bool(triangles) and all(n==2 for n in edges.values())))
    checks.append((p.name+': nondegenerate vertices, positive signed volume',nondegenerate and volume>0))
with (ROOT/'yerlesim_zarflari.csv').open('w',newline='',encoding='utf-8') as f:
    w=csv.writer(f);w.writerow(['section','part','center_x_mm','center_y_mm','center_z_mm','width_x_mm','depth_y_mm','height_z_mm'])
    for group,data in rows.items():
        for name,c,s in data:w.writerow([group,name,*c,*s])
fails=[name for name,ok in checks if not ok]
out=[f'Checks: {len(checks)}, passed {len(checks)-len(fails)}, failed {len(fails)}',f'Conservative sampled tilt clearance: {clear:.2f} mm',
'Nominal 60 x 56 x 95 mm; all component sizes estimated, collision testing excludes actual horn/cable/connector protrusions and detailed mounting.',
'This is geometric verification of the model only, not a physical/electrical qualification.']
out.extend('FAIL '+name for name in fails)
(ROOT/'YERLESIM_TEST.txt').write_text('\n'.join(out)+'\n',encoding='utf-8')
print('\n'.join(out))
if fails:raise SystemExit(1)

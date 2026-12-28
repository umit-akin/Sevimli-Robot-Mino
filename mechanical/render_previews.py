#!/usr/bin/env python3
"""Generate original technical CAD visualizations from included binary STL meshes.
Requires numpy/Pillow; these are CAD illustrations, never prototype photographs."""
import math,struct,pathlib
import numpy as np
from PIL import Image,ImageDraw,ImageFont
ROOT=pathlib.Path(__file__).resolve().parent
OUT=ROOT.parent/'docs/images';OUT.mkdir(exist_ok=True,parents=True)
FONT='/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
BOLD='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
def font(n,b=False):return ImageFont.truetype(BOLD if b else FONT,n)
def mesh(name):
 b=(ROOT/'STL'/f'{name}.stl').read_bytes()
 return np.array([struct.unpack_from('<12fH',b,i)[3:12] for i in range(84,len(b),50)],dtype=float).reshape(-1,3,3)
def part(n,z=0,xyz=None,col=(221,231,230),rot=False):
 t=mesh(n)
 if rot:t=t@np.array([[1,0,0],[0,0,1],[0,-1,0]],dtype=float)
 return t+np.array(xyz if xyz is not None else [0,0,z]),col
def box(center,size,color):
 v=np.array([[x,y,z] for x in (-.5,.5) for y in (-.5,.5) for z in (-.5,.5)])*size+center
 faces=[(0,2,3,1),(4,5,7,6),(0,1,5,4),(2,6,7,3),(0,4,6,2),(1,3,7,5)]
 return np.array([[v[a],v[b],v[c]] for a,b,c,d in faces]+[[v[a],v[c],v[d]] for a,b,c,d in faces]),color
def screen(z):
 return [box([0,-20.1,z],[24,.7,13],(20,35,42)),box([-5.5,-20.6,z],[5.5,.6,8],(88,222,211)),box([5.5,-20.6,z],[5.5,.6,8],(88,222,211))]
def scene(explode=False):
 if not explode:
  return [part('body'),part('lid',47,col=(45,156,157)),part('horn_disc',49.5,col=(47,64,75)),part('yoke',52,col=(191,208,208)),part('head_front',78),part('head_back',78),part('visor_bezel',xyz=[0,-20.9,78],col=(25,37,46),rot=True)]+screen(78)
 return [
  part('body'),box([0,-1,7],[42,37,8],(210,172,79)),
  part('tray1',59,col=(160,187,188)),box([-12.5,4,64],[25,21,7],(44,113,85)),box([12.5,4,64],[20,19,7],(54,130,177)),box([-12.5,-14,65],[20,11,9],(65,82,94)),box([13,-15,64],[19,12,7],(85,106,114)),
  part('tray2',92,col=(160,187,188)),box([0,6.5,107],[13,24,23],(52,120,180)),box([-18,3,98],[18,30,7],(79,143,165)),box([18,1.8,99],[18,35,9],(55,123,139)),
  part('lid',131,col=(45,156,157)),part('horn_disc',139,col=(47,64,75)),part('yoke',149,col=(191,208,208)),
  part('head_front',198),part('head_back',198),part('visor_bezel',xyz=[0,-20.9,198],col=(25,37,46),rot=True)]+screen(198)
def render(explode=False):
 W,H=(1100,1350) if explode else (1200,1000)
 im=Image.new('RGB',(W,H),'#eef3f2'); dr=ImageDraw.Draw(im)
 dr.text((50,40),'SEVİMLİ ROBOT MINO',font=font(30,True),fill='#17363d')
 dr.text((50,83),'Katmanlı montaj • CAD patlatılmış görünüm' if explode else 'ESP32-C3 • V0.3 • Özgün CAD ön izleme',font=font(20),fill='#4c7377')
 eye=np.array([.54,-.9,.43]);eye/=np.linalg.norm(eye); right=np.cross([0,0,1],eye);right/=np.linalg.norm(right);up=np.cross(eye,right)
 # horizontal orientation: front with visible side.
 alltri=[];colors=[]
 for triangles,color in scene(explode):alltri.append(triangles);colors.extend([color]*len(triangles))
 T=np.concatenate(alltri);C=np.array(colors,dtype=float)
 norm=np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0]);norm/=np.maximum(np.linalg.norm(norm,axis=1,keepdims=True),1e-8)
 light=np.array([-.2,-.7,1]);light/=np.linalg.norm(light)
 shade=.66+.34*np.clip(norm@light,-.55,1)
 C=np.clip(C*shade[:,None]+12,0,255).astype(int)
 x=T@right;y=T@up;z=T@eye
 lo=np.array([x.min(),y.min()]);hi=np.array([x.max(),y.max()])
 width=690 if explode else 970; height=1040 if explode else 730
 scale=min(width/(hi[0]-lo[0]),height/(hi[1]-lo[1]))
 cx=390 if explode else W/2;cy=690 if explode else 520
 xy=np.stack([cx+(x-(lo[0]+hi[0])/2)*scale,cy-(y-(lo[1]+hi[1])/2)*scale],axis=-1)
 # Per-pixel z-buffer; no painter-order artifacts across large triangles.
 pixels=np.array(im);depth=np.full((H,W),-np.inf,dtype=np.float32)
 for i,tr in enumerate(xy):
  mn=np.maximum(np.floor(tr.min(axis=0)).astype(int),0);mx=np.minimum(np.ceil(tr.max(axis=0)).astype(int),[W-1,H-1])
  if np.any(mx<mn):continue
  a,b,c=tr;den=(b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1])
  if abs(den)<1e-10:continue
  Y,X=np.ogrid[mn[1]:mx[1]+1,mn[0]:mx[0]+1]
  u=((b[1]-c[1])*(X+.5-c[0])+(c[0]-b[0])*(Y+.5-c[1]))/den
  v=((c[1]-a[1])*(X+.5-c[0])+(a[0]-c[0])*(Y+.5-c[1]))/den
  w=1-u-v
  Z=u*z[i,0]+v*z[i,1]+w*z[i,2]
  d=depth[mn[1]:mx[1]+1,mn[0]:mx[0]+1];mask=(u>=-1e-7)&(v>=-1e-7)&(w>=-1e-7)&(Z>d)
  d[mask]=Z[mask]
  pixels[mn[1]:mx[1]+1,mn[0]:mx[0]+1][mask]=C[i]
 im=Image.fromarray(pixels);dr=ImageDraw.Draw(im)
 dr.rounded_rectangle((45,H-75,W-45,H-28),radius=14,fill='#dde9e7')
 dr.text((62,H-65),'Nominal 60 × 56 × 95 mm  |  1 mm serbest geçme  |  M2',font=font(19,True),fill='#24494e')
 if explode:
  for label,zz in [('6  OLED baş modülü',198),('5  Pan/tilt taşıyıcı',160),('4  Kapak ve horn',131),('3  Servo + güç rafı',101),('2  C3 + ses rafı',65),('1  Alt gövde / pil rezervi',17)]:
   px=np.dot([0,0,zz],right);py=np.dot([0,0,zz],up)
   Y=int(cy-(py-(lo[1]+hi[1])/2)*scale)
   dr.line((640,Y,685,Y),fill='#659b9b',width=2);dr.ellipse((636,Y-3,642,Y+3),fill='#659b9b')
   dr.rounded_rectangle((685,Y-19,1080,Y+19),radius=8,fill='#edf5f3')
   dr.text((700,Y-12),label,font=font(18,True),fill='#24494e')
 im.save(OUT/('montaj-katmanlari.png' if explode else 'mino-cad.png'),optimize=True)
render(False);render(True)

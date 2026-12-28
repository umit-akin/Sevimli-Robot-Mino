from pathlib import Path
import re
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.colors import to_rgb
from mpl_toolkits.mplot3d.art3d import Poly3DCollection
root=Path(__file__).resolve().parents[1]
def triangles(p):
 import struct
 raw=p.read_bytes()
 if len(raw)>=84 and 84+50*struct.unpack_from('<I',raw,80)[0]==len(raw):
  dt=np.dtype([('n','<f4',(3,)),('v','<f4',(3,3)),('a','<u2')])
  return np.frombuffer(raw,dt,offset=84)['v'].astype(float)
 return np.array([[float(x) for x in t] for t in re.findall(rb'vertex\s+([\-\d.eE+]+)\s+([\-\d.eE+]+)\s+([\-\d.eE+]+)',raw)]).reshape(-1,3,3)

def show(ax,parts,swap,lim,ang):
 ts=[];colors=[]
 light=np.array([-.25,-.6,.8]);light=light/np.linalg.norm(light)
 for name,base in parts:
  tr=triangles(root/'STL'/name)
  if swap:tr=tr[:,:,[0,2,1]][:,::-1,:]
  normals=np.cross(tr[:,1]-tr[:,0],tr[:,2]-tr[:,0])
  normals=normals/np.maximum(1e-12,np.linalg.norm(normals,axis=1,keepdims=True))
  s=.58+.42*np.clip(normals@light,0,1)
  colors.extend(np.clip(np.array(to_rgb(base))[None,:]*s[:,None],0,1))
  ts.extend(tr)
 ax.add_collection3d(Poly3DCollection(ts,facecolors=colors,edgecolor='none',linewidth=0))
 ax.set_xlim(lim[0]);ax.set_ylim(lim[1]);ax.set_zlim(lim[2]);ax.set_box_aspect([b-a for a,b in lim]);ax.view_init(*ang);ax.set_axis_off();ax.set_proj_type('ortho')
fig=plt.figure(figsize=(12,5.5),facecolor='#edf1f3')
a=fig.add_subplot(121,projection='3d',facecolor='#edf1f3')
show(a,[('Bas_on_prototip_MIKROFON.stl','#ffffff'),('Bas_arka_YAN_IZGARA_PROTOTIP.stl','#f6f5ee'),('Pleksi_3mm_Formlu_REFERANS.stl','#1e2935')],True,[(-40,40),(-30,30),(-34,34)],(15,-70))
a.set_title('MINO v0.4 – baş prototipi\n68 × 52 × 48 mm',fontsize=13,pad=0)
b=fig.add_subplot(122,projection='3d',facecolor='#edf1f3')
show(b,[('Kalip_erkek_R48_5_ANA_MODEL.stl','#64b1a5')],False,[(-34,34),(-26,26),(-5,28)],(25,-62))
b.set_title('Erkek ana kalıp – R48,5 mm\n68 × 48 × 20 mm',fontsize=13,pad=0)
fig.text(.5,.035,'CAD geometrisi • üretim veya termal doğrulama değildir',ha='center',color='#52616c',fontsize=11)
fig.subplots_adjust(left=.025,right=.975,top=.93,bottom=.08,wspace=.04)
fig.savefig(root/'CAD_Onizleme.png',dpi=150)

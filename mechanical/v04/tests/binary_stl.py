from pathlib import Path
import re,struct,numpy as np
ROOT=Path(__file__).resolve().parents[1]
for p in [*ROOT.glob('STL/*.stl'),*ROOT.glob('head/STL/*.stl')]:
 b=p.read_bytes()
 if len(b)>=84 and len(b)==84+50*struct.unpack_from('<I',b,80)[0]:continue
 v=np.array([[float(x) for x in r] for r in re.findall(rb'vertex\s+([\-\d.eE+]+)\s+([\-\d.eE+]+)\s+([\-\d.eE+]+)',b)],dtype=np.float32).reshape(-1,3,3)
 assert len(v)
 n=np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]);n=n/np.maximum(np.linalg.norm(n,axis=1)[:,None],1e-15)
 dt=np.dtype([('n','<f4',(3,)),('v','<f4',(3,3)),('a','<u2')]);r=np.zeros(len(v),dt);r['n']=n;r['v']=v
 p.write_bytes(b'MINO organic prototype STL'.ljust(80,b' ')+struct.pack('<I',len(r))+r.tobytes())

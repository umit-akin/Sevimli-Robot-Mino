from pathlib import Path
import math,re,collections,sys
import numpy as np
import ezdxf
from ezdxf import bbox
from svgpathtools import svg2paths2
root=Path(__file__).resolve().parents[1]
laser=root/'Lazer'; laser.mkdir(exist_ok=True)
def contour(name,w,h,r):
    f=laser/name
    if h==2*r:
        d=f'M {r},0 H {w-r} A {r},{r} 0 0 1 {w-r},{h} H {r} A {r},{r} 0 0 1 {r},0 Z'
        p=[(r,0,0),(w-r,0,1),(w-r,h,0),(r,h,1)]
    else:
        d=f'M {r},0 H {w-r} A {r},{r} 0 0 1 {w},{r} V {h-r} A {r},{r} 0 0 1 {w-r},{h} H {r} A {r},{r} 0 0 1 0,{h-r} V {r} A {r},{r} 0 0 1 {r},0 Z'
        b=math.tan(math.pi/8)
        p=[(r,0,0),(w-r,0,b),(w,r,0),(w,h-r,b),(w-r,h,0),(r,h,b),(0,h-r,0),(0,r,b)]
    if '--check-only' not in sys.argv:
        (f.with_suffix('.svg')).write_text(f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}mm" height="{h}mm" viewBox="0 0 {w} {h}"><path d="{d}" stroke="#ff0000" stroke-width="0.01" fill="none"/></svg>\n')
        doc=ezdxf.new('R2000');doc.units=ezdxf.units.MM;doc.layers.new('CUT',dxfattribs={'color':1})
        doc.modelspace().add_lwpolyline(p,format='xyb',close=True,dxfattribs={'layer':'CUT'})
        doc.saveas(f.with_suffix('.dxf'))
    dx=ezdxf.readfile(f.with_suffix('.dxf'));e=list(dx.modelspace())
    assert len(e)==1 and e[0].closed and dx.units==4 and not dx.audit().errors
    assert np.allclose(e[0].get_points("xyb"),p,atol=1e-6)
    bb=bbox.extents(e)
    assert abs(bb.size.x-w)<1e-6 and abs(bb.size.y-h)<1e-6
    p,_,root_svg=svg2paths2(str(f.with_suffix('.svg')))
    assert len(p)==1 and p[0].isclosed()
    assert root_svg['width']==f'{w}mm' and root_svg['height']==f'{h}mm'
    assert root_svg['viewBox']==f'0 0 {w} {h}'
    arcs=[seg for seg in p[0] if hasattr(seg,'radius')]
    assert len(arcs)==(2 if h==2*r else 4)
    assert all(abs(a.radius-complex(r,r))<1e-6 for a in arcs)
    assert abs(abs(p[0].area(chord_length=.1))-(w*h-(4-math.pi)*r*r))<.01
    assert all(abs(a-b)<1e-6 for a,b in zip(p[0].bbox(),(0,w,0,h)))
    return f'{name}: SVG+DXF, {w} x {h} mm, tek kapali kontur, OK'
out=[contour('Yuz_OVAL_58x38_R14_TASLAK',58,38,14),contour('Alt_LED_24x4_R2_TASLAK',24,4,2)]
def mesh(p):
    import struct
    raw=p.read_bytes()
    if len(raw)>=84 and 84+50*struct.unpack_from('<I',raw,80)[0]==len(raw):
        dt=np.dtype([('n','<f4',(3,)),('v','<f4',(3,3)),('a','<u2')])
        v=np.frombuffer(raw,dt,offset=84)['v'].astype(float)
    else:
        v=np.array([[float(x) for x in t] for t in re.findall(rb'vertex\s+([\-\d.eE+]+)\s+([\-\d.eE+]+)\s+([\-\d.eE+]+)',raw)]).reshape(-1,3,3)
    edges=collections.Counter()
    for tr in v:
        pts=[tuple(np.round(q,5)) for q in tr]
        for i in range(3):edges[tuple(sorted((pts[i],pts[(i+1)%3])))]+=1
    nonman=sum(x!=2 for x in edges.values())
    vol=np.sum(np.einsum('ij,ij->i',v[:,0,:],np.cross(v[:,1,:],v[:,2,:])))/6
    dims=v.max(axis=(0,1))-v.min(axis=(0,1))
    return v,dims,vol,nonman
for p in sorted((root/'STL').glob('*.stl')):
    if '_LOW' in p.name: continue
    v,d,vol,bad=mesh(p)
    out.append(f'{p.name}: {len(v)} ucgen, {d.round(2)} mm, hacim {vol:.1f} mm3, acik/tekil kenar={bad}')
    assert vol>0 and bad==0, (p.name,vol,bad)
    coords=v.reshape(-1,3)
    if p.name.startswith('Kalip_erkek'):
        assert np.max(np.abs(d-[68,48,20]))<.08
        curve=coords[coords[:,2]>.01]
        assert np.max(abs(np.hypot(curve[:,0],curve[:,2]+28.5)-48.5))<.01
        out.append("Erkek kalip temas yayinin STL koseleri R48.5, OK")
    if p.name.startswith('Kavis_kontrol'):
        curve=coords[coords[:,2]<23.99]
        assert np.max(abs(np.hypot(curve[:,0],curve[:,2]+39.5)-51.5))<.01
        out.append("Dis mastar STL yay koseleri R51.5, OK")
    if p.name.startswith('Pleksi'):
        radius=np.hypot(coords[:,0],coords[:,2]-27.5)
        assert np.max(np.minimum(abs(radius-48.5),abs(radius-51.5)))<.01
        arc=100*np.max(abs(np.arctan2(coords[:,0],27.5-coords[:,2])))
        assert abs(arc-58)<.01
        out.append(f"Pleksi STL ic/dis yaricap R48.5/R51.5, orta yay {arc:.2f} mm, OK")
# Edge clearance in front of the display only. See tests/check_assembly.py for STL occupancy.
g=-11-(27.5-math.sqrt(48.5**2-16**2)); assert g>1
out += [f'PCB on duzlemi/pleksi ic yuzeyi nominal kenar acikligi: {g:.2f} mm.', 'Fiziksel baski, vida delikleri, termal, optik ve boyun mekanizmasi test edilmedi.']
(root/'Test'/'DOGRULAMA.txt').write_text('\n'.join(out)+'\n')
print('\n'.join(out))

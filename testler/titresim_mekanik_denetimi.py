#!/usr/bin/env python3
"""10 x 3 coin motor, yuvasi ve surucu zarfi: stok taban ile alternatif taban."""
import argparse, pathlib
import numpy as np
import vtk
from vtk.util.numpy_support import vtk_to_numpy
import mekanik_denetim as m

def shape(src, rotate=False):
    tri=vtk.vtkTriangleFilter();tri.SetInputConnection(src.GetOutputPort());tri.Update()
    clean=vtk.vtkCleanPolyData();clean.SetInputConnection(tri.GetOutputPort());clean.Update()
    pd=clean.GetOutput();v=vtk_to_numpy(pd.GetPoints().GetData()).astype(float)
    if rotate:v=v[:,[0,2,1]]
    return v,vtk_to_numpy(pd.GetPolys().GetConnectivityArray()).reshape(-1,3)

def main():
    ap=argparse.ArgumentParser();ap.add_argument("ref",type=pathlib.Path);ap.add_argument("titresim",type=pathlib.Path);a=ap.parse_args()
    m.load(a.ref)
    for name in ("taban_titresim","titresim_yuvasi_x2"):
        m.M[name]=m.stl(a.titresim/f"{name}.stl")
    good=True
    for name,bad,vol,comp in m.mesh_checks():
        if name in ("taban_titresim","titresim_yuvasi_x2"):
            good &= m.report(bad==0 and vol>0 and comp==1,f"{name}: kapali tek ag, {vol/1000:.2f} cm3")
    # Montaj konumu: ayri yuva 0.3 mm bantla, butunlesik yuva tabanla tek parca.
    for label,z in (("ayri",2.5),("butunlesik",2.1)):
        for s in (-1,1):
            center=np.array([s*22.4,0,z])
            v,t=m.M["titresim_yuvasi_x2"];m.M["yuva"+str(s)]=(v+center,t)
            c=vtk.vtkCylinderSource();c.SetRadius(5);c.SetHeight(3);c.SetResolution(64)
            v,t=shape(c,True);m.M["motor"+str(s)]=(v+center+[0,0,.8+1.5+.15],t)
            for x in ("yuva"+str(s),"motor"+str(s)):
                m.BODY.append(x)
                for y in ("govde_on","govde_arka","sasi","REF_kartlar","REF_vida_govde"):
                    d,_=m.clash(x,y,step=.5)
                    good &= m.report(d<=m.TOUCH,f"{label} {x}/{y}: {d:.2f} mm")
                m.BODY.remove(x)
            motor="motor"+str(s);yuva="yuva"+str(s)
            d,_=m.clash(motor,yuva,step=.4);good &= m.report(d<=m.TOUCH,f"{label} {motor}/{yuva}: {d:.2f} mm")
            base="taban" if label=="ayri" else "taban_titresim"
            for x in (motor,yuva) if label=="ayri" else (motor,):
                d,_=m.clash(x,base,step=.4);good &= m.report(d<=m.TOUCH,f"{label} {x}/{base}: {d:.2f} mm")
            for x in (motor,yuva):
                m.Solid.cache.pop(x,None);m._samples.pop(x,None)
    # Direnc.net boyutu 24.7 x 21 x 7 mm; sol yedek plaket ic yuzunde.
    c=vtk.vtkCubeSource();c.SetXLength(7);c.SetYLength(21);c.SetZLength(24.7);c.SetCenter(-18.7,0,29.35)
    m.M["MX1508"]=shape(c);m.BODY.append("MX1508")
    for y in ("govde_on","govde_arka","sasi","REF_kartlar","REF_pan_govde","servo_tablasi","REF_vida_govde"):
        d,_=m.clash("MX1508",y,step=.5);good &= m.report(d<=m.TOUCH,f"MX1508/{y}: {d:.2f} mm")
    print("TITRESIM MONTAJI "+("GECTI" if good else "KALDI"))
    raise SystemExit(0 if good else 1)
if __name__=="__main__":main()

#!/usr/bin/env python3
"""Local supervised TinyML training: WAV (16k mono PCM16) -> 8-bit centroids.
Requires Python 3 + g++ (or CXX env var). No account or internet required."""
import argparse, array, csv, math, os, pathlib, subprocess, sys, tempfile, wave
from collections import Counter
ROOT=pathlib.Path(__file__).resolve().parents[1]
LABELS="unknown merhaba gozkirp gulumse uzul sasir uyu uyan dans kalp nasilsin aferin dur ozel1 ozel2 hey".split()
N=16384; DIM=512; BLOCK=256

def pcm(path, vad):
    with wave.open(str(path),"rb") as f:
        if (f.getnchannels(),f.getsampwidth(),f.getframerate())!=(1,2,16000):
            raise ValueError(f"{path}: must be mono 16kHz signed PCM16 WAV")
        x=array.array("h",f.readframes(f.getnframes()))
    if sys.byteorder!="little": x.byteswap()
    # Similar onset trigger as firmware. Include up to two previous blocks.
    first=None
    for i in range(0,len(x),BLOCK):
        seg=x[i:i+BLOCK]
        if len(seg) and math.sqrt(sum(v*v for v in seg)/len(seg))>=vad:
            first=i;break
    if first is None: raise ValueError(f"{path}: below onset VAD; adjust --vad or recording")
    start=max(0,first-2*BLOCK)
    y=array.array("h",x[start:start+N])
    if len(y)<N:y.extend([0]*(N-len(y)))
    rms=math.sqrt(sum(v*v for v in y)/N)
    if rms<65 or sum(abs(v)>=32760 for v in y)>100:
        raise ValueError(f"{path}: quiet/clipped sample")
    return y

def cos(a,b):
    aa=sum(v*v for v in a);bb=sum(v*v for v in b)
    return sum(x*y for x,y in zip(a,b))/math.sqrt(aa*bb) if aa and bb else -1.0
def round_away(x):return math.floor(x+0.5) if x>=0 else math.ceil(x-0.5)
def load_split(folder,exe,raw,vad):
    rows=[]
    if not folder.exists():return rows
    for i,label in enumerate(LABELS):
        for p in sorted((folder/label).glob("*.wav")):
            with raw.open("wb") as output: pcm(p,vad).tofile(output)
            vec=list(map(int,subprocess.check_output([str(exe),str(raw)],text=True).split()))
            if len(vec)!=DIM:raise RuntimeError("feature size")
            rows.append((i,vec,p))
    return rows
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("dataset",type=pathlib.Path,help="dataset with train/ and optional test/ label folders")
    ap.add_argument("--vad",type=int,default=180)
    ap.add_argument("--output",type=pathlib.Path,default=ROOT/"yazilim"/"MINO_C3"/"factory_model.h")
    ap.add_argument("--report",type=pathlib.Path,default=ROOT/"testler"/"egitim_raporu.csv")
    args=ap.parse_args()
    if not 20<=args.vad<=3000:ap.error("vad 20..3000")
    with tempfile.TemporaryDirectory() as t:
        tmp=pathlib.Path(t);exe=tmp/"feature_cli";raw=tmp/"sample.pcm"
        subprocess.run([os.environ.get("CXX","g++"),"-std=c++17","-O2",str(ROOT/"araclar"/"feature_cli.cpp"),"-o",str(exe)],check=True)
        train=load_split(args.dataset/"train",exe,raw,args.vad)
        test=load_split(args.dataset/"test",exe,raw,args.vad)
    counts=Counter(i for i,_,_ in train)
    # Tek ornekli sinif sessizce dusmesin diye asagida uyari basilir.
    if counts[0]<3 or not any(counts[i]>=3 for i in range(1,len(LABELS))):
        raise SystemExit("Need at least 3 unknown and 3 examples of at least one command")
    for i,n in sorted(counts.items()):
        if n<3: print("WARNING: disabled (less than 3 examples):",LABELS[i])
    proto={}
    for i,_,_ in train:
        if i not in proto:
            v=[a for j,a,_ in train if j==i]
            proto[i]=[round_away(sum(a[k] for a in v)/len(v)) for k in range(DIM)]
    args.output.parent.mkdir(parents=True,exist_ok=True)
    lines=['#pragma once','#include "model.h"','// Locally trained, 8-bit centroid weights.']
    for i,a in sorted(proto.items()):
        lines.append(f"static const int8_t factory_{i}[KWS::DIM]={{"+",".join(map(str,a))+"};")
    lines.append("inline void loadFactory(KWS::Prototype* p){memset(p,0,sizeof(KWS::Prototype)*KWS::CLASSES);")
    for i in sorted(proto): lines.append(f"p[{i}].count={min(32,counts[i])};memcpy(p[{i}].v,factory_{i},KWS::DIM);")
    lines.append("}")
    args.output.write_text("\n".join(lines)+"\n",encoding="utf-8")
    args.report.parent.mkdir(parents=True,exist_ok=True)
    good=0
    with args.report.open("w",encoding="utf-8",newline="") as f:
        w=csv.writer(f);w.writerow(["file","true","prediction","score","margin"])
        for i,a,path in test:
            scores=sorted(((cos(a,v),j) for j,v in proto.items() if counts[j]>=3),reverse=True)
            score,j=scores[0];margin=score-scores[1][0]
            pred=j if j and score>=.72 and margin>=.055 else 0
            good+=pred==i;w.writerow([str(path),LABELS[i],LABELS[pred],round(score,4),round(margin,4)])
    print("Examples:",{LABELS[i]:n for i,n in counts.items()})
    print(f"Independent test: {good}/{len(test)}" if test else "No independent test; accuracy unknown")
    print("Generated",args.output,"; old NVS prototypes override factory until reset YES.")
if __name__=="__main__":main()

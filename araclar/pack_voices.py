#!/usr/bin/env python3
"""Use self-recorded / authorized WAV files. 16 kHz unsigned PCM8 in flash.
Kullanim: python araclar/pack_voices.py [klasor]
16 kHz mono PCM16 WAV icin ffmpeg gerekmez; baska bicimler ffmpeg ile cevrilir."""
import argparse, array, pathlib, subprocess, sys, wave
ROOT=pathlib.Path(__file__).resolve().parents[1]
NAMES="unknown merhaba gozkirp gulumse uzul sasir uyu uyan dans kalp nasilsin aferin dur ozel1 ozel2 dokun cift".split()
def load_u8(p):
    try:
        with wave.open(str(p),"rb") as f:
            if (f.getnchannels(),f.getsampwidth(),f.getframerate())==(1,2,16000):
                a=array.array("h",f.readframes(f.getnframes()))
                if sys.byteorder!="little":a.byteswap()
                return bytes(min(255,max(0,((v+128)>>8)+128)) for v in a)
    except (wave.Error,EOFError):pass
    try:return subprocess.check_output(["ffmpeg","-v","error","-i",str(p),"-ac","1","-ar","16000","-f","u8","-"])
    except FileNotFoundError:raise SystemExit(f"{p.name}: 16 kHz mono PCM16 degil ve ffmpeg bulunamadi")
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("folder",nargs="?",type=pathlib.Path,default=ROOT/"sesler")
    ap.add_argument("--output",type=pathlib.Path,default=ROOT/"yazilim"/"MINO_C3"/"voice_assets.h")
    args=ap.parse_args();clips={}
    for i,name in enumerate(NAMES):
        p=args.folder/(name+".wav")
        if not p.exists():continue
        raw=load_u8(p)
        if not raw or len(raw)>16000*5:raise SystemExit(f"{name}: use 0-5 sec WAV")
        # Fade 5 ms so switching I2S produces fewer clicks
        a=bytearray(raw);n=min(80,len(a)//2)
        for k in range(n):
            for idx in (k,len(a)-1-k):a[idx]=round(128+(a[idx]-128)*k/max(1,n))
        clips[i]=bytes(a)
    total=sum(map(len,clips.values()))
    if total>480000:raise SystemExit("Voice assets >480 kB. Shorten files for 4MB flash.")
    out=['#pragma once','#include <stdint.h>','#include <pgmspace.h>','struct VoiceClip {const uint8_t* data;uint32_t len;};']
    for i,a in clips.items():
        out.append(f"static const uint8_t voice_{i}[] PROGMEM={{")
        for k in range(0,len(a),32):out.append(",".join(map(str,a[k:k+32]))+",")
        out.append("};")
    out.append("static const VoiceClip voiceClips[17] = {")
    for i in range(17):out.append(f"{{voice_{i},{len(clips[i])}}}," if i in clips else "{nullptr,0},")
    out.append("};")
    args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_text("\n".join(out)+"\n",encoding="utf-8")
    print(f"Packed {len(clips)} WAV files; {total} bytes flash; missing files use test chirp.")
if __name__=="__main__":main()

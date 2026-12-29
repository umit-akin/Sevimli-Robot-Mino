#!/usr/bin/env python3
"""Synthetic Turkish keyword examples for pipeline evaluation ONLY, not real speech accuracy."""
import argparse,os,pathlib,subprocess,tempfile,wave,array
ROOT=pathlib.Path(__file__).resolve().parents[1]
LABELS={"merhaba":"Merhaba","gozkirp":"Kırp","gulumse":"Gülümse","uzul":"Üzül","sasir":"Şaşır","uyu":"Uyu","uyan":"Uyan","dans":"Dans","kalp":"Kalp","nasilsin":"Nasılsın","aferin":"Aferin","dur":"Dur","ozel1":"Boncuk","ozel2":"Çiçek","hey":"Hey Mino"}
UNKNOWN=["masa","bardak","kitap","pencere","araba","deniz","güneş","bulut","telefon","selam","elma","sandalye","renk","mavi","kapı","yol"]
def main():
 p=argparse.ArgumentParser();p.add_argument('folder',type=pathlib.Path);p.add_argument('--espeak',default=os.environ.get('ESPEAK_BIN','espeak-ng'));p.add_argument('--data-path',default=os.environ.get('ESPEAK_DATA_DIR',''));a=p.parse_args()
 with tempfile.TemporaryDirectory() as tmp:
  raw=pathlib.Path(tmp)/'sample.wav';res=pathlib.Path(tmp)/'16k.wav'
  # Train/test use different pitch/rate/variant combinations, still the SAME synthetic engine.
  splits={'train':[('tr',145,44),('tr+f3',175,77),('tr',185,57),('tr+f2',200,58),('tr+f3',160,70),('tr',170,52)],'test':[('tr+f2',180,62),('tr',158,48),('tr+f3',195,80)]}
  for split,combos in splits.items():
   for label,word in {'unknown':None,**LABELS}.items():
    for i,(voice,rate,pitch) in enumerate(combos):
     txt=word or UNKNOWN[(i if split=='train' else 10+i)]
     cmd=[a.espeak]+(['--path='+a.data_path] if a.data_path else [])+['-v',voice,'-s',str(rate),'-p',str(pitch),'-w',str(raw),txt]
     subprocess.run(cmd,check=True,stdout=subprocess.DEVNULL)
     subprocess.run(['ffmpeg','-y','-v','error','-i',str(raw),'-ac','1','-ar','16000','-c:a','pcm_s16le',str(res)],check=True)
     dest=a.folder/split/label/f'{i:02}.wav';dest.parent.mkdir(parents=True,exist_ok=True)
     with wave.open(str(res),'rb') as f:data=f.readframes(f.getnframes())
     with wave.open(str(dest),'wb') as f:f.setparams((1,2,16000,0,'NONE','not compressed'));f.writeframes(b'\0'*1600+data)
 print("Synthetic data generated; do not claim human-voice accuracy.")
if __name__=='__main__':main()

#!/usr/bin/env python3
"""Deterministic, local eSpeak NG fallback voice, not an imitation of an anime performer."""
import argparse,csv,os,pathlib,subprocess,tempfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
def main():
 p=argparse.ArgumentParser();p.add_argument('--output',type=pathlib.Path,default=ROOT/'voices/demo')
 p.add_argument('--espeak',default=os.environ.get('ESPEAK_BIN','espeak-ng'));p.add_argument('--data-path',default=os.environ.get('ESPEAK_DATA_DIR',''))
 a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
 # Use explicitly authored response text, no user recordings and no network.
 with tempfile.TemporaryDirectory() as tmp:
  for row in csv.DictReader((ROOT/'voices/yanitlar.csv').open(encoding='utf-8')):
   name,phrase=row['Dosya'],row['Kayit metni']
   raw=pathlib.Path(tmp)/'raw.wav'
   c=[a.espeak]+(["--path="+a.data_path] if a.data_path else [])+['-v','tr+f3','-p','77','-s','190','-a','85','-w',str(raw),phrase]
   subprocess.run(c,check=True)
   subprocess.run(['ffmpeg','-y','-v','error','-i',str(raw),'-ac','1','-ar','16000','-c:a','pcm_s16le',str(a.output/name)],check=True)
 print('Generated synthetic Turkish response WAVs in',a.output)
if __name__=='__main__':main()

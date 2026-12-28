#!/usr/bin/env python3
"""Reproducible non-hardware checks, no external services or user data."""
import csv, math, pathlib, subprocess, tempfile, unittest, wave, array, sys
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from ai_bridge import validate_message,sanitize_reply
class Bridge(unittest.TestCase):
 def test_validation(self):
  self.assertEqual(validate_message({'message':'Merhaba'}),'Merhaba')
  for invalid in ({}, {'message':'   '}, {'message':'a'*501}, {'message':42}, []):
   with self.assertRaises(ValueError):validate_message(invalid)
 def test_sanitize(self):
  self.assertEqual(sanitize_reply({'reply':7,'action':'delete'})['action'],'none')
  self.assertEqual(sanitize_reply({'reply':'a'*400,'action':'heart'}),{'reply':'a'*300,'action':'heart'})
  with self.assertRaises(ValueError):sanitize_reply([])
def wav(p,freq,phase=0.0):
 p.parent.mkdir(parents=True,exist_ok=True)
 n=16384
 vals=array.array('h',[0 if i<512 else int(2500*math.sin(2*math.pi*freq*(i-512)/16000+phase)) for i in range(n)])
 with wave.open(str(p),'wb') as f:
  f.setparams((1,2,16000,n,'NONE','not compressed'));f.writeframes(vals.tobytes())
def run(*args):
 subprocess.run([str(a) for a in args],cwd=ROOT,check=True)
def main():
 with tempfile.TemporaryDirectory() as temp:
  t=pathlib.Path(temp)
  for name in ('model','pet','protocol','neck'):
   run('g++','-std=c++17','-O2',ROOT/'tests'/f'test_{name}.cpp','-o',t/name);run(t/name)
  for armed in (0,1):
   run('g++','-std=c++17','-O2','-DMINO_V04=1',f'-DMINO_NECK_ARMED={armed}',
       '-DARDUINO_USB_CDC_ON_BOOT=1','-I',ROOT/'tests/mocks',ROOT/'tests/test_motion.cpp','-o',t/'motion')
   run(t/'motion')
  for split,n in [('train',4),('test',2)]:
   for label,freq in [('unknown',370),('merhaba',1200)]:
    for i in range(n):wav(t/'data'/split/label/f'{i}.wav',freq+i*3,phase=(.2 if split=='test' else 0))
  run(sys.executable,ROOT/'tools/train_model.py',t/'data','--output',t/'factory.h','--report',t/'report.csv')
  rows=list(csv.DictReader((t/'report.csv').open()))
  assert len(rows)==4 and all(row['true']==row['prediction'] for row in rows)
  wav(t/'voice/merhaba.wav',700)
  run(sys.executable,ROOT/'tools/pack_voices.py',t/'voice','--output',t/'voice.h')
  assert '{voice_1,16384}' in (t/'voice.h').read_text()
  run(sys.executable,ROOT/'mechanical/check_layout.py')
  print('PASS: host C++, synthetic training, WAV packing, CAD geometry.')
 suite=unittest.defaultTestLoader.loadTestsFromTestCase(Bridge)
 if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():raise SystemExit(1)
if __name__=='__main__':main()

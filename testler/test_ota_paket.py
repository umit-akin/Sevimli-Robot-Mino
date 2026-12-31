#!/usr/bin/env python3
import sys,pathlib,tempfile,subprocess
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/"araclar"))
from ota_paket import pack,verify,header
with tempfile.TemporaryDirectory() as d:
 p=pathlib.Path(d);key=p/"test.pem";pub=p/"pub.pem";raw=p/"app.bin";out=p/"out.mino"
 subprocess.run(["openssl","genpkey","-algorithm","EC","-pkeyopt","ec_paramgen_curve:P-256","-out",str(key)],check=True)
 subprocess.run(["openssl","pkey","-in",str(key),"-pubout","-out",str(pub)],check=True)
 raw.write_bytes(b"\xe9"+b"\x42"*65535);header(pub,p/"key.h");pack(raw,out,"v0.9.5","1234abcd",key,pub)
 original=out.read_bytes()
 for at in (8,12,20,53,len(original)-1):
  b=bytearray(original);b[at]^=1;out.write_bytes(b)
  try:verify(out,pub)
  except (ValueError,subprocess.CalledProcessError):continue
  raise AssertionError("Undetected mutation "+str(at))
 out.write_bytes(original);verify(out,pub)
 print("GECTI ECDSA P-256 imza, 5 imaj/başlık/imza mutasyonu reddedildi (geçici test anahtarı)")

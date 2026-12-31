#!/usr/bin/env python3
import re
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/"araclar"))
from ota_paket import code
gradle=(root/"android/app/build.gradle").read_text()
net=(root/"yazilim/MINO_C3/net_config.h").read_text()
app=re.search(r"versionName '([0-9.]+)'",gradle)[1]
firmware=re.search(r'#define MINO_FW_VERSION "([0-9.]+)"',net)[1]
value=int(re.search(r'#define MINO_FW_CODE ([0-9]+)u',net)[1])
assert app==firmware and code("v"+app)==value,(app,firmware,value)
print("GECTI APK/firmware ortak sürümü",app,value)

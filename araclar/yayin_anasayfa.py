#!/usr/bin/env python3
"""Run only after verified signed release creation on the checked-out release commit."""
import re, sys
from pathlib import Path
tag=sys.argv[1] if len(sys.argv)==2 else ""
if not re.fullmatch(r"v\d+\.\d+\.\d+",tag): raise SystemExit("Invalid release tag")
root=Path(__file__).resolve().parents[1]
if not (root/"belgeler/resimler"/f"mino_android_{tag}_qr.png").is_file():raise SystemExit("Release QR missing")
for name in ('README.md','android/README.md'):
    p=root/name
    text=p.read_text(encoding='utf-8')
    boundary=text.index('\n---\n') if name=='README.md' else text.index('**Uygulama görselleri')
    head,tail=text[:boundary],text[boundary:]
    old=re.search(r'/releases/download/(v\d+\.\d+\.\d+)/Mino-Apk-Android-',head)
    if not old:raise SystemExit(f"{name}: download header missing")
    head=head.replace(old[1],tag)
    if name=='README.md':
        head=re.sub(r"(?m)^> \*\*Kurulum notu:\*\*.*$",f"> **Kurulum notu:** {tag} APK önceki v0.9.4 ile aynı imza doğrulamasından geçerek yayımlandı. Daha eski APK'larda imza farklı olabilir. Android'in kurulum onayını ver; eski kurulumu silme. Robot firmware kaynağı ve varsayılan binary yayın paketindedir; gerçek cihaz kabulü gerekir.",head)
    else:
        head=re.sub(r"(?m)^# Mino Android uygulaması .*$",f"# Mino Android uygulaması {tag} (test sürümü)",head)
        head=re.sub(r"(?m)^\*\*Önemli:\*\*.*$",f"**Önemli:** {tag} APK'nın v0.9.4 ile aynı sertifikayı kullandığı yayın işinde doğrulandı. Daha eski APK'larda imza farkı olabilir. Fiziksel robot/telefon kabul testi gereklidir.",head)
    p.write_text(head+tail,encoding='utf-8')

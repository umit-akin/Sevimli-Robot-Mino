#!/usr/bin/env python3
"""Run only after verified v0.9.5 release creation, on the checked-out release commit."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
for name in ('README.md','android/README.md'):
    p=root/name
    text=p.read_text(encoding='utf-8')
    # Only modify the download header. Historical gallery screenshots remain labelled v0.9.4.
    marker='---\n\n## Mino nedir?' if name=='README.md' else '**Uygulama görselleri'
    # README has a security update section before Mino nedir; use first horizontal separator.
    boundary=text.index('\n---\n') if name=='README.md' else text.index(marker)
    head,tail=text[:boundary],text[boundary:]
    head=head.replace('v0.9.4/Mino-Apk-Android-v0.9.4.apk','v0.9.5/Mino-Apk-Android-v0.9.5.apk').replace('mino_android_v0.9.4_qr.png','mino_android_v0.9.5_qr.png')
    head=head.replace('releases/tag/v0.9.4','releases/tag/v0.9.5').replace('v0.9.4 — APK indir','v0.9.5 — APK indir').replace('v0.9.4 (APK)','v0.9.5 (APK)').replace('v0.9.4 (OLED eşitleme ve grafik akışı test sürümü)','v0.9.5 (güvenli eşleştirme test sürümü)').replace('v0.9.4 APK indirme','v0.9.5 APK indirme')
    if name=='README.md':
        head=head.replace("Güncel kaynak yamasının yeni özellikleri henüz bu yayımlanmış APK'ya ve firmware paketine dahil değildir.","v0.9.5 APK önceki v0.9.4 ile aynı imza doğrulamasından geçerek yayımlandı. Robot firmware kaynağı da yayın paketindedir; gerçek cihaz kabul denemesi gereklidir.")
    else:
        start=head.index('**Önemli:**');end=head.index('\n\n',start)
        head=head[:start]+"**Önemli:** v0.9.5 APK'nın eski v0.9.4 ile aynı sertifikayı kullandığı yayın işinde doğrulandı. Önceki daha eski APK'larda imza farkı olabilir. Fiziksel robot/telefon kabul testi gereklidir."+head[end:]
    p.write_text(head+tail,encoding='utf-8')

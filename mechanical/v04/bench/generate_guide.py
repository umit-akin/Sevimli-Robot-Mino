#!/usr/bin/env python3
"""Create bench technical guide from exported CAD silhouettes. Requires numpy/Pillow/reportlab."""
from pathlib import Path
import sys, math
import numpy as np
from reportlab.pdfgen import canvas
from reportlab.lib.units import mm
D=Path(__file__).resolve().parent
sys.path.insert(0,str(D.parent/'technical'))
import generate_drawings as g
def v(name,source=D/'STL',xyz=(0,0,0)):
    return g.mesh(str(source/(name+'.stl'))).copy()+np.array(xyz)
def rotate(a,ax,ay,az):
    th=np.radians([ax,ay,az]);x,y,z=th
    rx=np.array([[1,0,0],[0,np.cos(x),-np.sin(x)],[0,np.sin(x),np.cos(x)]])
    ry=np.array([[np.cos(y),0,np.sin(y)],[0,1,0],[-np.sin(y),0,np.cos(y)]])
    rz=np.array([[np.cos(z),-np.sin(z),0],[np.sin(z),np.cos(z),0],[0,0,1]])
    return a@(rx@ry@rz).T
def header(c,n,title,sub):
    g.rect(c,0,203,297,7,g.GREEN)
    g.text(c,10,193,'MINO  /  İLK BASKI VE MANUEL TEST',9,g.GREEN,True)
    g.text(c,10,181,title,20,g.INK,True)
    g.text(c,10,173,sub,8.8,g.SUB)
    g.line(c,10,13,287,13,g.LIGHT,.3);g.text(c,10,7,'v0.4.1 • Üretim geometrisi değişmedi • Fiziksel kabul yok',8,g.SUB)
    g.text(c,287,7,f'{n}/2',9,g.SUB,True,'right')
def body(c):
    head=[(v('stand'),g.BASE)]
    for s in [-1,1]:head.append((v('rail',xyz=(s*22.65,-18.25,41)),g.FRAME))
    head.append((v('bridge_fixture',xyz=(0,0,53)),g.DOCK))
    head.append((v('carrier',D.parent/'STL',xyz=(0,0,53)),g.FRAME))
    gear=v('gear_test',D.parent/'STL')+np.array([0,0,4.2])
    for s in [-1,1]:
        for xx,rot in [(0,(0,s*90,0)),(s*25.5,(0,-s*90,0)),(s*25.5,(180,0,11.25))]:
            head.append((rotate(gear,*rot)+np.array([xx,0,53]),g.GEAR))
    head.append((rotate(gear,0,0,11.25)+np.array([0,0,53]),g.GEAR))
    return head
def page1(c):
    header(c,1,'Gizli boyun - manuel test fikstürü','Yeni test köprüsü, robot dışında tezgâhta elle döndürme provası; SG90 ve baş takılmaz.')
    items=body(c)
    g.render(c,items,g.ISO,82,80,1.22)
    g.text(c,80,44,'MONTAJ / İZOMETRİK',10,g.INK,True,'center')
    g.leader(c,81,143,22,161,'7 konik dişli',g.GOLD)
    g.leader(c,94,139,130,154,'Test köprüsü',g.PURPLE)
    g.leader(c,115,124,134,133,'2 destek rayı',g.BLUE)
    g.leader(c,63,102,22,115,'2 kule',g.GREEN)
    g.leader(c,72,75,19,66,'86×64 taban',g.GREEN)
    # Top view of stand + rails only (open access)
    it=items[:3];x,y,s=218,115,1.08
    g.render(c,it,g.TOP,x,y,s)
    for xx in [-36,36]:
        for yy in [-34,14]:g.marker(c,x+xx*s,y+yy*s,2.5,g.RED)
    for sign in [-1,1]:
        for u in [-6,6]:g.marker(c,x+(sign*22.65+u)*s,y-23*s,1.6,g.RED)
        for xx in [sign*14.2,sign*31.1]:g.marker(c,x+xx*s,y-15*s,1.6,g.RED)
    g.dimh(c,x-43*s,x+43*s,144,y+22*s,y+22*s,'86')
    g.dimv(c,y-42*s,y+22*s,271,x+43*s,x+43*s,'64')
    g.text(c,x,56,'ÜSTTEN / VIDA EKSENLERİ',10,g.INK,True,'center')
    g.wrap(c,173,49,'Arka ray vidaları: X=±22,65±6 / Y=−23. Köprü vidaları: X=±14,2 ve ±31,1 / Y=−15. Ø2,4 geçiş; kule Ø1,7 pilot. Taban Ø4,5 sabitleme.',111,8.5,4.25,g.INK)
    g.rect(c,10,18,158,22,'#fff0dc',None,2);g.text(c,14,33,'MOTOR VE BAŞ YOK',10,g.GOLD,True)
    g.wrap(c,14,27,'İlk iki dişliyi elle dene. Tüm montaj, gerçek yatak ve metal mil tutucularıyla yüksüz test. Motorlu yük veya üretim onayı değildir.',149,8.7,4.2,g.INK)
    c.showPage()
def page2(c):
    header(c,2,'Kumpas ve tolerans kuponları','Ölçek 1:1 nominal üst görünüş; gerçek delik çapı baskı ve malzemeye göre ölçülür.')
    # servo
    x,y=33,133;g.render(c,[(v('servo_gauge'),g.FRAME)],g.TOP,x,y,1.0)
    for yy in [-16.7,16.7]:g.marker(c,x,y+yy,1.4,g.RED)
    g.dimh(c,x-20,x+20,160,y+23,y+23,'40')
    g.dimv(c,y-23,y+23,60,x+20,x+20,'46')
    g.dimh(c,x-8,x+8,y-3,y-14,y-14,'16')
    g.text(c,33,104,'SG90 KUPONU',9,g.INK,True,'center')
    g.wrap(c,10,98,'16×28 yuva; Y=±16,7, Ø2,4 slot. Gövde/ear/spline gerçek ölçüye göre.',61,8.7,4.3,g.SUB)
    # bearing
    x,y=136,140;g.render(c,[(v('bearing_gauge'),g.BASE)],g.TOP,x,y,1.0)
    dd=[3.0,3.15,3.2,3.3,7,7.15,7.25,7.35,7.5]
    for i,d in enumerate(dd):
        xx=x-36+9*i;g.circle(c,xx,y+1.5,d/2,g.BLUE,.24)
        g.text(c,xx,123,str(d).replace('.',','),7.4,g.BLUE,True,'center')
    g.dimh(c,x-41.5,x+41.5,158,y+11,y+11,'83')
    g.text(c,x,116,'MİL / YATAK MASTARI',10,g.INK,True,'center')
    g.wrap(c,94,110,'Mil ve rulman çevresindeki en küçük serbest geçişi kaydet. Nominal Ø7,25 yuvanın gerçek 7 mm yatağa uyumu.',84,8.5,4.1,g.SUB)
    # cable
    x,y=241,140;g.render(c,[(v('cable_gauge'),g.BASE)],g.TOP,x,y,1.0)
    for i in range(7):
        xx=x-33+11*i;d=4+i*.5;g.circle(c,xx,y+1.4,d/2,g.BLUE,.25);g.text(c,xx,124,f'{d:g}'.replace('.',','),8,g.BLUE,True,'center')
    g.dimh(c,x-41,x+41,158,y+9,y+9,'82')
    g.text(c,x,116,'KABLO DEMETİ MASTARI',10,g.INK,True,'center')
    g.wrap(c,201,110,'8 veya 10 izole iletkeni birlikte geçir. Ø4,5 rahat geçerse Ø5,5 nominal baş deliğinde 1 mm çap farkı; burç ve bükülme ayrıca.',83,8.5,4.2,g.SUB)
    g.line(c,10,86,287,86,g.LIGHT,.3)
    g.text(c,10,77,'BASKI VE KONTROL SIRASI',12,g.INK,True)
    vals=[('1','Kuponlar','M2 pilot, 0,6/1 mm geçme, SG90, yatak ve Ø5,5 kablo.'),('2','İlk diş çifti','Mevcut mesh_fixture + 2 gear_test; elle çevir, sıkışma/backlash kontrol.'),('3','Test standı','Stand + 2 rail + bridge_fixture + carrier ve kalan dişliler; baş ve motor olmadan.'),('4','Ölçü kaydı','Gerçek SG90 spline, kulak, hoparlör, mikrofon ve kablo ölçülerini forma yaz.')]
    for i,(num,title,desc) in enumerate(vals):
        xx=10+(i%2)*139;yy=67-(i//2)*23
        g.dot(c,xx+3,yy,g.GREEN,3);g.text(c,xx+3,yy-1,num,9,'#ffffff',True,'center')
        g.text(c,xx+9,yy-1,title,10,g.INK,True);g.wrap(c,xx+9,yy-7,desc,124,9,4.5,g.SUB)
    g.rect(c,10,17,277,13,'#e5f2ed',None,2)
    g.text(c,14,24,'SAYISAL: 6 STL  ·  19 parça / 171 nötr çift  ·  24 vida erişim probu  ·  fiziksel test bekliyor.',9,g.GREEN,True)
    c.showPage()
c=canvas.Canvas(str(D/'MINO_Ilk_Baski_Kilavuzu.pdf'),pagesize=(297*mm,210*mm),pageCompression=1)
c.setTitle('MINO ilk baskı ve manuel test kılavuzu');page1(c);page2(c);c.save()

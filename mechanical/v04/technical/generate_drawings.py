#!/usr/bin/env python3
"""MINO v0.4.x technical sheets and assembly handbook from exported mesh geometry.
Requirements: numpy Pillow reportlab; run from any directory, writes this folder.
Projection fills are raster CAD silhouettes (not an exact hidden-line solver);
section curves are triangle-plane intersections. Dimensions are mm.
"""
from pathlib import Path
import math, struct, re, io
from functools import lru_cache
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from reportlab.pdfgen import canvas
from reportlab.lib.units import mm
from reportlab.lib.colors import HexColor, Color, white
from reportlab.lib.utils import ImageReader
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont

DIR=Path(__file__).resolve().parent
ROOT=DIR.parent
B=ROOT/'STL'; H=ROOT/'head/STL'
pdfmetrics.registerFont(TTFont('D','/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'))
pdfmetrics.registerFont(TTFont('DB','/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'))
INK='#1b2b37'; LIGHT='#d5e0e5'; SUB='#546977'; BLUE='#176caa'; RED='#bd4a4a'; GREEN='#087f70'; GOLD='#bd7714'; PURPLE='#7950a0'
SHELL='#e4e9e9'; VISOR='#9aabb5'; BASE='#c7e4dd'; GEAR='#f2db9e'; FRAME='#bccedc'; DOCK='#d8c8e6'; WHITE='#ffffff'
@lru_cache(None)
def mesh(p):
    a=Path(p).read_bytes()
    if len(a)>=84 and len(a)==84+50*struct.unpack_from('<I',a,80)[0]:
        return np.frombuffer(a,np.dtype([('n','<f4',(3,)),('v','<f4',(3,3)),('a','<u2')]),offset=84)['v'].astype(float)
    return np.array([[float(i) for i in v] for v in re.findall(rb'vertex\s+([\-\d.eE+]+)\s+([\-\d.eE+]+)\s+([\-\d.eE+]+)',a)]).reshape(-1,3,3)
def m(name,z=0,x=0,y=0,head=False,headz=98):
    v=mesh(str((H if head else B)/(name+'.stl'))).copy()
    if head:v=v[:,:,[0,2,1]]*np.array([1,-1,1]);v[:,:,2]+=headz
    return v+np.array([x,y,z])
def h(name):return mesh(str(H/(name+'.stl'))).copy()
FRONT=np.array([[1,0,0],[0,0,1]])
SIDE=np.array([[0,-1,0],[0,0,1]]) # front is left
BACK=np.array([[-1,0,0],[0,0,1]])
TOP=np.array([[1,0,0],[0,1,0]])
LOCAL=np.array([[1,0,0],[0,1,0]]) # head as exported
ISO=np.array([[.866,-.5,0],[.22,.381,.898]])
def proj(v,p):return v@p.T
def bounds(a):
    r=np.concatenate([v.reshape(-1,3) for v,col in a])
    return r.min(axis=0),r.max(axis=0)
def stroke(c,color=INK,width=.3):c.setStrokeColor(HexColor(color));c.setLineWidth(width*mm)
def fill(c,color=INK):c.setFillColor(HexColor(color))
def line(c,x1,y1,x2,y2,col=INK,w=.24,dash=None):
    stroke(c,col,w)
    if dash:c.setDash(*dash)
    c.line(x1*mm,y1*mm,x2*mm,y2*mm);c.setDash()
def text(c,x,y,s,size=10,col=INK,bold=False,align='left'):
    fill(c,col);c.setFont('DB' if bold else 'D',size)
    getattr(c,{'left':'drawString','right':'drawRightString','center':'drawCentredString'}[align])(x*mm,y*mm,s)
def wrap(c,x,y,s,w,size=9,leading=4.6,col=INK,bold=False):
    f='DB' if bold else 'D'
    for paragraph in s.split('\n'):
        words=paragraph.split();row=''
        for word in words:
            cand=(row+' '+word).strip()
            if pdfmetrics.stringWidth(cand,f,size)>w*mm and row:
                text(c,x,y,row,size,col,bold);y-=leading;row=word
            else:row=cand
        if row:text(c,x,y,row,size,col,bold);y-=leading
        else:y-=leading*.5
    return y
def rect(c,x,y,w,h,color=LIGHT,stroke_color=None,r=0):
    fill(c,color)
    if stroke_color:stroke(c,stroke_color,.25)
    if r:c.roundRect(x*mm,y*mm,w*mm,h*mm,r*mm,stroke=int(bool(stroke_color)),fill=1)
    else:c.rect(x*mm,y*mm,w*mm,h*mm,stroke=int(bool(stroke_color)),fill=1)
def dot(c,x,y,color=RED,r=1.2):
    fill(c,color);c.circle(x*mm,y*mm,r*mm,fill=1,stroke=0)
def circle(c,x,y,r,col=RED,w=.35,dashed=False):
    stroke(c,col,w)
    if dashed:c.setDash(3,2)
    c.circle(x*mm,y*mm,r*mm,stroke=1,fill=0);c.setDash()
def arrow(c,x,y,x2,y2,col=BLUE,w=.3,head=2.1):
    line(c,x,y,x2,y2,col,w);a=math.atan2(y2-y,x2-x);path=c.beginPath();path.moveTo(x2*mm,y2*mm)
    for ang in (a+2.64,a-2.64):path.lineTo((x2+head*math.cos(ang))*mm,(y2+head*math.sin(ang))*mm)
    path.close();fill(c,col);c.drawPath(path,fill=1,stroke=0)
def dimh(c,x1,x2,y,ref1,ref2,label,col=BLUE):
    line(c,x1,ref1,x1,y+1.5,col,.16);line(c,x2,ref2,x2,y+1.5,col,.16)
    xm=(x1+x2)/2;arrow(c,xm,y,x1,y,col,.2,1.7);arrow(c,xm,y,x2,y,col,.2,1.7)
    text(c,xm,y+1.7,label,8.5,col,True,'center')
def dimv(c,y1,y2,x,ref1,ref2,label,col=BLUE):
    line(c,ref1,y1,x+1.5,y1,col,.16);line(c,ref2,y2,x+1.5,y2,col,.16)
    ym=(y1+y2)/2;arrow(c,x,ym,x,y1,col,.2,1.7);arrow(c,x,ym,x,y2,col,.2,1.7)
    c.saveState();c.translate((x-1.9)*mm,ym*mm);c.rotate(90);text(c,0,0,label,8.5,col,True,'center');c.restoreState()
def leader(c,x,y,x2,y2,label,col=RED,align='left'):
    dot(c,x,y,col,.9);line(c,x,y,x2,y2,col,.25)
    text(c,x2+(2 if align=='left' else -2),y2-.8,label,8.5,col,True,align)
def badge(c,x,y,n,s,col):
    fill(c,col);c.circle(x*mm,y*mm,3.3*mm,stroke=0,fill=1);text(c,x,y-1.2,str(n),8,'#ffffff',True,'center');text(c,x+6,y-1.1,s,9,col,True)
def heading(c,n,title,subtitle,W=420,H=297,total=7):
    rect(c,0,H-7,W,7,GREEN)
    text(c,13,H-19,'MINO / V0.4.1  •  TEKNİK RESİM',10,GREEN,True)
    text(c,13,H-33,title,25,INK,True)
    text(c,13,H-41,subtitle,10,SUB)
    line(c,13,16,W-13,16,LIGHT,.3)
    text(c,13,8,'28.12.2026   |   ÖLÇÜ: mm   |   PROTOTİP — fiziksel kabul yok',8,SUB)
    text(c,W-13,8,f'TR-{n:02d}  /  {total}',8,SUB,True,'right')
def legend(c,x,y):
    for i,(s,col) in enumerate([('M2 / vida',RED),('Geçme / kılavuz',GREEN),('Yapıştırıcı',GOLD),('Ölçü / eksen',BLUE),('Ölçüye göre del / sabitle',PURPLE)]):
        dot(c,x,y,col,1.3);text(c,x+3,y-1,s,8,col,True);x+=77 if i==3 else 66
def render(c,items,p,x,y,s=1.0,pxmm=11,outline=True):
    """Draw mesh projection layers; x/y is projected origin; CAD silhouettes, no depth claim."""
    pts=[proj(v,p) for v,col in items]
    m0=np.min([a.min(axis=(0,1)) for a in pts],axis=0)-.65
    m1=np.max([a.max(axis=(0,1)) for a in pts],axis=0)+.65
    W,Hh=np.ceil((m1-m0)*pxmm).astype(int)+1
    img=Image.new('RGBA',(W,Hh),(255,255,255,0))
    for a,(_,col) in zip(pts,items):
        coord=np.ascontiguousarray(np.stack(((a[:,:,0]-m0[0])*pxmm,(m1[1]-a[:,:,1])*pxmm),axis=-1)).round().astype(int)
        mask=Image.new('L',(W,Hh),0);d=ImageDraw.Draw(mask)
        for tri in coord:d.polygon([tuple(t) for t in tri],fill=255)
        if outline:
            edge=Image.new('RGBA',(W,Hh),INK);img.paste(edge,(0,0),mask)
            inner=mask.filter(ImageFilter.MinFilter(5))
        else:inner=mask
        img.paste(Image.new('RGBA',(W,Hh),col),(0,0),inner)
    mem=io.BytesIO();img.save(mem,'PNG');mem.seek(0)
    c.drawImage(ImageReader(mem),(x+m0[0]*s)*mm,(y+m1[1]*s-Hh/pxmm*s)*mm,width=W/pxmm*s*mm,height=Hh/pxmm*s*mm,mask='auto')
def section(c,items,axis,value,p,x,y,s=1,colors=None):
    for idx,(v,col) in enumerate(items):
        d=v[:,:,axis]-value;cross=(d.min(axis=1)<0)&(d.max(axis=1)>0)
        stroke(c,(colors[idx] if colors else INK),.32)
        path=c.beginPath()
        for tri,a in zip(v[cross],d[cross]):
            ends=[]
            for i,j in [(0,1),(1,2),(2,0)]:
                if a[i]*a[j]<0:
                    ends.append(tri[i]+(tri[j]-tri[i])*a[i]/(a[i]-a[j]))
                elif abs(a[i])<1e-8:ends.append(tri[i])
            if len(ends)<2:continue
            l,r=proj(np.array(ends[:2]),p);path.moveTo((x+l[0]*s)*mm,(y+l[1]*s)*mm);path.lineTo((x+r[0]*s)*mm,(y+r[1]*s)*mm)
        c.drawPath(path,stroke=1,fill=0)
def marker(c,x,y,r=1.4,col=RED):
    circle(c,x,y,r,col);line(c,x-r-1,y,x+r+1,y,col,.18);line(c,x,y-r-1,x,y+r+1,col,.18)
def screw(c,x,y,L=8,up=True):
    d=1 if up else -1
    line(c,x,y,x,y+L*d,RED,.7);line(c,x-2,y,x+2,y,RED,1.3);arrow(c,x,y+L*d,x,y+(L+6)*d,RED,.27)
def centerline(c,x,y1,y2):line(c,x,y1,x,y2,BLUE,.18,(6,2))
def boxoutline(c,x,y,w,h,s,col=PURPLE):
    stroke(c,col,.3);c.setDash(3,2);c.rect((x-w*s/2)*mm,(y-h*s/2)*mm,w*s*mm,h*s*mm,fill=0,stroke=1);c.setDash()
def pcb(c,x,y,w,h,label,scale=1):
    rect(c,x-w*scale/2,y-h*scale/2,w*scale,h*scale,'#d5ece5',GREEN,1);text(c,x,y-1,label,8,GREEN,True,'center')
def cell_text(c,x,y,title,desc,w=106):
    text(c,x,y,title,11,INK,True);return wrap(c,x,y-5,desc,w,9,4.5,SUB)

# assembly transforms: see revised SCAD; transform constants will be synchronized after audit
def ext():
    return [(m('body'),SHELL),(m('floor'),SHELL),(m('base_rim',z=-2.2),BASE),(m('collar',z=65),'#9eacb5'),
        (m('Bas_arka_YAN_IZGARA_PROTOTIP',head=True),SHELL),(m('Bas_on_prototip_MIKROFON',head=True),SHELL),(m('Pleksi_3mm_Formlu_REFERANS',head=True),VISOR)]
E=ext()
def interior():
    return [(m('floor'),FRAME),(m('tray',z=11.5),FRAME),(m('servo_deck',z=41.5),FRAME),(m('bearing_bridge',z=53),FRAME),(m('carrier',z=53),FRAME),
        (m('dock_male',z=66.7),DOCK),(m('dock_female',z=69.8),DOCK)]
def page1(c):
    heading(c,1,'Dış geometri / üç görünüş','CAD yüzey izdüşümleri. Dış görünüm ölçek 1:1 (A3, %100 baskı); delik işaretleri renkli açıklamadır.')
    for x,p,t in [(72,FRONT,'ÖN'),(205,SIDE,'SAĞ YAN'),(338,BACK,'ARKA')]:
        order=E if t!='ARKA' else [E[i] for i in [0,1,2,3,6,5,4]]
        if t=='SAĞ YAN':order=E
        render(c,order,p,x,80)
        centerline(c,x,73,208)
        text(c,x,66,t,12,INK,True,'center')
    dimh(c,34,110,71,97,97,'76 nominal')
    dimh(c,172,238,71,98,98,'66 nominal')
    dimh(c,38,106,216,192,192,'68 nominal')
    dimv(c,77.8,204,25,40,45,'126,2 nominal')
    dimv(c,152,204,125,102,102,'52 nominal')
    leader(c,72,200,89,225,'Ø2 mikrofon',GREEN);leader(c,205,120,249,127,'Y=0 servis dikişi',GREEN)
    stroke(c,GOLD,.45);c.roundRect(59*mm,84*mm,26*mm,6*mm,3*mm,stroke=1,fill=0);leader(c,72,87,96,59,'LED yuva 26×6',GOLD)
    stroke(c,PURPLE,.45);c.roundRect(332.5*mm,95.1*mm,11*mm,4.8*mm,2.4*mm,stroke=1,fill=0);leader(c,338,97.5,361,110,'USB-C açıklığı',PURPLE,'left')
    for xx in [-26.7,26.7]:
        for zz in [85.5,110.5]:marker(c,338-xx,80+zz,2.2,RED)
    for xx in [-35.3,35.3]:marker(c,338-xx,97,2.2,RED)
    text(c,338,60,'4 baş + 2 gövde M2 erişimi',9,RED,True,'center')
    text(c,13,46,'AÇIKLAMA',10,GREEN,True)
    wrap(c,13,40,'Baş ve gövde referans eksenleri simetrik. LED ve USB açıklıklarının gerçek kart konnektörüne göre kuru provası gerekir. Kavisli siyah ön yüz ayrı PMMA; OLED arkasındaki aktif alan 29,42 × 14,7 mm. Göz görüntüsü bu teknik paftada gösterilmez.',390,9,4.5,SUB)
    legend(c,13,24);c.showPage()
def page2(c):
    heading(c,2,'Patlatılmış montaj / baş ve alt gövde','Geometriler gerçek STL izdüşümleri; açılmış mesafeler temsili (ölçek yok). Vida eksenleri ve birleşim türleri gösterilir.')
    # head exploded in horizontal arrangement, global iso orientation.
    xlist=[50,125,200]
    for x,obj,col,t in [(50,'Bas_arka_YAN_IZGARA_PROTOTIP',SHELL,'01 Arka kapak'),(125,'Bas_on_prototip_MIKROFON',SHELL,'02 Ön kabuk'),(200,'Pleksi_3mm_Formlu_REFERANS',VISOR,'03 Kavisli PMMA')]:
        v=m(obj,head=True,headz=0);render(c,[(v,col)],ISO,x,199,.93)
        text(c,x,163,t,9,INK,True,'center')
    arrow(c,78,198,96,198,GREEN);arrow(c,171,198,155,198,GOLD)
    badge(c,15,151,'A','Geçme dudağı + mekanik emniyet',GREEN)
    wrap(c,15,145,'Arka kapağı kılavuza oturt; arkadan 4 M2, TR-07. Vida boyunu gerçek baskıda ölç. Sadece sürtünme ile kullanma.',110,9,4.2,SUB)
    badge(c,135,151,'B','Bandı ön kabuk dudağına',GOLD)
    wrap(c,135,145,'0,3 mm nominal bant payı; OLED camına ve görünür alana yapıştırıcı sürme.',93,9,4.2,SUB)
    # right exploded column with actual CAD components, all individually normalized
    colx=300;levels=[('base_rim',36,BASE),('floor',54,FRAME),('body_front',101,SHELL),('tray',151,FRAME),('servo_deck',174,FRAME),('bearing_bridge',199,FRAME),('carrier',219,DOCK),('collar',237,'#a6b9bd')]
    for name,y,col in levels:
        v=m(name);q=proj(v,ISO);v=v # center vertical projection
        render(c,[(v,col)],ISO,colx,y-(q[:,:,1].min()+q[:,:,1].max())/2*.73,.73)
        text(c,342,y-1,('body_front + rear' if name=='body_front' else name),9,INK,True)
        if name not in ('base_rim','collar'):line(c,330,y,340,y,LIGHT)
    centerline(c,colx,25,246)
    for y in [46,72,135,162,186,210,229]:arrow(c,colx,y+4,colx,y-3,GREEN,.25,1.8)
    # detail head connection
    text(c,15,115,'C / Sökülebilir anahtarlı boyun',12,INK,True)
    v1=m('dock_male');v2=m('dock_female');v3=m('dock_latch')
    render(c,[(v1,DOCK)],ISO,50,72,1.9);render(c,[(v2,DOCK)],ISO,125,72,1.9);render(c,[(v3,FRAME)],ISO,191,72,1.9)
    arrow(c,72,81,97,81,GREEN);arrow(c,171,81,153,81,RED)
    text(c,50,55,'Erkek anahtar',9,GREEN,True,'center');text(c,125,55,'Dişi yuva',9,GREEN,True,'center');text(c,191,55,'Mandal',9,RED,True,'center')
    wrap(c,15,45,'Anahtar tork aktarır; mandal sadece tutar. M2 emniyet bağlantısı ve metal mil tutucusu doğrulanmadan başı hareket ettirme. Sağ/sol boyun motorları gövdede kalır.',210,9,4.6,SUB)
    legend(c,13,24);c.showPage()
def page3(c):
    heading(c,3,'A–A / B–B kesitleri ve diferansiyel','Gerçek STL, orta düzlemlerde üçgen-kesit eğrileri. İçerideki elektronikler ve mil/dişli şemaları referans zarfıdır.')
    allp=E+interior();cl=[INK]*len(E)+[BLUE]*len(interior())
    scale=1.30;x=86;y=56
    section(c,allp,1,.017,FRONT,x,y,scale,cl)
    text(c,x,40,'A–A / ÖNDEN (Y ≈ 0)',10,INK,True,'center')
    centerline(c,x,y-4,y+164)
    for xx in [-25.5,25.5]:
        boxoutline(c,x+xx*scale,y+28*scale,14,29,scale)
        text(c,x+xx*scale,y+27*scale,'SG90',8,PURPLE,True,'center')
        line(c,x+xx*scale,y+42.5*scale,x+xx*scale,y+53*scale,RED,.85)
    line(c,x-25.5*scale,y+53*scale,x+25.5*scale,y+53*scale,RED,.65)
    line(c,x,y+53*scale,x,y+70*scale,RED,.65)
    for xx in [-25.5,0,25.5]:
        circle(c,x+xx*scale,y+53*scale,4.7,RED)
    leader(c,x-25.5*scale,y+53*scale,22,153,'Aktarma',RED)
    leader(c,x,y+69*scale,18,169,'Ø3 çıkış mili',RED)
    leader(c,x+10*scale,y+70*scale,121,150,'Baş yuvası',GREEN)
    leader(c,x-25.5*scale,y+7*scale,17,70,'M2 alt bağlantı',RED)
    # side center
    x2=225
    section(c,allp,0,.017,SIDE,x2,y,scale,cl)
    text(c,x2,40,'B–B / YANDAN (X ≈ 0)',10,INK,True,'center')
    centerline(c,x2,y-4,y+164)
    for cy,z,w,hh,l in [(0,7,37,8,'Pil rezervi'),(-19,17.5,21,7,'C3'),(9,17.5,19,7,'AMP'),(0,26,30,7,'Şarj'),(0,37,35,9,'Boost')]:
        boxoutline(c,x2-cy*scale,y+z*scale,w,hh,scale);text(c,x2-cy*scale,y+z*scale-1,l,7.2,PURPLE,False,'center')
    # Local head/bulk sections; label safe schematic
    pcb(c,x2-8.95*scale,y+98*scale,4.1,35.5,'',scale)
    leader(c,x2-8.95*scale,y+98*scale,264,201,'OLED düz panel',GREEN)
    leader(c,x2-22*scale,y+120*scale,184,227,'Mikrofon portu',GREEN)
    leader(c,x2,y+7*scale,261,44,'Pil yalnız rezerv',PURPLE)
    # mechanism movement
    text(c,294,233,'DİFERANSİYEL / İDEAL 1:1',11,INK,True)
    wrap(c,294,226,'Sağ ve sol girdilerin fiziksel işareti servo yönü ve dişli aktarmasına göre kalibre edilir.',110,9,4.4,SUB)
    for yy,l,r,name in [(192,'+','+','PITCH / öne-arkaya'),(153,'+','−','YAW / sağa-sola')]:
        circle(c,315,yy,10,BLUE);circle(c,380,yy,10,BLUE);text(c,315,yy-2,l,18,BLUE,True,'center');text(c,380,yy-2,r,18,BLUE,True,'center')
        line(c,325,yy,370,yy,RED,.6);circle(c,347.5,yy,7,RED);line(c,347.5,yy+7,347.5,yy+17,RED,.5)
        text(c,347.5,yy-17,name,10,INK,True,'center')
    wrap(c,294,116,'L = P + Y; R = P − Y. İlk yazılım sınırı P ±8°, Y ±15°, motor ±20°. Baş ağırlığı, backlash, metal mil tutucu, kablo ve mandal ömrü test edilmeden etkinleştirme.',110,9.5,5,INK)
    rect(c,294,49,111,39,'#fff0dc',None,2)
    text(c,299,80,'ÖNEMLİ',11,GOLD,True)
    wrap(c,299,73,'Dişliler yaklaşık prototip profili. Rulman/şaft ve diş teması gerçek dinamik testten geçmedi. Bu kesit, yük hesabı değildir.',100,9,4.4,INK)
    legend(c,13,24);c.showPage()
def page4(c):
    heading(c,4,'Baş / OLED, vida ve yapıştırma yüzeyleri','Baş lokal koordinatları: X yatay, Y dikey, Z arka yön. Ön kabuk + Ø2 mm akustik giriş; ölçek 2:1.')
    front=h('Bas_on_prototip_MIKROFON');visor=h('Pleksi_3mm_Formlu_REFERANS')
    s=2;ox=84;oy=167
    render(c,[(front,SHELL)],LOCAL,ox,oy,s)
    # true blank unrolled outline overlay is only reference (above projected dimensions)
    render(c,[(visor,'#c7d7dc')],LOCAL,ox,oy,s,outline=True)
    for xx in [-20.5,20.5]:
        for yy in [-13,13]:marker(c,ox+xx*s,oy+yy*s,1.9,RED)
    # glue border schematic traces on projected face; actual ledge section below
    stroke(c,GOLD,.85);c.setDash(4,2);path=c.beginPath()
    for i in range(145):
        u=-26+52*i/144;vy=16-11+math.sqrt(max(0,11**2-max(0,abs(u)-15)**2))
        a=(ox+s*48.5*math.sin(u/50),oy+s*vy)
        if i==0:path.moveTo(a[0]*mm,a[1]*mm)
        else:path.lineTo(a[0]*mm,a[1]*mm)
    for i in range(144,-1,-1):
        u=-26+52*i/144;vy=16-11+math.sqrt(max(0,11**2-max(0,abs(u)-15)**2))
        path.lineTo((ox+s*48.5*math.sin(u/50))*mm,(oy-s*vy)*mm)
    path.close();c.drawPath(path,stroke=1,fill=0);c.setDash()
    marker(c,ox,oy+22*s,1.9,GREEN)
    leader(c,ox,oy+22*s,102,231,'Ø2 port',GREEN)
    text(c,84,104,'ÖNDEN / GİZLİ PİLOT İZLERİ',10,INK,True,'center')
    # inside projected shell explicitly rendered reverse of local z; panel envelope and exact nominal bosses
    x2=239
    render(c,[(front,SHELL)],LOCAL,x2,oy,s)
    pcb(c,x2,oy,32,35.5,'OLED 32 × 35,5',s)
    boxoutline(c,x2,oy,29.42,14.7,s,BLUE)
    for xx in [-20.5,20.5]:
        for yy in [-13,13]:marker(c,x2+xx*s,oy+yy*s,2.5,RED)
    for xx in [-10,10]:
        arrow(c,x2+xx*s,oy-58,x2+xx*s,oy-46,RED,.35)
    dimh(c,x2-20.5*s,x2+20.5*s,224,oy+13*s,oy+13*s,'41')
    dimv(c,oy-13*s,oy+13*s,317,x2+20.5*s,x2+20.5*s,'26')
    text(c,239,104,'ARKA TARAF / KART ZARFI',10,INK,True,'center')
    # Detail sketch of drop-down connection and notes right
    badge(c,333,226,1,'4 × OLED taşıyıcı',RED)
    wrap(c,333,220,'Ø1,7 pilot. Merkezler X=±20,5 / Y=±13. Adaptör slot Ø2,4; PCB deliklerini ölçüp adaptöre aktar.',75,8.6,4.55,SUB)
    badge(c,333,194,2,'2 × baş yuvası',RED)
    wrap(c,333,188,'X=±10; lokal Z=0. Aşağıdan M2 bağlantı, başın içini delmeden. Pilot derinliği kuru ölç.',75,8.6,4.55,SUB)
    badge(c,333,160,3,'Kılavuz / mandal',GREEN)
    wrap(c,333,154,'4 M2 arka kapak vidası; TR-07. Mandal ve metal şaft tutucu ayrıca kontrol edilir.',74,8.6,4.55,SUB)
    badge(c,333,134,4,'Mikrofon + TTP223',PURPLE)
    wrap(c,333,128,'Akustik kanal, üst sensör taşıyıcısı ve gerçek hoparlör montajı modüle göre uyarlanır.',74,8.6,4.55,SUB)
    # actual horizontal section, center Y
    text(c,15,91,'C–C / Y≈0 yatay kesit — PMMA, bant, OLED',11,INK,True)
    p=np.array([[1,0,0],[0,-0,1]])
    section(c,[(front,SHELL),(visor,VISOR)],1,.013,p,94,65,1.45,[INK,GOLD])
    # board local projected section at z~ -11..-6.9
    rect(c,94-16*1.45,65-11*1.45,32*1.45,4.1*1.45,'#d5ece5',GREEN)
    leader(c,94,65-24*1.45,144,28,'3 mm PMMA',GOLD)
    leader(c,94+16*1.45,65-11*1.45,158,55,'4,1 mm PCB',GREEN)
    text(c,215,82,'Bağlantı reçetesi',11,INK,True)
    wrap(c,215,75,'PMMA → yalnız kavisli destek dudağına ince optik uyumlu bant. OLED PCB → adaptör → ön kabuk vidaları. Arka kapak → geçme + 4 M2 (TR-07). TTP223 → yalıtkan ince çift taraflı bant/özel taşıyıcı; elektrot yüzünü boğma.',180,9,4.6,INK)
    legend(c,13,24);c.showPage()
def page5(c):
    heading(c,5,'Bağlantı ve imalat detayları','Ölçü ve çaplar nominal; delik/slotlar gerçek STL üzerinden. Kumpas ve baskı kuponu ile doğrula.')
    # actual floor and tray top
    for x,name,label in [(52,'floor','ALT KAPAK'),(148,'tray','ELEKTRONİK RAF'),(247,'servo_deck','SERVO TAŞIYICI')]:
        render(c,[(m(name),FRAME)],TOP,x,204,1.12)
        text(c,x,164,label,10,INK,True,'center')
        if name!='servo_deck':
            for xx in [-25.5,25.5]:
                for yy in [-15.5,15.5]:marker(c,x+xx*1.12,204+yy*1.12,1.6,RED)
            dimh(c,x-25.5*1.12,x+25.5*1.12,241,221,221,'51')
            dimv(c,204-15.5*1.12,204+15.5*1.12,x+43,176,176,'31')
        else:
            for xx in [-25.5,25.5]:
                for yy in [-16.7,16.7]:marker(c,x+xx*1.12,204+yy*1.12,1.4,RED)
            dimh(c,x-25.5*1.12,x+25.5*1.12,241,222,222,'51')
    wrap(c,295,238,'Alt kapak: 4 × Ø2,4 geçiş; kabuk boss Ø1,7 pilot. Raf: 4 × Ø2,4; M2 standoff/vida boyu ölçülür. Servo deck: 4 × genişletilmiş slot (gerçek SG90 kulağıyla karşılaştır).',110,9,4.6,INK)
    text(c,295,198,'DİŞLİ / YATAK',10,INK,True)
    wrap(c,295,191,'Ø3 çelik mil. Nominal Ø7,25 yatak yuvası; örnek 3×7×3 rulman. Isı ile sıkı geçme yerine mekanik tutucu. Dişli modülü 0,8; 16 diş; yalnız deneysel.',110,9,4.6,SUB)
    line(c,13,155,407,155,LIGHT,.25)
    # Mold & laser blank, scale ~1.15
    text(c,15,145,'DÜZ LAZER AÇINIMI',11,INK,True)
    sx,sy=53,107
    stroke(c,GOLD,.45);c.roundRect((sx-29)*mm,(sy-19)*mm,58*mm,38*mm,14*mm,stroke=1,fill=0)
    dimh(c,sx-29,sx+29,135,126,126,'58')
    dimv(c,sy-19,sy+19,91,sx+29,sx+29,'38')
    text(c,sx,sy-1,'R14 / t 2,8–3,0',9,GOLD,True,'center')
    text(c,15,78,'Alt LED: 24 × 4 R2, ayrı parça',9,GOLD,True)
    stroke(c,GOLD,.4);c.roundRect(18*mm,68*mm,24*mm,4*mm,2*mm,stroke=1,fill=0)
    text(c,15,59,'Kesim DXF/SVG 1:1, kerf telafisi yok.',8,SUB)
    # actual mold curvature side projection
    text(c,113,145,'TERMOFORM KALIP ANA MODELİ',11,INK,True)
    mold=h('Kalip_erkek_R48_5_ANA_MODEL');p=np.array([[1,0,0],[0,0,1]])
    render(c,[(mold,'#d7e4e0')],p,155,91,1)
    dimh(c,121,189,83,91,91,'68')
    dimv(c,91,111,199,189,189,'20')
    text(c,155,117,'R48,5 iç yüzey',9,GREEN,True,'center')
    wrap(c,113,72,'Kalıp 68×48×20. Dış yüzey R51,5. Isı dayanımı onaylanmış takım olmadan sıcak şekillendirme yapma.',95,8.6,4.4,SUB)
    # fit map
    text(c,223,145,'GEÇME / VİDA / BANT DETAYI',11,INK,True)
    x0=239; y0=124
    rect(c,x0,y0-6,23,8,DOCK,INK);rect(c,x0+4,y0+2,15,13,DOCK,INK)
    rect(c,x0-3,y0-1,29,20,'#ffffff',GREEN);rect(c,x0+5,y0+1,13,13,DOCK,RED)
    text(c,278,139,'Birim yüzey boşluğu',9,GREEN,True)
    text(c,278,135,'Serbest geçme hedefi: 1,0 mm/yan',9,GREEN)
    text(c,278,127,'Mandal / kontrollü fit: 0,6 mm/yan',9,GREEN)
    text(c,278,119,'M2: pilot Ø1,7 / geçiş Ø2,4',9,RED)
    line(c,230,111,400,111,LIGHT,.25)
    text(c,223,103,'Tolerans, vida ve yapıştırıcı',11,INK,True)
    wrap(c,223,96,'Baskı kuponundan sonra vida boyunu ve yerel delik çapını seç. 0,4 mm baskı/genleşme payı için serbest geçmeler sıkıştırmaz. PMMA 0,3 mm bant payı nominal; kabuk, PCB ve dişli için gelişigüzel yapıştırıcı kullanma. Her pilot deliği PCB/pil dışında kuru doğrula.',181,9,4.6,INK)
    legend(c,13,24);c.showPage()
def page6(c):
    heading(c,6,'Vida ve delik haritası / yakın plan','Kırmızı daire = mevcut CAD nominal delik merkezi; mor = ölçüye göre emniyet veya ek bağlantı. Yakın plan ölçekleri değişken.')
    # underside of front head in X/Z. CAD projection from actual model, section shows hole pattern.
    v=h('Bas_on_prototip_MIKROFON');p=np.array([[1,0,0],[0,0,1]])
    x,y,s=68,195,1.45
    render(c,[(v,SHELL)],p,x,y,s)
    section(c,[(v,SHELL)],1,-23.013,p,x,y,s,[BLUE])
    for xx in [-10,10]:marker(c,x+xx*s,y,2.0,RED)
    marker(c,x,y-8.7*s,4,GREEN)
    dimh(c,x-10*s,x+10*s,232,y,y,'20')
    text(c,x,156,'BAŞ ALTINDAN / M2',10,INK,True,'center')
    wrap(c,15,149,'İki Ø1,7 pilot X=±10, Z=0. Kablo Ø5,5, X=0 / Z=−8,7. Vida doğrultusu yerel Y. Dişi yuvanın geçiş delikleriyle hizala.',108,9,4.5,SUB)
    # Female and male view from above
    x2,y2,s2=186,205,2.6
    render(c,[(m('dock_female'),DOCK)],TOP,x2,y2,s2)
    for xx in [-10,10]:marker(c,x2+xx*s2,y2,2.6,RED)
    marker(c,x2,y2+7.7*s2,3.0,GREEN)
    dimh(c,x2-10*s2,x2+10*s2,242,y2,y2,'20')
    stroke(c,GREEN,.6);c.rect((x2-7*s2)*mm,(y2-5*s2)*mm,14*s2*mm,10*s2*mm,fill=0,stroke=1)
    text(c,x2,176,'DİŞİ ANAHTAR / ALT YÜZ',10,INK,True,'center')
    wrap(c,140,169,'Ø2,4 geçişler. 14×10×3,9 cep; 12×8×2,9 erkek anahtar. 1 mm/yan fit. Kablo rahatlatma çentiği Ø4. Mandal kuponu ayrı; emniyet sabitlemesi gerçek parçaya göre.',105,9,4.5,SUB)
    x3,y3=322,201
    render(c,[(m('dock_male'),DOCK)],FRONT,x3,y3,4)
    marker(c,x3,y3+1.5*4,3.2,RED)
    line(c,x3,y3-7,x3,y3+27,BLUE,.25,(5,2))
    text(c,x3,186,'ERKEK MİL KAPLİNİ / ÖN',10,INK,True,'center')
    wrap(c,276,180,'Düşey Ø3,2 mil kanalı, yatay Ø2,4 geçiş. Metal 3 mm şaft ve mekanik tutucu kullan. M2 somun/şaft düzlüğü gerçek parça üzerinden seçilir; plastik sürtünmesine güvenilmez.',118,9,4.5,SUB)
    # bottom fastener axis section and functional adhesive diagram
    line(c,13,120,407,120,LIGHT,.25)
    text(c,15,112,'M2 ALT KAPAK / DİKEY KESİT (şematik)',11,INK,True)
    bx=62
    rect(c,bx-21,36,42,6,BASE,INK);rect(c,bx-21,42,42,6,FRAME,INK)
    rect(c,bx-8,48,16,30,SHELL,INK);rect(c,bx-1.8,48,3.6,30,WHITE,RED)
    screw(c,bx,36,30,True);leader(c,bx+7,66,90,83,'Boss pilot Ø1,7',RED)
    leader(c,bx+5,46,90,55,'Geçiş Ø2,4',RED);leader(c,bx+7,39,90,40,'Rim erişim Ø4,8',RED)
    wrap(c,15,29,'4 adet X=±25,5 / Y=±15,5. Boyu kuru ölç; pili delme.',115,8.5,4,SUB)
    text(c,151,112,'KAVİSLİ VİZÖR / KATMAN DETAYI (şematik)',11,INK,True)
    rect(c,155,82,90,9,VISOR,INK);rect(c,155,79,19,3,'#f3cc80',GOLD);rect(c,226,79,19,3,'#f3cc80',GOLD)
    rect(c,155,68,19,11,SHELL,INK);rect(c,226,68,19,11,SHELL,INK)
    rect(c,181,59,38,5,'#d5ece5',GREEN)
    leader(c,222,87,247,101,'3 mm PMMA',GOLD)
    leader(c,168,80,150,94,'0,3 mm bant',GOLD,'left')
    text(c,200,54,'OLED camı / yapıştırılmaz',9,GREEN,True,'center')
    wrap(c,151,44,'Yapıştırıcı yalnız iki kenarda gösterilen destek dudağında çevresel şerit; buna karşılık OLED taşıyıcısı M2 ile sökülebilir. Tam kavis ölçüsü TR-05.',116,8.7,4.3,SUB)
    text(c,284,112,'KAPAK / GÖVDE EMNİYETİ',11,INK,True)
    wrap(c,284,104,'Arka baş: geçme dudak + 4 M2. Alt gövde: ön/arka yarılar + 2 M2 ve 4 alt M2. TR-07. Boyun mandalı: kupon; fiziksel kilitleme doğrulanmadı.',118,9,4.8,INK)
    rect(c,284,49,119,25,'#fff0dc',None,2)
    wrap(c,289,66,'Mor işaretli alanlar yeni delik açılacak kesin nokta değil; gerçek ölçü alınmadan işlem yapma.',108,9,4.5,GOLD,True)
    legend(c,13,21);c.showPage()
def page7(c):
    heading(c,7,'Yeni kapak bağlantıları / dört + iki M2','V0.4.1 revizyonu: arka kapak ve gövde yarıları sökülebilir; çizimler nominal + gerçek STL. Ölçek belirtilen detaylarda farklıdır.')
    # Actual rear head from back, X and Y local
    x,y,s=81,203,1.4
    rear=h('Bas_arka_YAN_IZGARA_PROTOTIP')
    render(c,[(rear,SHELL)],LOCAL,x,y,s)
    for xx in [-26.7,26.7]:
        for yy in [-12.5,12.5]:
            marker(c,x+xx*s,y+yy*s,3.1,RED);circle(c,x+xx*s,y+yy*s,1.68,RED)
    dimh(c,x-26.7*s,x+26.7*s,245,y+12.5*s,y+12.5*s,'53,4')
    dimv(c,y-12.5*s,y+12.5*s,141,x+26.7*s,x+26.7*s,'25')
    text(c,x,157,'ARKA BAŞ / 4 M2',11,INK,True,'center')
    wrap(c,15,150,'Lokal X=±26,7 / Y=±12,5. Küresel X aynı, Z=85,5 ve 110,5. Ø4,4 vida başı cebi, Ø2,4 arka geçiş, Ø1,7 ön pilot. M2×8 yalnız aday.',131,9,4.5,SUB)
    # Body front and rear, shown in plan/iso separated
    x2,y2=204,212
    for nm,xx,cl in [('body_front',x2-22,BASE),('body_rear',x2+25,SHELL)]:
        v=m(nm);r=proj(v,ISO);render(c,[(v,cl)],ISO,xx,y2-(r[:,:,1].min()+r[:,:,1].max())/2*.96,.96)
    arrow(c,x2-5,201,x2+8,201,GREEN,.4);arrow(c,x2+18,185,x2+6,185,GREEN,.4)
    text(c,x2,157,'ÖN / ARKA GÖVDE • Y=0 AYRIMI',10,INK,True,'center')
    wrap(c,151,150,'İç donanımı bir montaj fikstüründe sabitle; iki yarıyı +Y/−Y doğrultusunda kapat. Birleşik body.stl referanstır. Yan dikiş, iki arka M2 ve 4 alt M2 ile tutulur; yapıştırılmaz.',112,9,4.5,SUB)
    x3,y3,s3=341,176,1.07
    render(c,[(m('body_rear'),SHELL)],BACK,x3,y3,s3)
    for xx in [-35.3,35.3]:
        marker(c,x3+xx*s3,y3+17*s3,2.5,RED);circle(c,x3+xx*s3,y3+17*s3,1.28,RED)
    dimh(c,x3-35.3*s3,x3+35.3*s3,169,y3+17*s3,y3+17*s3,'70,6')
    text(c,x3,157,'ARKA GÖVDE / 2 M2',10,INK,True,'center')
    wrap(c,280,150,'X=±35,3, Z=17; eksen Y. Ø4,4 baş cebi arka yarıda, Ø2,4 geçiş; ön yarıda Ø1,7 pilot. M2×8 aday. Vida başı ölçüsü ve malzeme test edilir.',123,9,4.5,SUB)
    line(c,13,120,407,120,LIGHT,.3)
    # Head: exact plane section at x=26.7 local in Y/Z (single adjacent section).
    text(c,15,110,'D–D / gerçek baş vida kesiti (X≈26,7)',11,INK,True)
    p=np.array([[0,0,1],[0,1,0]])
    section(c,[(h('Bas_on_prototip_MIKROFON'),SHELL),(rear,FRAME)],0,26.703,p,71,67,1.7,[BLUE,INK])
    # screw axes and arrow, local z grows right (back)
    for yy in [-12.5,12.5]:
        sy=67+yy*1.7
        arrow(c,115,sy,75,sy,RED,.45)
    text(c,14,33,'ÖN PILOT',9,BLUE,True);text(c,102,33,'ARKADAN',9,RED,True)
    # actual section at z=17 body X/Y, place beside.
    text(c,150,110,'E–E / gövde birleşim kesiti (Z≈17)',11,INK,True)
    section(c,[(m('body_front'),BASE),(m('body_rear'),SHELL)],2,17.003,TOP,210,68,1.18,[BLUE,INK])
    for xx in [-35.3,35.3]:
        arrow(c,210+xx*1.18,32,210+xx*1.18,73,RED,.45)
    text(c,210,22,'−Y / arkadan iki vida',9,RED,True,'center')
    # Explicit screw schematic
    text(c,281,110,'TEK M2 BAĞLANTI / ŞEMATİK',11,INK,True)
    for x00,yy,L in [(284,83,1)]:
        rect(c,x00,yy,21,9,SHELL,INK);rect(c,x00+21,yy,39,9,FRAME,INK);rect(c,x00+60,yy,52,9,BASE,INK)
        rect(c,x00,yy+2,21,5,'#ffffff',RED);rect(c,x00+21,yy+3.2,39,2.6,'#ffffff',RED);rect(c,x00+60,yy+3.7,33,1.6,'#ffffff',RED)
        arrow(c,x00-4,yy+4.5,x00+89,yy+4.5,RED,.55)
    text(c,284,98,'Ø4,4 cep',8,RED,True);text(c,307,98,'Ø2,4 geçiş',8,RED,True);text(c,350,98,'Ø1,7 pilot',8,RED,True)
    wrap(c,281,72,'M2×8 alçak baş prototip: gerçek vida, cep ve diş tutunması ölçülür. Baş reelde 3,75 mm nominal tutunma. Bağlantı kesitleri yük dayanımını kanıtlamaz. LED/PMMA dışında kabukta kalıcı yapıştırma önerilmez.',124,9,4.6,INK)
    rect(c,281,28,124,16,'#fff0dc',None,2);wrap(c,285,38,'Deck/bridge ve mandal emniyeti fiziksel çözülmeden motoru etkinleştirme.',116,8.4,4,GOLD,True)
    legend(c,13,18);c.showPage()
def sheets():
    c=canvas.Canvas(str(DIR/'MINO_V041_Teknik_Resimler.pdf'),pagesize=(420*mm,297*mm),pageCompression=1)
    c.setTitle('MINO v0.4.1 - Teknik resimler ve birleşimler')
    for p in (page1,page2,page3,page4,page5,page6,page7):p(c)
    c.save()
if __name__=='__main__':sheets()

#!/usr/bin/env python3
"""Generate placement and wiring illustrations from v0.4.1 STL silhouettes and CSV envelopes."""
from pathlib import Path
import csv,sys
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Polygon,Rectangle,Circle,FancyBboxPatch
from scipy.spatial import ConvexHull
from reportlab.pdfgen import canvas
from reportlab.lib.units import mm
from reportlab.lib.colors import HexColor
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
D=Path(__file__).resolve().parent;R=D.parent
sys.path.insert(0,str(R/'technical'))
from generate_drawings import m,mesh
INK='#152b38'; SUB='#526975'; BG='#f5f7f7'; TEAL='#137e78'; POWER='#b46d22'; WIRE='#166da5'; MOTOR='#7864a4'; AUDIO='#c85b6e'; FRAME='#a3b4ba'; LIGHT='#dce8e7'
plt.rcParams.update({'font.family':'DejaVu Sans','font.size':11,'text.color':INK,'axes.edgecolor':FRAME,'xtick.color':SUB,'ytick.color':SUB})
rows={r['Modül']:tuple(float(r[k]) for k in ('X','Y','Z','EnX','DerinlikY','YükseklikZ')) for r in csv.DictReader((D/'YERLESIM.csv').open())}
rows['Hoparlör']= (0,-5.5,98,20,5,20)
colors={'LiPo':POWER,'Coin':MOTOR,'C3':TEAL,'MAX':AUDIO,'Şarj':POWER,'Boost':POWER,'MOSFET':MOTOR,'Kapasitör':POWER,'SG90 sol':MOTOR,'SG90 sağ':MOTOR,'OLED':TEAL,'INMP441':WIRE,'TTP223':TEAL,'Hoparlör':AUDIO}
def hull(ax,v,axes,fc='white',ec=FRAME,alpha=1,lw=1.4,zorder=0):
 p=v.reshape(-1,3)[:,axes];p=p[ConvexHull(p).vertices];ax.add_patch(Polygon(p,closed=True,facecolor=fc,edgecolor=ec,alpha=alpha,lw=lw,zorder=zorder))
def shell(ax,axes):
 for n in ['body_front','body_rear']:hull(ax,m(n),axes,'#e6efee',FRAME,.45)
 for n,z in [('base_rim',-2.2),('collar',65)]:hull(ax,m(n,z=z),axes,'#c1d7d4',FRAME,.6)
 for n in ['Bas_on_prototip_MIKROFON','Bas_arka_YAN_IZGARA_PROTOTIP']:hull(ax,m(n,head=True),axes,'#e6efee',FRAME,.36)
 hull(ax,m('Pleksi_3mm_Formlu_REFERANS',head=True),axes,'#253642',INK,.12)
def env(ax,n,axes,label=None,alpha=.85,style='-'):
 v=rows[n];c=np.array(v[:3]);d=np.array(v[3:]);i,j=axes
 ax.add_patch(Rectangle((c[i]-d[i]/2,c[j]-d[j]/2),d[i],d[j],facecolor=colors[n],edgecolor=colors[n],alpha=alpha,lw=1.5,linestyle=style,zorder=3))
 if label: ax.text(c[i],c[j],label,ha='center',va='center',fontsize=8.4,color='white',weight='bold',zorder=4)
def setup(ax,xlim,ylim,title,xlab,ylab):
 ax.set(xlim=xlim,ylim=ylim,aspect='equal',xlabel=xlab,ylabel=ylab);ax.set_title(title,loc='left',fontweight='bold',fontsize=13,pad=10);ax.grid(True,alpha=.15);ax.set_axisbelow(True)
def note(ax,xy,tx,s,color=INK,ha='left'):
 ax.annotate(s,xy=xy,xytext=tx,textcoords='data',ha=ha,va='center',fontsize=9.1,color=color,arrowprops=dict(arrowstyle='-',lw=1.1,color=color),zorder=8)
def head(fig,title,sub):
 fig.text(.045,.955,'MINO  /  ELEKTRONİK  •  v0.4.1',weight='bold',color=TEAL,fontsize=12)
 fig.text(.045,.91,title,weight='bold',color=INK,fontsize=24)
 fig.text(.045,.875,sub,color=SUB,fontsize=10.8)
def foot(fig,s):
 fig.text(.045,.025,s,fontsize=9.4,color=SUB)
def draw_place():
 fig=plt.figure(figsize=(16,10),facecolor=BG);head(fig,'Kartların robot içindeki yerleşimi','Güncel oval STL izdüşümleri + nominal elektronik zarfları. Tüm ölçüler mm; gerçek kablo/soketler henüz ölçülmedi.')
 ax=fig.add_axes([.045,.12,.32,.72]);setup(ax,(-45,45),(-4,128),'Önden | X–Z','X  / sol – sağ','Z')
 shell(ax,(0,2))
 for name in ['LiPo','Coin','C3','MAX','Şarj','Boost','SG90 sol','SG90 sağ','OLED','Hoparlör','INMP441','TTP223']:
  if name in ['MAX','Hoparlör']:continue
  env(ax,name,(0,2),{'LiPo':'LiPo','Coin':'','C3':'C3 + MAX*','Şarj':'Şarj','Boost':'Boost','SG90 sol':'SG90','SG90 sağ':'SG90','OLED':'OLED','INMP441':'MIC','TTP223':'TTP'}.get(name))
 for z,t in [(11.5,'kart rafı'),(41.5,'servo deck')]:ax.plot([-33,33],[z,z],lw=2,color=FRAME,zorder=4)
 ax.plot([-31,31],[53,53],color=POWER,lw=4,solid_capstyle='round',alpha=.9,zorder=4);ax.text(0,54.5,'diferansiyel',ha='center',fontsize=8,weight='bold',color=POWER)
 ax.plot([13.5,13.5,9,0,0,0,0,0,0],[24,31,35,39,44,55,63,70,77],color=WIRE,lw=2.5,ls='--',zorder=6)
 note(ax,(27.5,6.5),(39,1.5),'Coin',MOTOR,ha='right')
 ax.text(0,-1.5,'* Aynı Z; C3 arkada, MAX önde',ha='center',color=SUB,fontsize=8)
 ax=fig.add_axes([.38,.12,.29,.72]);setup(ax,(-37,37),(-4,128),'Yandan | Y–Z','ARKA (−Y)      ÖN (+Y)','Z')
 shell(ax,(1,2))
 for n in ['LiPo','Coin','SG90 sağ','C3','MAX','Şarj','Boost','Kapasitör','MOSFET','OLED','Hoparlör','INMP441','TTP223']:
  if n=='SG90 sağ':env(ax,n,(1,2),None,.12);continue
  if n=='Coin':continue
  env(ax,n,(1,2),{'LiPo':'LiPo','C3':'C3','MAX':'MAX','Şarj':'Şarj','Boost':'Boost','Kapasitör':'C','MOSFET':'FET','OLED':None,'Hoparlör':None,'INMP441':None,'TTP223':None}.get(n))
 for z in (11.5,41.5):ax.plot([-26,26],[z,z],lw=2,color=FRAME,zorder=4)
 ax.plot([-7,7],[53,53],color=POWER,lw=7,alpha=.7,zorder=4)
 path=np.array([[15,24],[16,31],[14,35],[13,39],[12.8,44],[12.5,55],[11,63],[9,70],[8.7,77]])
 ax.plot(*path.T,color=WIRE,lw=3,ls='--',zorder=7)
 ax.annotate('Kablo demeti\n(ön koridor)',xy=(13,55),xytext=(31,60),ha='right',fontsize=9,color=WIRE,arrowprops={'arrowstyle':'-','color':WIRE})
 note(ax,(-5.5,98),(-34,92),'Hoparlör',AUDIO)
 note(ax,(9,98),(33,99),'OLED',TEAL,'right')
 note(ax,(15,111.5),(32,121),'MIC',WIRE,'right')
 note(ax,(-9,115.5),(-34,123),'TTP',TEAL)
 ax.text(0,3,'Taban',ha='center',fontsize=8,color=SUB)
 ax=fig.add_axes([.715,.46,.25,.355]);setup(ax,(-37,37),(-32,32),'Raf üstten | X–Y','X','+Y ön')
 v=mesh(str(D/'STL/tray.stl'));hull(ax,v,(0,1),LIGHT,FRAME)
 for n in ['C3','MAX']:env(ax,n,(0,1),n)
 for x in [-25.5,25.5]:
  for y in [-15.5,15.5]:ax.add_patch(Circle((x,y),1.2,color=INK,zorder=6))
 for x in [-15.5,15.5]:
  for y in [-22,-6,12]:
   ax.add_patch(Circle((x,y),2.3,fc='white',ec=TEAL,lw=1.3,zorder=6));ax.add_patch(Circle((x,y),.85,color=TEAL,zorder=7))
 for x in [-14.5,14.5]:ax.add_patch(Rectangle((x-2,18),4,8,fc='none',ec=WIRE,lw=1.6,zorder=6))
 ax.annotate('USB-C',xy=(0,-29),xytext=(-25,-28),fontsize=8,color=TEAL,arrowprops={'arrowstyle':'->','color':TEAL})
 ax=fig.add_axes([.72,.105,.24,.29]);ax.axis('off')
 ax.text(0,1,'Montaj anahtarı',transform=ax.transAxes,weight='bold',fontsize=13,va='top')
 for i,(co,tx) in enumerate([(TEAL,'C3 / OLED / dokunma'),(POWER,'Pil ve güç kartı rezervleri'),(MOTOR,'Servo / titreşim / MOSFET'),(AUDIO,'Amplifikatör / hoparlör'),(WIRE,'Kablo rotası / mikrofon'),(FRAME,'Raf ve mekanik taşıyıcı')]):
  y=.82-i*.117;ax.add_patch(Rectangle((0,y-.024),.045,.048,transform=ax.transAxes,fc=co,ec='none'));ax.text(.07,y,tx,transform=ax.transAxes,va='center',fontsize=10)
 foot(fig,'PROTOTİP: dış kabuk değişmedi. Üst gücün montajı ve 10 telli demet gerçek bileşen ölçüleriyle onaylanacak; çizgi hareketli kablo halkası değildir.')
 fig.savefig(D/'MINO_Elektronik_Yerlesim.png',dpi=160,facecolor=BG);plt.close(fig)
def card(ax,x,y,w,h,title,body,c=TEAL):
 ax.add_patch(FancyBboxPatch((x,y),w,h,boxstyle='round,pad=.014,rounding_size=.014',fc='white',ec=c,lw=1.6))
 ax.text(x+.013,y+h-.023,title,weight='bold',fontsize=13,color=c,va='top')
 ax.text(x+.013,y+h-.062,body,fontsize=10.5,va='top',linespacing=1.48,color=INK)
def draw_wire():
 fig=plt.figure(figsize=(16,10),facecolor=BG);head(fig,'Kablolama | servis edilebilir demetler','İlk test: pilsiz, native USB CDC ve ayrı akım sınırlı 4,8–5 V. Pin numaraları GPIO’dur; soketler öneri.')
 ax=fig.add_axes([.045,.08,.91,.76]);ax.set(xlim=(0,1),ylim=(0,1));ax.axis('off')
 card(ax,.01,.64,.19,.27,'ESP32-C3','USB-C → 5 V (yalnız USB)\n3V3 → baş sensörleri\nGND → ortak güç eksi\nGPIO4/5 → SDA/SCL\nGPIO6/7 → BCLK/WS\nGPIO3/1 → SD/TOUCH\nGPIO10 → amp DIN',TEAL)
 card(ax,.31,.66,.31,.25,'JH1 | 8 hat (baş)','1  3V3   •   2  GND\n3  SDA / GPIO4   •   4  SCL / GPIO5\n5  TTP OUT / GPIO1\n6  BCLK / GPIO6   •   7  WS / GPIO7\n8  MIC SD / GPIO3',WIRE)
 card(ax,.72,.66,.265,.25,'Hafif baş modülleri','OLED: 3V3, GND, SDA, SCL\nINMP441: 3V3, GND, BCLK, WS, SD\nMikrofon L/R → GND (sol slot)\nTTP223: 3V3, GND, OUT',TEAL)
 card(ax,.01,.21,.19,.30,'Harici 4,8–5 V','Akım sınırlamalı kaynak\n+ → amp ve servo ayrı dal\n− → ortak GND\nServo dalı: ayırma anahtarı\nC3 USB + hattına bağlama!\nLiPo/şarj/boost bağlı değil.',POWER)
 card(ax,.31,.34,.31,.215,'MAX98357A | gövde','VIN = harici 5 V;  GND = ortak\nBCLK GPIO6; LRC GPIO7; DIN GPIO10\nYerel bypass: 10µF + 0,1µF\nSPK+ ve SPK−: yüzer çıkış',AUDIO)
 card(ax,.72,.36,.265,.18,'JH2 | hoparlör (baş)','1  SPK+   •   2  SPK−\n4Ω / 3W; bükümlü çift\nHiçbir ucu GND’ye bağlanmaz.',AUDIO)
 card(ax,.31,.055,.31,.19,'JS-L / JS-R | gövde','GND • harici 4,8–5 V • PWM\nSol GPIO0, sağ GPIO20\nİlk firmware: NECK_ARMED=0',MOTOR)
 card(ax,.72,.055,.265,.19,'JV | titreşim (opsiyon)','GPIO21 → 100Ω → MOSFET gate\n100k gate→GND; motor anma V\nFlyback diyot; jumper KAPALI',MOTOR)
 def arr(a,b,c):
  ax.annotate('',xy=b,xytext=a,arrowprops=dict(arrowstyle='-|>',lw=2.2,color=c,shrinkA=0,shrinkB=0))
 arr((.214,.79),(.296,.79),WIRE);arr((.634,.79),(.706,.79),WIRE)
 arr((.214,.45),(.296,.45),POWER);arr((.634,.445),(.706,.445),AUDIO)
 # Separate signal and ground depiction: small labels and dashed paths.
 ax.plot([.23,.23,.296],[.68,.53,.53],ls='--',color=TEAL,lw=2)
 ax.text(.235,.565,'6/7/10',fontsize=9,color=TEAL)
 ax.plot([.225,.225,.296],[.32,.15,.15],color=POWER,lw=2.2);arr((.275,.15),(.296,.15),POWER)
 ax.plot([.24,.24,.295],[.64,.20,.20],ls='--',color=MOTOR,lw=1.8)
 ax.text(.245,.225,'PWM',fontsize=9,color=MOTOR)
 ax.plot([.11,.11],[.625,.525],ls='--',lw=2,color=SUB);ax.text(.115,.575,'GND ortak',fontsize=9,color=SUB)
 ax.text(.01,.10,'Güç ve sinyal demetleri ayrı;\nJH1/JH2 için kilitli soket boyu ölçülür.',color=SUB,fontsize=10)
 foot(fig,'Bağlantı çizgileri işlevsel demetleri gösterir; KABLO.csv tam pin haritasıdır. 5 V GPIO’ya girmez; şarj/pil devresinin pinleri doğrulanmadı.')
 fig.savefig(D/'MINO_Kablolama.png',dpi=160,facecolor=BG);plt.close(fig)
def draw_rack():
 from mpl_toolkits.mplot3d.art3d import Poly3DCollection
 fig=plt.figure(figsize=(16,10),facecolor=BG);head(fig,'Elektronik raf | M2 bağlantıları','Yeni tabla ve iki güç rafı rayı gerçek STL geometrisinden. Kartlar ve klips konumu ölçüye bağlıdır.')
 triangles=[];facecolors=[]
 def solid(ax,name,xyz,co,alpha=1):
  tri=mesh(str(D/'STL'/name)).copy()+np.array(xyz)
  norms=np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0]);ln=np.linalg.norm(norms,axis=1)
  norms/=np.maximum(ln[:,None],1e-8);light=np.array([-.5,-.4,1]);light/=np.linalg.norm(light)
  hue=np.array(matplotlib.colors.to_rgb(co));sh=.58+.42*np.abs(norms@light)
  rgba=np.column_stack((np.clip(hue[None,:]*sh[:,None]+.1,0,1),np.full(len(tri),alpha)))
  triangles.append(tri);facecolors.append(rgba)
 ax=fig.add_axes([.045,.17,.52,.65],projection='3d')
 ax.set_proj_type('ortho');solid(ax,'tray.stl',(0,0,11.5),'#a6c6c0')
 for x,k in [(-15.5,'L'),(15.5,'R')]:solid(ax,'riser_'+k+'.stl',(x,0,16.8),'#34576c')
 ax.add_collection3d(Poly3DCollection(np.concatenate(triangles),facecolors=np.concatenate(facecolors),edgecolors='none'))
 ax.set(xlim=(-35,35),ylim=(-29,29),zlim=(10,43));ax.set_box_aspect([70,58,33]);ax.view_init(31,-65);ax.set_axis_off()
 ax.text2D(.02,.98,'Gerçek raf STL’leri / izometrik',transform=ax.transAxes,weight='bold',fontsize=14)
 ax.text2D(.08,.05,'1 × tray   +   1 × riser_L   +   1 × riser_R',transform=ax.transAxes,color=SUB,fontsize=11)
 ax=fig.add_axes([.61,.48,.35,.34]);setup(ax,(-38,38),(-32,32),'Tabla M2 ve kanal merkezleri','X','Y')
 v=mesh(str(D/'STL/tray.stl'));hull(ax,v,(0,1),LIGHT,FRAME)
 for x in [-25.5,25.5]:
  for y in [-15.5,15.5]:ax.add_patch(Circle((x,y),1.2,color=INK,zorder=6))
 for x in [-15.5,15.5]:
  for y in [-22,-6,12]:
   ax.add_patch(Circle((x,y),2.3,fc='white',ec=TEAL,lw=1.3,zorder=6));ax.add_patch(Circle((x,y),.85,color=TEAL,zorder=7))
 for x in [-14.5,14.5]:ax.add_patch(Rectangle((x-2,18),4,8,fc='none',ec=WIRE,lw=1.6,zorder=6))
 note(ax,(15.5,-6),(35,-2),'Raf ayağı',TEAL,'right');note(ax,(-15.5,-22),(-35,-27),'C3 klipsi',TEAL)
 note(ax,(-15.5,12),(-34,8),'MAX klipsi',TEAL);note(ax,(25.5,15.5),(35,28),'Ø2,4',INK,'right')
 ax=fig.add_axes([.60,.13,.36,.28]);setup(ax,(-36,32),(10,44),'Güç rayı yandan | Y–Z','Y','Z')
 tri=mesh(str(D/'STL/riser_R.stl')).copy()+np.array([15.5,0,16.8])
 # Exact triangulated projection (not solid hull).
 for t in tri:ax.add_patch(Polygon(t[:,[1,2]],closed=True,fc='#34576c',ec='none',alpha=.85,zorder=2))
 env(ax,'Şarj',(1,2),'Şarj',.55);env(ax,'Boost',(1,2),'Boost',.55)
 ax.axhline(13.3,color=FRAME,lw=2);ax.text(31,23.4,'Z23,4',ha='right',va='bottom',fontsize=9,color=TEAL)
 ax.text(31,32.5,'Z32,5',ha='right',va='bottom',fontsize=9,color=TEAL)
 ax.annotate('M2',xy=(-6,18.8),xytext=(-30,17),fontsize=9,color=TEAL,arrowprops=dict(arrowstyle='->',color=TEAL))
 foot(fig,'Pilot Ø1,7 (kör), eski geçişler Ø2,4; M2 vidası gerçek boy ve pilot kuponuyla seçilir. PCB kenar klipsi ve kart tutucu fiziksel ölçü ister.')
 fig.savefig(D/'MINO_Raf_Montaj.png',dpi=160,facecolor=BG);plt.close(fig)
def pdf():
 p=D/'MINO_Elektronik_Montaj.pdf';W,H=420*mm,297*mm
 pdfmetrics.registerFont(TTFont('DV','/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'))
 pdfmetrics.registerFont(TTFont('DVB','/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'))
 c=canvas.Canvas(str(p),pagesize=(W,H));c.setTitle('MINO Elektronik Montajı')
 for fn in ['MINO_Elektronik_Yerlesim.png','MINO_Raf_Montaj.png','MINO_Kablolama.png']:
  c.setFillColor(HexColor(BG));c.rect(0,0,W,H,fill=1,stroke=0)
  c.drawImage(str(D/fn),0,(H-W*10/16)/2,W,W*10/16,mask='auto')
  c.showPage()
 def txt(x,y,s,size=11,f='DV',co=INK):
  c.setFont(f,size);c.setFillColor(HexColor(co));c.drawString(x*mm,y*mm,s)
 def wrap(x,y,txt0,w,size=11,lead=5.2):
  words=txt0.split();a=''
  for word in words:
   b=(a+' '+word).strip()
   if pdfmetrics.stringWidth(b,'DV',size)>w*mm and a:txt(x,y,a,size);y-=lead;a=word
   else:a=b
  if a:txt(x,y,a,size);y-=lead
  return y
 c.setFillColor(HexColor(BG));c.rect(0,0,W,H,fill=1,stroke=0)
 txt(16,278,'MINO / ELEKTRONİK  •  v0.4.1',12,'DVB',TEAL)
 txt(16,263,'Montaj ve fiziksel kabul sırası',25,'DVB')
 txt(16,253,'Eklenti: eski tray yerine yeni elektronik raf. Oval kabuk ve firmware değiştirilmedi.',11,'DV',SUB)
 blocks=[
 ('01  Alt kat ve kart rafı','Pili henüz takma. Alt kapak, yeni raf ve dört M2 eksenini (X=±25,5; Y=±15,5) kuru prova et. Kartların çıplak lehim yüzlerini yalıt, USB-C arka açıklığını fişle ölç. Sadece boş PCB kenarına yalıtkan klips; C3/amp boss X±15,5, Y−22/+12. Vida ucu tablayı geçmez.'),
 ('02  Güç istifi','Sol/sağ raf rayı X±15,5; Y−6 M2. Alt şarj rayı üstü Z23,4; boost Z32,5. Boost merkezi Y−8. Gerçek kart ve fişler sığarsa kullan; ilk testte bu kartlar enerjisiz. Coin motor pilin yanında (X+27,5) opsiyonel. Pil model/koruma ölçülür.'),
 ('03  Boyun ve baş kabloları','JH1 sekiz sinyal/düşük gerilim hattı; JH2 iki hoparlör teli. Ø2,8 geometrik probun 0,62 mm radyal rezervi var; gerçek demet ölçüsü farklı olabilir. Ø5,5 baş deliği ve dock çentiğine sürtünmesiz geçiş; baş içinde tek tek dallara ayır. Soketleri kapağı açınca erişilebilir yerde tut.'),
 ('04  İlk enerjilendirme','USB ile yalnız C3, OLED, TTP ve MIC. Harici akım sınırlı 4,8–5 V ile amp/servo ayrı besleme; ortak GND, USB +5 V paralel değil. Motor güç anahtarı açık devre. SPK çıkışını GND’ye bağlama. Pil/şarj/boost şemaları doğrulanmadan bağlanmaz.'),
 ('05  Kablo ve RF kabulü','Motorlar disarmed; başı elle bütün sınırlar boyunca döndür. Tellerin dişliye girmediğini, burçta sıkışmadığını, iki uçta strain relief ve gevşek servis halkasının bulunduğunu gözle. Anten metalden uzak; kapak açık/kapalı Wi-Fi/BLE testi. Gerilim, sıcaklık ve akım ölç.'),
 ('06  Ölçü ve tekrar','Gerçek kart en/boy/yükseklikleri, USB fiş, hoparlör çapı, kablo dış çapı, vida uzunluğu ve güç akımları OLCU_ELEKTRONIK.csv. Sayısal raf ve güç yerleşimi geçer; gerçek kablo, PCB, soket, mekanik yük, RF ve termal kabul yapılmadı. Önce manuel boyun test seti.')]
 for j,(title,body) in enumerate(blocks):
  x=16+(j%2)*201;y=237-(j//2)*68
  c.setStrokeColor(HexColor('#d5e3e0'));c.setFillColor(HexColor('#ffffff'));c.roundRect(x*mm,(y-56)*mm,187*mm,61*mm,3*mm,fill=1,stroke=1)
  txt(x+5,y-4,title,14,'DVB',TEAL);wrap(x+5,y-14,body,177,size=11,lead=5.7)
 txt(16,12,'Dijital kontrol: 44 + 220 parça çifti; 5 STL; 10 M2 deliği; 4 raf erişimi; 2 kabuk giriş yolu. Fiziksel test yok.',10,'DV',SUB)
 c.showPage();c.save()
if __name__=='__main__':draw_place();draw_rack();draw_wire();pdf()

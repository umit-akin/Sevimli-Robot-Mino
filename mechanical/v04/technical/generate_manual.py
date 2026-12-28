#!/usr/bin/env python3
"""Generate Turkish assembly handbook from Markdown and technical PDF. numpy/Pillow, reportlab, PyMuPDF."""
from pathlib import Path
from xml.sax.saxutils import escape
from io import BytesIO
import re,fitz
from PIL import Image as PILImage
from reportlab.lib import colors
from reportlab.lib.units import mm
from reportlab.lib.styles import getSampleStyleSheet,ParagraphStyle
from reportlab.platypus import SimpleDocTemplate,Paragraph,Spacer,Image,PageBreak,Table,TableStyle,KeepTogether
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
D=Path(__file__).resolve().parent;ROOT=D.parent.parents[1]
pdfmetrics.registerFont(TTFont('M','/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'))
pdfmetrics.registerFont(TTFont('MB','/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'))
pdfmetrics.registerFontFamily('M',normal='M',bold='MB',italic='M',boldItalic='MB')
C='#1b2b37';A='#087f70';SUB='#536b77';G='#9b5e13'
style={}
for key,size,lead,color,font,space in [('title',26,31,C,'MB',8),('h2',19,24,C,'MB',7),('body',10.2,14.2,C,'M',5),('cap',8.4,11,SUB,'M',5),('banner',11,15,G,'MB',6),('bullet',10.1,14,C,'M',5),('tiny',8.6,12,C,'M',3)]:
 style[key]=ParagraphStyle(key,fontName=font,fontSize=size,leading=lead,textColor=colors.HexColor(color),spaceAfter=space,allowWidows=0,allowOrphans=0)
style['bullet'].leftIndent=12;style['bullet'].firstLineIndent=-12
style['h2'].keepWithNext=True
def P(s,key='body'):
 s=escape(s);s=re.sub(r'\*\*(.*?)\*\*',r'<b>\1</b>',s);s=re.sub(r'`([^`]+)`',r'<font color="#176caa">\1</font>',s)
 s=re.sub(r'\[([^\]]+)\]\(([^)]+)\)',r'<b>\1</b>',s)
 return Paragraph(s,style[key])
doc=fitz.open(D/'MINO_V041_Teknik_Resimler.pdf')
def page_image(n,clip=None,w=173,maxh=100):
 p=doc[n-1];pbox=p.rect
 if clip:box=fitz.Rect(clip[0]*pbox.width,clip[1]*pbox.height,clip[2]*pbox.width,clip[3]*pbox.height)
 else:box=fitz.Rect(0,pbox.height*.145,pbox.width,pbox.height*.935)
 pix=p.get_pixmap(matrix=fitz.Matrix(1.5,1.5),clip=box,alpha=False)
 im=PILImage.frombytes('RGB',(pix.width,pix.height),pix.samples);mem=BytesIO();im.save(mem,'JPEG',quality=87,optimize=True);mem.seek(0)
 h=w*im.height/im.width
 if h>maxh:w*=maxh/h;h=maxh
 return Image(mem,width=w*mm,height=h*mm)
def cad_render():
 im=PILImage.open(D.parent/'MINO_v04_oval_CAD.jpg');return Image(str(D.parent/'MINO_v04_oval_CAD.jpg'),width=173*mm,height=173*mm*im.height/im.width)
def section_fig(n):
 caps={
  1:[(5,(.025,.175,.69,.46),'TR-05 / taşıyıcılar ve nominal delikler')],
  2:[(7,(.36,.175,.98,.47),'TR-07 / gövde yarıları ve arka M2'),(6,(.025,.61,.32,.86),'TR-06 / alt M2 kesiti')],
  3:[(3,(.025,.205,.68,.87),'TR-03 / orta kesitler'),(2,(.025,.57,.555,.81),'TR-02 / anahtar, dişi yuva, mandal')],
  4:[(4,(.02,.18,.755,.64),'TR-04 / OLED taşıyıcı ve pilotlar'),(7,(.025,.17,.34,.47),'TR-07 / 4 arka M2')],
  5:[(5,(.018,.51,.52,.80),'TR-05 / 58×38 açınım ve kalıp'),(6,(.35,.62,.645,.83),'TR-06 / pleksi çerçeve bandı')],
  6:[],7:[(3,(.707,.275,.975,.58),'TR-03 / ideal motor işaretleri')]
 }
 a=caps[n]
 if not a:return []
 if len(a)==1:
  i,clip,cap=a[0];return [page_image(i,clip,w=173 if n==1 else 104,maxh=56),P(cap,'cap')]
 cells=[];ws=[102,70]
 for (i,clip,cap),w in zip(a,ws):
  cells.append([page_image(i,clip,w=w-3,maxh=66),P(cap,'cap')])
 t=Table([cells],colWidths=[w*mm for w in ws],hAlign='LEFT')
 t.setStyle(TableStyle([('VALIGN',(0,0),(-1,-1),'TOP'),('LEFTPADDING',(0,0),(-1,-1),1),('RIGHTPADDING',(0,0),(-1,-1),1),('TOPPADDING',(0,0),(-1,-1),0),('BOTTOMPADDING',(0,0),(-1,-1),0)]))
 return [t]
flow=[]
flow+=[P('MINO  /  V0.4.1  OVAL','cap'),P('Üretim ve montaj kılavuzu','title'),cad_render(),Spacer(1,4*mm),P('Önceki v0.4 dış form renderı (vida değişiklikleri bu renderda yok); güncel v0.4.1 kapak/vida geometrisi TR-01 ve TR-07 paftalarında.','body'),P('ÖN SERİ — Fiziksel ürün kabulü yapılmamıştır; motorlar ilk kurulumda kapalı.','banner'),P('PAFTALAR  TR-01..07: 1:1 dış görünüm, patlatılmış montaj, A–A/B–B kesitleri, baş ve OLED, imalat, vida/delik yakın planı, dört + iki yeni M2.','body'),P('Kırmızı: vida / yeşil: geçme / sarı: yapıştırıcı / mavi: ölçü / mor: gerçek parçaya göre.','body')]
lines=(ROOT/'docs/MINO_V041_MONTAJ.md').read_text().splitlines()
sec=0;sections=[];buf=[]
for row in lines:
 if row.startswith('## '):
  if buf:sections.append((sec,buf))
  sec+=1;buf=[row[3:]]
 elif sec:buf.append(row)
if buf:sections.append((sec,buf))
for n,ls in sections:
 flow.append(PageBreak());flow.append(P(ls[0],'h2'));imgs=section_fig(n)
 if imgs:flow.extend(imgs);flow.append(Spacer(1,1.5*mm))
 i=1
 while i<len(ls):
  s=ls[i].strip()
  if not s:i+=1;continue
  if s.startswith('|'):
   rows=[]
   while i<len(ls) and ls[i].strip().startswith('|'):
    cols=[v.strip() for v in ls[i].strip()[1:-1].split('|')]
    if not all(re.fullmatch(r'[\-: ]+',v) for v in cols):rows.append([P(v,'tiny') for v in cols])
    i+=1
   t=Table(rows,colWidths=[43*mm,129*mm],repeatRows=1,hAlign='LEFT')
   t.setStyle(TableStyle([('BACKGROUND',(0,0),(-1,0),colors.HexColor('#d3e7e2')),('ROWBACKGROUNDS',(0,1),(-1,-1),[colors.HexColor('#f4f8f7'),colors.white]),('VALIGN',(0,0),(-1,-1),'TOP'),('BOTTOMPADDING',(0,0),(-1,-1),4),('TOPPADDING',(0,0),(-1,-1),4)]))
   flow.extend([t,Spacer(1,2*mm)]);continue
  if s.startswith('- '):flow.append(P('• '+s[2:],'bullet'))
  elif re.match(r'^\d+\. ',s):flow.append(P(s,'bullet'))
  else:flow.append(P(s,'body'))
  i+=1

def footer(c,doc):
 W,H=210*mm,297*mm;c.setFillColor(colors.HexColor(A));c.rect(0,H-4*mm,W,4*mm,fill=1,stroke=0)
 c.setFont('MB',8);c.setFillColor(colors.HexColor(A));c.drawString(17*mm,H-12*mm,'MINO  /  V0.4.1  •  MONTAJ')
 c.setFont('M',8);c.setFillColor(colors.HexColor(SUB));c.drawString(17*mm,10*mm,'28.12.2026  |  PROTOTİP — fiziksel kabul yok')
 c.drawRightString(193*mm,10*mm,f'Sayfa {doc.page}')
out=SimpleDocTemplate(str(D/'MINO_V041_Montaj_Kilavuzu.pdf'),pagesize=(210*mm,297*mm),leftMargin=18*mm,rightMargin=18*mm,topMargin=18*mm,bottomMargin=16*mm,title='MINO v0.4.1 - Üretim ve montaj kılavuzu')
out.build(flow,onFirstPage=footer,onLaterPages=footer)

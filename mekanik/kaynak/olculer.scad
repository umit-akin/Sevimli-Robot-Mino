// MINO v0.6 ortak olculer. Birim mm.
// Govde eksenleri: X sag, +Y on, Z yukari.   Bas yerel eksenleri: x sag, y yukari, z arka.
// Bas -> govde: X=x, Y=-z, Z=HEAD_Z+y
include <organic_loft.scad>

HEAD_Z=100;
BOYUT_BOSLUK=0.4;           // servo govdesi cevresinde her yanda bosluk

// --- SG90 (kumpasla dogrula; belgeler/MONTAJ.md olcu tablosu) ---
SG_L=22.8; SG_W=12.2;       // govde boyu ve eni
SG_YAKIN=6.0;               // mil ekseninden govdenin yakin ucuna
SG_KULAK_L=32.2;            // kulaktan kulaga
SG_KULAK_T=2.5;             // kulak kalinligi
SG_ALT=18.4;                // kulak ustunden govde altina
SG_UST=4.3;                 // kulak ustunden govde ustune
SG_KULE=8.3;                // kulak ustunden disli kulesi ustune
SG_DELIK=27.8;              // kulak delikleri arasi
SG_ORTA=SG_L/2-SG_YAKIN;    // govde ortasinin mil eksenine uzakligi (5.4)
BOYNUZ_R=15;                // tek kollu boynuz bu boya kesilir (eksenden uca)

M2_PILOT=1.7; M2_GECIS=2.4; M2_BAS=4.6;

// --- Boyun ---
E=48.6;                     // pan servosunun kulak ustu = servo tablasinin alti
DT=E+6.8;                   // servo tablasinin ustu = donen tablanin kayma yuzeyi (55.4)
TABLA_UST=65.1;             // donen tablanin ustu
TABLA_DUZ=66.4;             // flex boynun oturdugu duz ust
BOYUN_ALT=66.5; BOYUN_R=21.4; BOYUN_TEPE=71.5;  // bombeli flex boyun: alt duzlem, yaricap, tepe
KAFA_ALT_R=30;              // bas alti, tilt ekseni cevresinde bu yaricapta doner; flexe hep ayni uzaklikta kalir
TX=-5.3;                    // tilt servosunun kulak ustu (x)
AY=2.0; AZ=4.5;             // tilt ekseni (bas yerel)
DX0=4.0; DX1=13.4;          // direk kalinligi (x)
PAN_DUR=30;                 // mekanik durdurucu
AYAK=[24,14.5];             // sasi ayaklari ve taban vidalari
DUR_R=17.5; DUR_A=170;      // pan durdurucu vidasi

// --- Gizli miknatis yuvalari: 10 x 1 mm neodim, kabugun icinde. P: dis yuzeydeki nokta, N: disa bakan dogrultu ---
MIK_D=10; MIK_H=1; MIK_ET=1.45;                                      // MIK_ET: miknatisin onunde kalan kabuk; egri yuzeyde yuvanin kenarinda yaklasik 0,8
YUVA_KULAK_P=[21.04,20.64,10.31]; YUVA_KULAK_N=[.444,.815,.372];     // bas yerel, sag; solu aynasi
YUVA_ARKA_P=[0,10.07,23.09]; YUVA_ARKA_N=[0,.202,.979];              // bas yerel, ust; alti aynasi
YUVA_GOGUS_P=[0,31.08,39.44]; YUVA_GOGUS_N=[0,.992,.125];            // govde
YUVA_KOL_P=[35.52,9.55,45.93]; YUVA_KOL_N=[.979,.19,.073];           // govde, sag; solu aynasi
module yon(p,n){translate(p)rotate([0,acos(n[2]/norm(n)),atan2(n[1],n[0])])children();}   // z ekseni n yonune bakar
module mik_yatak(){translate([0,0,-MIK_ET-MIK_H-.45])cylinder(d=MIK_D+2.8,h=6);}             // ice dogru yaka
module mik_goz(){translate([0,0,-MIK_ET-4])cylinder(d=MIK_D+.4,h=4);}                        // iceriden acik goz
module mik_ref(){translate([0,0,-MIK_ET-MIK_H])cylinder(d=MIK_D,h=MIK_H);}
module bas_yuvalari(){                                               // iki yan ust + arkada ust ve alt
 for(s=[0,1]){mirror([s,0,0])yon(YUVA_KULAK_P,YUVA_KULAK_N)children();mirror([0,s,0])yon(YUVA_ARKA_P,YUVA_ARKA_N)children();}
}
module govde_yuvalari(){                                             // gogus + iki kol; hepsi on yarida
 yon(YUVA_GOGUS_P,YUVA_GOGUS_N)children();for(s=[0,1])mirror([s,0,0])yon(YUVA_KOL_P,YUVA_KOL_N)children();
}

module silindirX(d,x0,x1){translate([x0,0,0])rotate([0,90,0])cylinder(d=d,h=x1-x0);}
module yay(r0,r1,a0,a1,h){  // a0..a1 arasi halka dilimi
 n=ceil((a1-a0)/4);
 linear_extrude(height=h)polygon(concat(
  [for(i=[0:n])let(a=a0+(a1-a0)*i/n)[r0*cos(a),r0*sin(a)]],
  [for(i=[n:-1:0])let(a=a0+(a1-a0)*i/n)[r1*cos(a),r1*sin(a)]]));
}
module boynuz_yuvasi(h,bol=0){ // tek kollu SG90 boynuzu; kol +Y
 hull(){cylinder(d=6.6+bol,h=h);translate([0,BOYNUZ_R-2.3,0])cylinder(d=5.0+bol,h=h);}
 cylinder(d=8.4+bol,h=h);
}
// Sablon servo: mil ekseni Z, kulak ustu z=0, uzun taraf +Y
module sg90(boynuz=true,vida=true){
 translate([-SG_W/2,-SG_YAKIN,-SG_ALT])cube([SG_W,SG_L,SG_ALT+SG_UST]);
 difference(){
  translate([-SG_W/2,SG_ORTA-SG_KULAK_L/2,-SG_KULAK_T])cube([SG_W,SG_KULAK_L,SG_KULAK_T]);
  if(!vida)for(s=[-1,1])translate([0,SG_ORTA+s*SG_DELIK/2,-5])cylinder(d=2,h=8,$fn=24);
 }
 translate([0,0,SG_UST-.1])cylinder(d=11.8,h=SG_KULE-SG_UST+.1,$fn=48);
 translate([0,6.6,SG_UST-.1])cylinder(d=5.6,h=SG_KULE-SG_UST+.1,$fn=32);
 translate([0,0,SG_KULE-.1])cylinder(d=4.8,h=3.2,$fn=32);
 translate([-2,-SG_YAKIN-2.5,-SG_ALT+1])cube([4,2.6,3]);           // kablo cikisi
 if(vida)for(s=[-1,1])translate([0,SG_ORTA+s*SG_DELIK/2,0]){
  translate([0,0,-SG_KULAK_T-1.8])cylinder(d=4,h=1.9,$fn=24);
 }
 if(boynuz)sg90_boynuz();
}
module sg90_boynuz(){
 translate([0,0,SG_KULE+.3])cylinder(d=7.2,h=4,$fn=40);
 translate([0,0,SG_KULE+2.8])hull(){cylinder(d=6,h=1.5,$fn=32);translate([0,BOYNUZ_R-2,0])cylinder(d=4,h=1.5,$fn=24);}
 translate([0,0,SG_KULE+4.2])cylinder(d=4.2,h=1.1,$fn=24);
}
module m2(boy){ // referans vida: bas alti z=0, govde +z yonunde (dis adimi icin 1.9 mm)
 cylinder(d=1.9,h=boy,$fn=20);translate([0,0,-1.9])cylinder(d=3.8,h=1.9,$fn=28);
}
module tilt_konumu(){ // sablon servo -> bas yerel
 multmatrix([[0,0,1,TX],[0,-1,0,AY],[1,0,0,AZ],[0,0,0,1]])children();
}

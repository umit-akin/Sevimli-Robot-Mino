// MINO v0.6 aksesuarlari: her biri 10 x 1 mm neodim miknatisla gizli yuvalara tutunur. Lisans: CC BY 4.0.
// Parcalar montaj konumunda cizilir; sag taraf cizilir, solu araclar/stl_uret.py aynalar.
// bas yerel eksenleri: arkalik | kulak | kulak_ic | kurdele | anten_sap | dino      govde eksenleri: rozet | rozet_isaret | kanat | robot_kol
// yalniz: anten_top     referans: miknatis_bas | miknatis_govde
include <olculer.scad>
use <bas.scad>
use <govde.scad>
part="kulak"; $fn=48;
ARA=.2;                         // aksesuar ile kabuk arasi
GOZ=ARA+MIK_H+.1;               // miknatis gozunun tabani (yuva duzleminden)

module bas_bosluk(){scale([(68+2*ARA)/68,(52+2*ARA)/52,(48+2*ARA)/48])raw_head();}
module govde_bosluk(){scale([1+2*ARA/75,1+2*ARA/62,1])dis();}
module goz(){translate([0,0,-3])cylinder(d=MIK_D+.4,h=3+GOZ);}
module mercek(r=7.8,h=2.6){scale([1,1,h/r])sphere(r=r,$fn=64);}      // kenari sifira inen ince taban
module kulakta()yon(YUVA_KULAK_P,YUVA_KULAK_N)children();
module arkada()for(s=[0,1])mirror([0,s,0])yon(YUVA_ARKA_P,YUVA_ARKA_N)children();
module kolda()yon(YUVA_KOL_P,YUVA_KOL_N)translate([0,0,.3])children();   // govdenin yani dumduz degil; kol donerken surtmesin
module goguste()yon(YUVA_GOGUS_P,YUVA_GOGUS_N)children();
module top(p,r)translate(p)sphere(r=r,$fn=26);

// ---------- Sivri arkalik: damla bicimi ----------
module loft4(q,exp=2.4,sub=5,ns=72){                                 // [z, en, boy, y kaymasi]
 rs=[for(i=[0:len(q)-2],k=[0:sub-1])let(t=k/sub)[for(c=[0:3])c==0?q[i][0]+(q[i+1][0]-q[i][0])*t:sample_dim(q,i,t,c)],q[len(q)-1]];
 n=len(rs);e=2/exp;
 pts=[for(r=rs,j=[0:ns-1])let(a=j*360/ns)[r[1]/2*spow(cos(a),e),r[2]/2*spow(sin(a),e)+r[3],r[0]]];
 polyhedron(points=pts,convexity=8,faces=concat([[for(j=[0:ns-1])j]],
  [for(i=[0:n-2],j=[0:ns-1])let(a=i*ns+j,b=(i+1)*ns+j,c=(i+1)*ns+(j+1)%ns,d=i*ns+(j+1)%ns)each[[a,b,c],[a,c,d]]],[[for(j=[ns-1:-1:0])(n-1)*ns+j]]));
}
module arkalik(){
 difference(){
  loft4([[18,46,37,0],[22.5,41.5,34.6,.2],[27.5,32.5,29,1.8],[32.5,23,21.6,4.6],[37.5,15,14.6,7.9],[42,9.4,9.2,10.9],[45.6,5,4.9,13.2],[47.3,2.4,2.3,14.3],[48,.9,.9,14.7]]);
  bas_bosluk();arkada()goz();
 }
}
// ---------- Kedi kulagi: ince yaprak ----------
KA=[13.6,22,10.6]; KB=[27.4,14.4,10.6]; KT=[25,38,10.9]; KM=(KA+KB+KT)/3;
module kulak_yaprak()hull(){top(KA,1.7);top(KB,1.7);top(KT,.95);}
module kulak_cukur(r)hull()for(q=[[KA,8.9],[KB,8.9],[KT,9.95]])translate([KM[0]+(q[0][0]-KM[0])*.6,KM[1]+(q[0][1]-KM[1])*.6+.6,q[1]-5.1])cylinder(r=r,h=6,$fn=24);
module kulak(){difference(){union(){kulak_yaprak();kulakta()mercek();}bas_bosluk();kulakta()goz();difference(){kulak_cukur(1.2);kulakta()mercek(8.4,3.1);}}}   // cukur tabanin ustunde baslar
module kulak_ic(){difference(){intersection(){kulak_cukur(1.1);kulak_yaprak();}bas_bosluk();kulakta()mercek(8.5,3.2);}}
// ---------- Kurdele ----------
module kurdele(){
 difference(){
  union(){
   kulakta()mercek();
   translate(YUVA_KULAK_P)rotate([0,0,-29]){
    hull(){top([0,1.2,0],1.7);top([0,3.3,-.6],1.7);}
    translate([0,3.6,-.6]){
     for(k=[-1,1]){
      difference(){
       hull(){top([k*1.2,0,0],1.4);top([k*8.6,3.2,0],1.25);top([k*8.6,-2.9,0],1.25);}
       hull(){top([k*4.3,.1,-1.7],.5);top([k*7.6,1.9,-1.75],.75);top([k*7.6,-1.6,-1.75],.75);}   // kivrim
      }
      hull(){top([0,0,.4],1);top([k*5.4,-3.6,-1.2],.85);}                                             // uclar
     }
     scale([.9,1.1,1])sphere(r=2.1,$fn=30);
    }
   }
  }
  bas_bosluk();kulakta()goz();
 }
}
// ---------- Anten: esnek sap (flex) + top ----------
AN=YUVA_KULAK_P+2*YUVA_KULAK_N; AP=[AN,AN+7*YUVA_KULAK_N,AN+[5,15,0],AN+[6.2,22,0]];
function bez(t)=AP[0]*pow(1-t,3)+3*AP[1]*t*pow(1-t,2)+3*AP[2]*t*t*(1-t)+AP[3]*t*t*t;
module anten_sap(){difference(){union(){kulakta(){mercek();cylinder(d1=6,d2=2.3,h=5);}for(i=[0:9])hull()for(j=[i,i+1])translate(bez(j/10))sphere(d=2.3,$fn=18);}bas_bosluk();kulakta()goz();}}
module anten_top(){difference(){intersection(){sphere(d=7,$fn=56);translate([-5,-5,-3.2])cube(10);}translate([0,0,-4])cylinder(d=2.4,h=4,$fn=24);}}   // sapa sikica gecer
// ---------- Dino sirti ----------
DN=[[18.4,19.6,.68,.73,5],[13.2,22.1,.47,.88,6.8],[7,23.6,.2,.98,7.8],[.4,24,0,1,7.4],[-6.2,23.7,-.17,.985,6.4],[-12.2,22.3,-.4,.916,5]];
module dino_iz(d){offset(delta=-d)offset(r=-24)offset(r=24)for(q=[[10,6.9,1,3.2],[-10,6.9,-1,3.2],[10,6.9,21,1.5],[-10,6.9,-19.5,1.4]])hull(){translate([0,q[0]])circle(r=q[1]);translate([0,q[2]])circle(r=q[3]);}}
module dino(){
 difference(){
  union(){
   for(q=[[.9,0],[1.3,.25],[1.7,.6],[2,1.05],[2.3,1.7]])intersection(){scale([(68+2*(ARA+q[0]))/68,(52+2*(ARA+q[0]))/52,(48+2*(ARA+q[0]))/48])raw_head();translate([0,0,15.6])linear_extrude(height=14)dino_iz(q[1]);}
   for(p=DN)hull(){
    for(k=[-1,1])translate([0,p[0]+k*p[3]*2.4,p[1]-k*p[2]*2.4])rotate([0,90,0])cylinder(d=1.8,h=3.2,center=true,$fn=20);
    translate([0,p[0]+p[2]*p[4]+1.2,p[1]+p[3]*p[4]])rotate([0,90,0])cylinder(d=1.5,h=1.3,center=true,$fn=20);
   }
  }
  bas_bosluk();arkada()goz();
 }
}
// ---------- Logo rozeti: ornek isaret Mino'nun yuzu; yerine kendi logon (SVG) konabilir ----------
module rozet_sekil(){scale(.82)difference(){offset(r=3.4)square([10.6,5.6],center=true);for(s=[-1,1])translate([s*3.6,0])offset(r=1.1)square([.9,2.2],center=true);}}
module rozet(){difference(){goguste()hull(){translate([0,0,-2])cylinder(d=20,h=3.6,$fn=80);translate([0,0,-2])cylinder(d=18.4,h=4.5,$fn=80);}govde_bosluk();goguste()goz();}}
module rozet_isaret(){goguste()translate([0,0,2.5])rotate([0,0,90])linear_extrude(height=.6)rozet_sekil();}
// ---------- Kollar: ic yuzleri duz. Govde disbukey oldugu icin yuvada cevrilip poz verilebilir ----------
module yarim(x,y,r,h)translate([x,y,ARA])intersection(){scale([1,1,h/r])sphere(r=r,$fn=44);translate([-20,-20,0])cube(40);}
KN=[[0,0,7.4,3],[9,-.6,6.6,2.9],[18,-1.8,5,2.5],[25,-3.4,3.2,2],[29.5,-4.8,1.6,1.4]];               // penguen kanadi: asagi, one, yaricap, kalinlik
module kanat(){kolda()difference(){for(i=[0:3])hull()for(q=[KN[i],KN[i+1]])yarim(q[0],q[1],q[2],q[3]);goz();}}
module pul(x,y,r,h)translate([x,y,ARA])hull(){cylinder(r=r,h=h-.8);cylinder(r=r-.8,h=h);}
module robot_kol(){
 kolda()difference(){
  union(){
   yarim(0,0,7.4,3);pul(0,0,3.9,4);
   hull(){pul(0,0,2.3,3.2);pul(12,0,2.3,3.2);}pul(12,0,3.4,4);
   hull(){pul(12,0,2.1,3);pul(20.5,3.4,2.1,3);}pul(20.5,3.4,2.7,3.6);
   difference(){pul(25.6,5.4,4.3,3);translate([25.6,5.4,-1])cylinder(r=2.3,h=8);translate([25.6,5.4,-1])rotate([0,0,21.8])translate([0,-1.5,0])cube([8,3,8]);}
  }
  goz();
 }
}
if(part=="arkalik")arkalik();
else if(part=="kulak")kulak();
else if(part=="kulak_ic")kulak_ic();
else if(part=="kurdele")kurdele();
else if(part=="anten_sap")anten_sap();
else if(part=="anten_top")anten_top();
else if(part=="dino")dino();
else if(part=="rozet")rozet();
else if(part=="rozet_isaret")rozet_isaret();
else if(part=="kanat")kanat();
else if(part=="robot_kol")robot_kol();
else if(part=="miknatis_bas")bas_yuvalari()translate([0,0,ARA+.05])cylinder(d=MIK_D,h=MIK_H);
else if(part=="miknatis_govde")govde_yuvalari()translate([0,0,ARA+.05])cylinder(d=MIK_D,h=MIK_H);

// MINO v0.6 bas: dis bicim, vizor ve OLED yeri v0.4.1 ile ayni; bas alti flex boynun ustunde kayacak bicimde yuvarlak, miknatis yuvalari icte.
// Yerel eksenler: x sag, y yukari, z arka. Birim mm.
// part = on | arka | arka_duz | braket | direk | oled_sol | oled_sag | kalip | kalip_mastar | vizor |
// referans: oled_zarf | tilt_servo_govde | tilt_boynuz | vida_bas | vida_pivot | bas_moduller | miknatis | dis | hepsi
include <olculer.scad>
part="hepsi";
WIDE_TILT=false; // yalniz genis boyun kabuk varyanti
WIDE_SWEEP=5;
$fn=64;
HW=68; HH=52; HD=48; corner=11.5; wall=1.8;
blank_w=58; blank_h=38; blank_corner=14;
t=3; Rmid=50; Rout=Rmid+t/2; Rin=Rmid-t/2;
cz=Rout-HD/2;
tape=0.3; seat_r=Rin-tape;
fit=1; seam=4; face_gap=.25;
board_w=32; board_h=35.5; board_t=4.1; board_z=-11.0;
N=96;
eps=.025;
module roundedbox(w,h,d,r) {
  hull() for(x=[-1,1],y=[-1,1],z=[-1,1])
    translate([x*(w/2-r),y*(h/2-r),z*(d/2-r)]) sphere(r=r);
}
module frontcyl(r) {translate([0,0,cz]) rotate([90,0,0]) cylinder(r=r,h=120,center=true,$fn=256);}
// Organic head profile: rounded forehead, full cheeks, tapered rear.
head_profile=[[-26,53,39],[-24,61,44],[-20,65,47],[-12,67.8,50.8],[-3,68,52],[6,66,51],[14,59,46],[20,45,36],[23,26,22],[24,2,2]];
module raw_head(){oval_loft(head_profile,2.6,3,72);}
module outer() {intersection(){raw_head();frontcyl(Rout);}}
module interior() {intersection(){scale([(HW-2*wall)/HW,(HH-2*wall)/HH,(HD-2*wall)/HD])raw_head();frontcyl(Rout-wall);}}
module shell(){difference(){outer();interior();}}
function topY(x,w,h,r)=h/2-r+sqrt(max(0,r*r-pow(max(0,abs(x)-(w/2-r)),2)));
function arcpt(u,v,r)=[r*sin(u/Rmid*180/PI),v,cz-r*cos(u/Rmid*180/PI)];
module wrap(w,h,cr,rf,rb,n=N) {
  // Four points per horizontal arc sample: front bottom, front top, rear top, rear bottom.
  p=[for(i=[0:n]) let(u=-w/2+i*w/n,y=topY(u,w,h,cr))
    each [arcpt(u,-y,rf),arcpt(u,y,rf),arcpt(u,y,rb),arcpt(u,-y,rb)]];
  faces=concat([[0,1,2,3]], [for(i=[0:n-1],j=[0:3]) 
      let(a=4*i+j,b=4*(i+1)+j,c=4*(i+1)+(j+1)%4,d=4*i+(j+1)%4) 
      each [[a,b,c],[a,c,d]]], [[4*n+3,4*n+2,4*n+1,4*n]]);
  polyhedron(points=p,faces=faces,convexity=10);
}
module visor(){wrap(blank_w,blank_h,blank_corner,Rout,Rin);}
module pocket(){wrap(blank_w+2*fit,blank_h+2*fit,blank_corner+fit,Rout+2,seat_r);}
module ledge(){
  // Continuous recessed seat; 0.3 mm radial adhesive allowance; no adhesive on OLED.
  intersection(){outer();difference(){
    wrap(blank_w+4*fit,blank_h+4*fit,blank_corner+2*fit,Rout-wall+.65,seat_r-1.7);
    wrap(blank_w-6,blank_h-6,blank_corner-3,Rout+3,seat_r-3);
  }}
}
module rr(w,h,r,th,z) {
 translate([0,0,z])linear_extrude(height=th)offset(r=r)square([w-2*r,h-2*r],center=true);
}
// Rear shell fasteners. Local X left/right, Y vertical, +Z rear.
// Two symmetric pairs. Use the physical coupon to check pilot and head dimensions.
module cap_axes() {
 for(s=[-1,1],v=[-12.5,12.5])translate([s*26.7,v,0])children();
}
module cap_posts(z,h){
 intersection(){
  outer();
  union(){
   cap_axes()translate([0,0,z])cylinder(d=4.6,h=h);
   for(s=[-1,1],v=[-12.5,12.5])
    translate([s*30.2,v,z+h/2])cube([7,3.8,h],center=true);
  }
 }
}
module part_front(){
  difference(){
    union(){
    intersection(){kafa_alti();translate([0,0,-48+seam])cube([120,120,96],center=true);}
    intersection(){union(){
      shell();ledge();
      cap_posts(-3.5,7.5);
      // Tilt braketi icin dort direk; OLED adaptorlerinin (|y|<=18.3) disinda.
      braket_eksen()translate([0,0,-5.2])cylinder(d=4.8,h=BZ+5.2);
      // Kaburga: direkleri en yakin kabuk duvarina baglar.
      for(p=BRAKET_VIDA)translate([p[0]-2.4,p[1]>0?p[1]:p[1]-6,-5.2])cube([4.8,6,BZ+5.2]);
      // Four adjustable-carrier pilot bosses; side rails connect into shell.
      for(s=[-1,1],v=[-13,13]){
        translate([s*20.5,v,-10.4])cylinder(r=2.7,h=4.0);
        translate([s*26.3,v,-8.4]) cube([14.4,5,4],center=true);
      }
    }outer();translate([0,0,-48+seam])cube([120,120,96],center=true);}
    }
    pocket();
    cap_axes()translate([0,0,-2])cylinder(d=1.7,h=8);
    braket_eksen()translate([0,0,-4.0])cylinder(d=M2_PILOT,h=10);
    // Mikrofon deligi tepede: INMP441 ses deligi yukari bakacak sekilde ic yuzeye kopuk halkayla yapisir.
    translate([0,19,-10])rotate([-90,0,0])cylinder(d=2.2,h=10);
    for(s=[-1,1],v=[-13,13]) translate([s*20.5,v,-11])cylinder(d=1.7,h=6);
    alt_agiz();
  }
}
module rear_cap(){
  difference(){
    union(){
      intersection(){shell();translate([0,0,50+seam+face_gap])cube([120,120,100],center=true);}
      cap_posts(4.25,4.0);
      intersection(){
        union(){kafa_alti();intersection(){outer();bas_yuvalari()mik_yatak();}}
        translate([0,0,60+seam+face_gap])cube(120,center=true);
      }
      // Rear shoulder connected to body, sleeve enters front with 1 mm/face clearance.
      difference(){
        oval_plate(66.7,51.4,1.6,seam+face_gap,2.6);
        oval_plate(57.5,42.5,2,seam+face_gap-.2,2.6);
      }
      difference(){
        oval_plate(60.5,45.5,4.0,seam-2.4,2.6);
        oval_plate(57.5,42.5,4.4,seam-2.6,2.6);
      }
    }
    alt_agiz();
    // Gecme halkasi braketin vida ayaklarinda kesilir.
    braket_payi();
    bas_yuvalari()mik_goz();
    // Clear the front posts and their radial ribs for axial assembly.
    for(s=[-1,1],v=[-12.5,12.5])
     translate([s*29.4,v,2.8])cube([12,6.6,2.91],center=true);
    cap_axes(){
     translate([0,0,4])cylinder(d=2.4,h=14);
     translate([0,0,8.25])cylinder(d=4.4,h=20);
    }
  }
}
module vent_cut(){
 for(s=[-1,1],v=[-6,0,6])
   translate([s*32,v,10]) rotate([0,90,0])
     hull() for(u=[-2.7,2.7]) translate([u,0,0]) cylinder(d=1.6,h=12,center=true);
}
module rear_vent(){difference(){rear_cap();vent_cut();}}
module slot(d,l,h){
  hull()for(y=[-l/2,l/2])translate([0,y,0])cylinder(d=d,h=h,center=true);
}
module carrier(s=1){
 // One side = two tabs, PCB holes are intentionally drill-to-fit.
 // Board supports only at PCB edges, use insulating spacers. Central header zone open.
 difference(){
    union(){
      translate([s*19.65,0,0])cube([8.1,36.6,2],center=true);
      for(v=[-13,13])translate([s*17.9,v,0])cube([9.5,7,2],center=true);
    }
    for(v=[-13,13])translate([s*20.5,v,0])slot(2.4,3.6,5);
    // Genis boyun: sag OLED rayinin direge bakan ucunu 1.35 mm kisalt; vida/PCB oturusu ayni.
    if(WIDE_TILT && s==1) translate([-5,-30,-3])cube([19.5,60,6]);
 }
}
module carrier_at(s){ translate([0,0,-5.4])carrier(s);}
// Male mold contact surface R_inner. Master pattern is not thermal service-rated.
// Flat base, 68 x 48, center height 20.
module mold_master(){
  intersection(){
    translate([0,0,10])cube([68,48,20],center=true);
    translate([0,0,20-Rin])rotate([90,0,0])cylinder(r=Rin,h=50,center=true,$fn=256);
  }
}
// Go/no-go visual radius gauge for formed outer surface, not a pressing mold.
module mold_gauge(){
  difference(){
    translate([0,0,12])cube([62,8,24],center=true);
    // concave underside, theoretical R_outer; gauge face center z=12
    translate([0,0,12-Rout])rotate([90,0,0])cylinder(r=Rout,h=12,center=true,$fn=256);
  }
}
// --- Boyun parcalari (bas icinde) ---
BZ=2.0;                                   // braketin oturdugu duzlem
BRAKET_VIDA=[[-12,21.8],[12,21.8],[.4,-21.3],[19,-21]];
module braket_eksen(){for(p=BRAKET_VIDA)translate([p[0],p[1],0])children();}
module direk_agzi(){translate([DX0-.8,-32,-5.7])cube([DX1-DX0+1.6,13.6,19.7]);}
module alt_agiz(){ // stok durdurucu korunur; alternatifte sadece direk agzi genisler
 if(WIDE_TILT) hull() for(a=[-WIDE_SWEEP,0,WIDE_SWEEP])
   translate([0,AY,AZ])rotate([a,0,0])translate([0,-AY,-AZ])direk_agzi();
 else direk_agzi();
 translate([-12,-32,2.5])cube([17,13.6,10.5]);
}
// Bas alti: tilt ekseni cevresinde donel yuzey. Bas egilirken en alt noktasi kubbeden hep ayni uzaklikta kalir.
module kafa_alti(){
 difference(){
  intersection(){
   translate([0,AY,AZ])rotate([0,90,0])rotate_extrude($fn=180)polygon(concat([[0,-24]],[for(x=[-24:1.5:24])[KAFA_ALT_R-6*pow(abs(x)/21.5,5),x]],[[0,24]]));
   translate([0,0,-4])scale([1,1.25,1])raw_head();                    // arkada kafaya karisir
  }
  scale([(HW-1)/HW,(HH-1)/HH,(HD-1)/HD])raw_head();
  for(d=[-.9,1.3,6])translate([0,0,d])alt_agiz();                     // durdurma acisini kabuk belirler, bu ek degil
  translate([-40,-12,-40])cube(80);
 }
}
module ic_hacim(p){intersection(){scale([(HW-2*p)/HW,(HH-2*p)/HH,(HD-2*p)/HD])raw_head();translate([0,0,20])cube([90,90,52],center=true);}}
module braket_payi(){                     // braket ayaklarinin 0,6 mm buyutulmus zarfi (gecme halkasi bolgesi)
 for(s=[-1,1])translate([s*12-3.8,12.6,0])cube([7.6,11.2,7.1]); // vida basina da yer
 intersection(){translate([-23.1,-25,0])cube([46.2,8.1,7.1]);ic_hacim(1.9);}   // kabukta delik acmaz
 for(p=[BRAKET_VIDA[2],BRAKET_VIDA[3]])translate([p[0],p[1],0])cylinder(d=4.7,h=7.1);
}
module braket_ayaklari(){
 intersection(){ic_hacim(2.5);union(){
  for(s=[-1,1])translate([s*12-3.2,13.2,BZ])cube([6.4,11,11.2]);
  translate([TX,-24.5,BZ])cube([8.3,5.7,11.2]);               // servo soldan kayarak girer: solda ayak yok
  translate([14,-24.5,BZ])cube([8.5,7,11.2]);
 }}
}
module braket(){                          // arka yuzu (z=13.2) tablaya gelecek sekilde basilir
 difference(){
  union(){
   braket_ayaklari();
   intersection(){ic_hacim(2.5);union(){
    translate([TX,-21.6,-4.2])cube([3,32.4,17.4]);                 // servo kulak levhasi
    translate([TX,10.5,-1.9])cube([3,4.1,15.1]);                  // ustte OLED bacaklarina yer
    translate([-15.2,13.2,BZ])cube([32.2,3.2,11.2]);              // ust kiris
    translate([TX,9.8,BZ])cube([22.3,4.8,11.2]);
    translate([14,-12,-1.5])cube([3,26.6,14.7]);                  // karsi yatak kolu
    translate([14,-24.5,BZ])cube([3,13,11.2]);
   }}
  }
  translate([TX-1,AY-SG_L+SG_YAKIN-BOYUT_BOSLUK,AZ-SG_W/2-BOYUT_BOSLUK])cube([5,SG_L+2*BOYUT_BOSLUK,SG_W+2*BOYUT_BOSLUK]);
  for(s=[-1,1])hull()for(u=[-.4,.4])translate([0,AY-SG_ORTA+s*SG_DELIK/2+u,AZ])silindirX(M2_PILOT,TX-1,TX+6.2,$fn=24);
  translate([0,AY,AZ])silindirX(2.2,12,19,$fn=24);                // karsi yatak: M2 vida pim gibi calisir
  braket_eksen(){cylinder(d=M2_GECIS,h=20);translate([0,0,BZ+2.6])cylinder(d=M2_BAS,h=20);}
 }
}
module direk(){                           // tabla ustunde sabit; bas bunun cevresinde egilir
 difference(){
  translate([DX0,0,0])rotate([0,90,0])linear_extrude(height=DX1-DX0)union(){   // (u,v)=(-z,y)
   hull(){translate([-AZ,AY])circle(r=6.6,$fn=72);translate([-AZ-5.6,-14.5])square([11.2,1]);translate([-AZ-4,-18])square([8,1]);}
   translate([-AZ-4,-33])square([8,16]);
   hull(){translate([-9,-36.4])square([15,4]);translate([-AZ-4,-31.4])square([8,.1]);}
  }
  // boynuz yuvasi: servoyla birlikte soldan girer, kol asagi bakar
  translate([DX0-1,AY,AZ])multmatrix([[0,0,1,0],[0,-1,0,0],[1,0,0,0],[0,0,0,1]]){
   boynuz_yuvasi(5.5);cylinder(d=5.4,h=5.9);
  }
  translate([0,AY,AZ])silindirX(M2_PILOT,DX0,DX1+1,$fn=24);
  for(z=[6.4,-3.4])translate([8.8,-38,z])rotate([-90,0,0])cylinder(d=M2_PILOT,h=6.4,$fn=24);
 }
}
module oled_zarf(){                       // kart + arkada en cok 4 mm lehim/pim
 translate([0,0,board_z+board_t/2])cube([board_w,board_h,board_t],center=true);
 translate([0,14,board_z+board_t+2])cube([12,5,4],center=true);
}
module vida_bas(){                        // referans vidalar (basla birlikte egilir)
 braket_eksen()translate([0,0,BZ+2.6])mirror([0,0,1])m2(8);
 cap_axes()translate([0,0,8.25])mirror([0,0,1])m2(8);
 for(s=[-1,1],v=[-13,13])translate([s*20.5,v,-4.4])mirror([0,0,1])m2(6);
}
module vida_pivot(){translate([17,AY,AZ])rotate([0,-90,0])m2(8);}
module bas_moduller(){                    // INMP441 (dis cap 14) ve TTP223 (15 x 11) zarflari
 translate([0,18.9,-10])rotate([-90,0,0])cylinder(d=14,h=3.1);
 translate([-7.5,17,4.5])cube([15,2.3,10.2]);
}
module hepsi(){
 color("#e7e7df",.5)part_front();color("#f2f0e8",.4)rear_vent();color("#11191e",.4)visor();
 color("#d98c5f")braket();color("#4f7f9b")direk();color("#3679b0")tilt_konumu()sg90();
 color("#16594f")oled_zarf();color("#899aa4"){carrier_at(1);carrier_at(-1);}
}
if(part=="on")part_front();
else if(part=="arka")rear_vent();
else if(part=="arka_duz")rear_cap();
else if(part=="braket")braket();
else if(part=="direk")direk();
else if(part=="oled_sol")carrier_at(-1);
else if(part=="oled_sag")carrier_at(1);
else if(part=="kalip")mold_master();
else if(part=="kalip_mastar")mold_gauge();
else if(part=="vizor")visor();
else if(part=="oled_zarf")oled_zarf();
else if(part=="vida_bas")vida_bas();
else if(part=="vida_pivot")vida_pivot();
else if(part=="bas_moduller")bas_moduller();
else if(part=="miknatis")bas_yuvalari()mik_ref();
else if(part=="dis")outer();
else if(part=="tilt_servo_govde")tilt_konumu()sg90(false);
else if(part=="tilt_boynuz")tilt_konumu()sg90_boynuz();
else hepsi();

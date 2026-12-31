// MINO v0.6 govde, sasi, donen tabla ve flex boyun. Dis bicim v0.4.1 ile ayni; miknatis yuvalari icte.
// part = on | arka | taban | sasi | servo_tablasi | donen_tabla | boyun_flex | klips
// referans: pan_servo_govde | pan_boynuz | pan_durdurucu | vida_govde | vida_tabla | kartlar | miknatis | dis
include <olculer.scad>
use <titresim_yuvasi.scad>
part="sasi"; $fn=48;
WIDE_TILT=false;
WALL=1.8;
// [z, genislik, derinlik]
DIS=[[0,64,54],[2,70,59],[7,75,64],[17,76,66],[29,75,65],[40,73.5,62],[49,72,60],[55,72,56],[59,69,51],[63,52,43],[66,39,38]];
// Omuzda duvar yatik; yalniz yatay kaydirma orada 0,75 mm birakiyordu. Ic profil ustte asagi da kayar.
IC=[[-.1,60.4,50.4],[2,66.4,55.4],[7,71.4,60.4],[17,72.4,62.4],[29,71.4,61.4],[40,69.9,58.4],[48.7,68.4,56.4],[54.1,68.4,52.4],[57.6,65.4,47.4],[61.2,48.4,39.4],[64.2,35.4,34.4]];
AGIZ_R=18;                       // ust agiz
module dis(){oval_loft(DIS,2.65,3,72);}
module ic(p=0){oval_loft([for(a=IC)[a[0],a[1]-2*p,a[2]-2*p]],2.65,3,72);}
module slot(l,w,h){hull()for(u=[-l/2,l/2])translate([u,0,0])cylinder(d=w,h=h,center=true);}
module ayaklar(){for(s=[-1,1],v=[-1,1])translate([s*AYAK[0],v*AYAK[1],0])children();}

module kabuk(){
 difference(){
  union(){
   difference(){dis();ic();}
   intersection(){dis();ayaklar(){                      // taban ile sasi arasindaki dikmeler
     translate([0,0,2.2])cylinder(d=6.4,h=9.3);
   }}
   intersection(){dis();for(s=[-1,1],v=[-1,1])          // dikmeleri duvara baglayan kaburga
     translate([s*(AYAK[0]+5.5),v*AYAK[1],6.85])cube([11,3.2,9.3],center=true);}
   intersection(){dis();for(s=[-1,1],v=[-1,1])
     translate([s*AYAK[0],v*(AYAK[1]+7),6.85])cube([3.2,14,9.3],center=true);}
  }
  ayaklar()translate([0,0,-1])cylinder(d=M2_GECIS,h=14);
  oval_plate(61.2,51.2,2.3,-.1,2.65);                   // taban oturma agzi
  translate([0,0,56])cylinder(r=AGIZ_R,h=14,$fn=96);
  translate([0,-30,19.6])rotate([90,0,0])slot(5.5,8,14); // C3 USB-C (yalniz programlama)
  translate([20,-26,25])rotate([90,0,0])cylinder(d=6.5,h=14,center=true); // 5 V guc kablosu
 }
}
module bindirme(){                                      // on yarida ic dil, arka yariyi hizalar
 for(s=[-1,1]){
  intersection(){
   difference(){ic(-.3);ic(1.65);}
   translate([s*34,3,37])cube([16,5,9],center=true);
  }
  intersection(){
   difference(){ic(.25);ic(1.65);}
   translate([s*34,-1.5,37])cube([16,6,9],center=true);
  }
 }
}
module yari(on=true){
 difference(){
  union(){
   intersection(){
    union(){kabuk();for(s=[-1,1])translate([s*35.3,0,17])rotate([90,0,0])cylinder(d=4.4,h=11,center=true);}
    translate([0,on?30:-30,34])cube([90,60,72],center=true);
   }
   if(on){bindirme();intersection(){dis();govde_yuvalari()mik_yatak();translate([-60,.1,0])cube(120);}}
  }
  if(on)govde_yuvalari()mik_goz();
  for(s=[-1,1]){
   translate([s*35.3,0,17])rotate([90,0,0])cylinder(d=on?M2_PILOT:M2_GECIS,h=12,center=true);
   if(!on)translate([s*35.3,-4,17])rotate([90,0,0])cylinder(d=4.4,h=32);
  }
 }
}
module taban(){                                         // z=-2.2..2.2; hoparlor asagi bakar
 difference(){
  union(){oval_plate(60.2,50.2,2.2,0,2.65);oval_plate(64,54,2.21,-2.2,2.65);}
  ayaklar(){translate([0,0,-3])cylinder(d=M2_GECIS,h=7);translate([0,0,-3])cylinder(d=M2_BAS,h=2.8);}
  for(x=[-10:4:10])translate([x,0,0])hull()for(y=[-1,1])translate([0,y*(7-abs(x)*.18),-3])cylinder(d=2,h=7,$fn=20);
  translate([0,0,2.2])cube([31.5,21.5,.8],center=true); // 30x20 hoparlor yeri (0,4 mm iz)
  for(s=[-1,1],v=[-1,1])translate([s*12,v*20.5,-2.7])cylinder(d=10.6,h=1);  // yapiskan ayak yuvalari
 }
}
module sasi(){                                          // raf + 4 ayak, tek baski; z=11.5..48.6
 difference(){
  union(){
   translate([0,0,11.5])oval_plate(66,55,1.8,0,2.65);
   ayaklar(){translate([0,0,11.5])cylinder(d=8,h=E-11.5);translate([0,0,13.2])cylinder(d1=11,d2=8,h=3);}
   for(x=[-15.5,15.5],y=[-22,-9,1,13])translate([x,y,13.2])cylinder(d=4.6,h=3.6);
   for(x=[-11,11])translate([x,23,13.1])difference(){   // kablo bagi koprusu
     hull()for(y=[-1.5,1.5])translate([0,y,0])cylinder(d=4,h=3.6);
     translate([0,0,1.7])cube([5,2.6,2.1],center=true);}
  }
  for(x=[-29.5,29.5])translate([x,0,12])cube([4,19,5],center=true);
  ayaklar(){translate([0,0,11])cylinder(d=M2_PILOT,h=10);translate([0,0,E-9])cylinder(d=M2_PILOT,h=10);}
  for(x=[-15.5,15.5],y=[-22,-9,1,13])translate([x,y,12.4])cylinder(d=M2_PILOT,h=5);
  // 24,5 mm genis delikli plaket iki ayagin oluguna ustten kayar (guc karti sagda, solda yedek)
  for(s=[-1,1])translate([s*AYAK[0],0,15+20])cube([1.9,25.2,40],center=true);
 }
}
module servo_tablasi(){                                 // z=48.6..55.4; ustu tablaya donuk basilir
 difference(){
  translate([0,0,E])oval_plate(65.2,48.8,DT-E,0,2.65);
  translate([-SG_W/2-BOYUT_BOSLUK,-SG_YAKIN-BOYUT_BOSLUK,E-1])cube([SG_W+2*BOYUT_BOSLUK,SG_L+2*BOYUT_BOSLUK,1+SG_UST+.4]);
  translate([0,0,E])cylinder(d=12.8,h=10);
  hull(){translate([0,0,E])cylinder(d=6.6,h=10);translate([0,6.6,E])cylinder(d=6.6,h=10);}
  for(s=[-1,1])hull()for(u=[-.4,.4])translate([0,SG_ORTA+s*SG_DELIK/2+u,E-1])cylinder(d=M2_PILOT,h=6.8,$fn=24);
  translate([0,0,E-1])yay(12.8,18,200,324,9);          // bas kablosu
  ayaklar(){translate([0,0,E-1])cylinder(d=M2_GECIS,h=10);translate([0,0,DT-2.3])cylinder(d=M2_BAS,h=3);}
  translate([DUR_R*cos(DUR_A),DUR_R*sin(DUR_A),E-1])cylinder(d=M2_PILOT,h=9,$fn=24);
 }
}
module donen_tabla(){                                   // z=55.4..66.4; govde agzinin altinda hapis
 difference(){
  union(){
   rotate_extrude($fn=120)polygon([[0,DT],[20.5,DT],[20.5,59],[17.2,62],[17.2,TABLA_UST],[0,TABLA_UST]]);
   translate([0,0,TABLA_UST-.1])cylinder(r=17.2,h=TABLA_DUZ-TABLA_UST+.1,$fn=120);   // flex boyun buna oturur
  }
  translate([0,0,DT-1])cylinder(r=10.4,h=1+E+SG_KULE+1.2-DT,$fn=72);    // disli kulesi; tavan kopru olarak basilir, sarkma payi
  translate([0,0,DT-1])boynuz_yuvasi(E+14-DT+1);
  translate([0,0,DT])cylinder(d=5.4,h=E+14.9-DT);
  // durdurucu olugu: M2 vida ucu icinde +-PAN_DUR gezer
  for(i=[-6:5])hull()for(k=[i,i+1])let(a=DUR_A+PAN_DUR*k/6)
    translate([DUR_R*cos(a),DUR_R*sin(a),DT-1])cylinder(d=2.7,h=4.6,$fn=24);
  translate([0,0,DT-1])yay(10.8,18.6,218,276,5.4);      // kablo: altta genis
  translate([0,0,DT-1])yay(10.0,15.5,218,276,20);       //        ustte
  translate([DX0+.05,-9.2,TABLA_UST-1.5])cube([DX1-DX0+.3,15.4,9]);   // direk ayagi
  for(y=[-6.4,3.4])translate([8.8,y,0]){cylinder(d=M2_GECIS,h=80);cylinder(d=M2_BAS,h=60);}
 }
}
// Bombeli boyun: siyah flex (TPU). Tabla ve direkle birlikte doner, basa degmez; servoya yuk bindirmez.
function boyun_z(r)=BOYUN_ALT+.6+(BOYUN_TEPE-(WIDE_TILT?1.8:0)-BOYUN_ALT-.6)*pow(max(0,1-pow(r/BOYUN_R,2)),.72);
module boyun_flex(){
 rs=concat([for(r=[1:1:18])r],[for(i=[0:9])18.8+(BOYUN_R-18.8)*sin(i*10)]);
 difference(){
  rotate_extrude($fn=120)polygon(concat([[0,BOYUN_ALT],[0,BOYUN_TEPE-(WIDE_TILT?1.8:0)]],[for(r=rs)[r,boyun_z(r)]],[[BOYUN_R,BOYUN_ALT]]));
  // Diregin ayagi flexi asagida tutar; vida veya yapistirici gerekmez.
  translate([DX0-.15,0,0])rotate([90,0,90])linear_extrude(height=DX1-DX0+.3)polygon([[-9.15,60],[6.15,60],[6.15,67.75],[-.2,68.95],[-.2,90],[-9.15,90]]);
  hull(){translate([-7.4,-9.6,60])cylinder(r=4,h=30);translate([1.5,-9.6,60])cylinder(r=4,h=30);}  // 12 tel
  rotate([0,0,250])translate([11,0,60])rotate([0,0,28])cube([20,.2,30]);  // arkada egik kesik: direk ve teller sokulmeden takilir
 }
}
module klips(){                                         // kart kenari tutucu
 difference(){
  hull()for(x=[-2,4])translate([x,0,0])cylinder(d=5.2,h=1.8);
  hull()for(x=[-2,0])translate([x,0,-.2])cylinder(d=M2_GECIS,h=2.2);
 }
}
module vida_govde(){                                    // referans vidalar (sabit taraf)
 ayaklar(){translate([0,0,-.2])m2(20);translate([0,0,DT-2.3])mirror([0,0,1])m2(10);}
 for(s=[-1,1])translate([s*35.3,-4,17])rotate([-90,0,0])m2(8);
}
module pan_durdurucu(){translate([DUR_R*cos(DUR_A),DUR_R*sin(DUR_A),E])m2(10);}
module vida_tabla(){for(y=[-6.4,3.4])translate([8.8,y,60])m2(8);}
module kartlar(){                                       // referans zarflar: C3, MAX98357A, guc karti, hoparlor
 translate([-9,-29.5,16.3])cube([18,22.5,1.2]);translate([-8,-26,17.4])cube([16,18,2.2]);translate([-4.5,-30.5,17.4])cube([9,8,3.3]);
 translate([-9.5,-2.5,16.3])cube([19,19.5,1.6]);translate([-6,8,17.8])cube([12,8.5,10]);
 translate([23.2,-12.2,15.1])cube([1.6,24.4,30]);translate([13.2,-9,17])cube([10.1,18,24]);translate([24.7,-9,17])cube([3,18,24]);
 translate([-15,-10,2.0])cube([30,20,8.4]);
}
if(part=="on")yari(true);
else if(part=="arka")yari(false);
else if(part=="taban")taban();
else if(part=="taban_titresim")union(){
  taban();
  // Hoparlor ve vida yuvalarinin disinda, altta simetrik. Kablo cikislari arkaya bakar.
  for(x=[-22.4,22.4])translate([x,0,2.1])coin_yuva();
}
else if(part=="sasi")sasi();
else if(part=="servo_tablasi")servo_tablasi();
else if(part=="donen_tabla")donen_tabla();
else if(part=="boyun_flex")boyun_flex();
else if(part=="klips")klips();
else if(part=="vida_govde")vida_govde();
else if(part=="pan_durdurucu")pan_durdurucu();
else if(part=="vida_tabla")vida_tabla();
else if(part=="kartlar")kartlar();
else if(part=="miknatis")govde_yuvalari()mik_ref();
else if(part=="dis")dis();
else if(part=="pan_servo_govde")translate([0,0,E])sg90(false);
else if(part=="pan_boynuz")translate([0,0,E])sg90_boynuz();

// MINO v0.5 deneme kuponlari: buyuk parcalari basmadan once servo, boynuz ve vida olculerini dene.
// part = servo | boynuz | vida
include <olculer.scad>
part="servo"; $fn=48;
module kutu(w,d,h){linear_extrude(height=h)offset(r=2)square([w-4,d-4],center=true);}
module servo(){   // servo_tablasi ile ayni yuva; tabla yuzu asagida (servo ustten girer)
 difference(){
  translate([0,SG_ORTA,0])kutu(22,40,DT-E);
  translate([-SG_W/2-BOYUT_BOSLUK,-SG_YAKIN-BOYUT_BOSLUK,DT-E-SG_UST-.4])cube([SG_W+2*BOYUT_BOSLUK,SG_L+2*BOYUT_BOSLUK,9]);
  translate([0,0,-1])cylinder(d=12.8,h=9);
  hull(){translate([0,0,-1])cylinder(d=6.6,h=9);translate([0,6.6,-1])cylinder(d=6.6,h=9);}
  for(s=[-1,1])hull()for(u=[-.4,.4])translate([0,SG_ORTA+s*SG_DELIK/2+u,1])cylinder(d=M2_PILOT,h=9,$fn=24);
 }
}
module boynuz(){  // donen_tabla ve tilt_diregi ile ayni yuva; yanindakiler 0,2 mm dar ve genis
 difference(){
  translate([0,5.4,0])kutu(46,27,5);
  for(i=[-1:1])translate([i*14.5,0,1.2])boynuz_yuvasi(9,i*.2);
  for(i=[-1:1])translate([i*14.5,0,-1])cylinder(d=3,h=9);
  for(i=[-1:1],k=[0:i+1])translate([i*14.5-2+2*k,17.2,4.4])cylinder(d=1,h=2,$fn=16);   // 1 nokta dar, 2 asil, 3 genis
 }
}
module vida(){    // sol: M2 pilot 1,6-1,7-1,8  orta: gecis 2,2-2,4-2,6  sag: plaket olugu 1,7-1,9-2,1
 difference(){
  kutu(52,14,8);
  for(i=[0:2])translate([-22+6*i,0,-1])cylinder(d=1.6+.1*i,h=11,$fn=24);
  for(i=[0:2])translate([-4+6*i,0,-1])cylinder(d=2.2+.2*i,h=11,$fn=24);
  for(i=[0:2])translate([14.5+4.2*i,-4,4])cube([1.7+.2*i,8,10],center=true);
  translate([-22,5,7.4])cylinder(d=1.2,h=2,$fn=16);                                       // kucuk uc isareti
 }
}
if(part=="servo")servo();
else if(part=="boynuz")boynuz();
else vida();

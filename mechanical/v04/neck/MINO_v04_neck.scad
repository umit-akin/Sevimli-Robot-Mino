// Original MINO v0.4 mechanical demonstration. All dimensions mm.
// Coordinates X left/right, +Y front, Z up. Proof-of-fit, NOT qualified motion hardware.
// part = assembly | body | body_front | body_rear | floor | collar | base_rim | tray | servo_deck | bearing_bridge | carrier |
//        dock_male | dock_female | dock_latch | gear_test | mesh_fixture | coupon
include <organic_loft.scad>
part="assembly"; $fn=48;
BW=76; BD=66; BH=66; WALL=1.8; FIT=1.0; GAP=.6;
A=25.5; PZ=53; M=0.8; ZT=16; R=M*ZT/2; FACE=2.2; PA=20; BACKLASH=0.20;
SHAFT=3; HEAD_Z=98; // head bottom 72; nominal shell gap 6 mm
// Gear geometry uses an approximate scaled spur involute. A real bevel generation/mesh
// analysis, machined gear set or physical contact-pattern test is REQUIRED.
function inv(rb,r)=let(t=sqrt(max(0,pow(r/rb,2)-1)))t*180/PI-atan(t);
function halfangle(r)=90/ZT-BACKLASH/(2*R)*180/PI+inv(R*cos(PA),R)-inv(R*cos(PA),max(r,R*cos(PA)));
function polar(r,a)=[r*cos(a),r*sin(a)];
ROOT=R-1.25*M; TIP=R+M; BASE=R*cos(PA);
function radii()=concat([ROOT],[for(i=[0:5])BASE+(TIP-BASE)*i/5]);
function gear_profile()=[for(k=[0:ZT-1])each
  concat([for(r=radii())polar(r,k*360/ZT-halfangle(r))],
         [for(i=[len(radii())-1:-1:0])let(r=radii()[i])polar(r,k*360/ZT+halfangle(r))])];
module bevel(){
 small=(R-FACE)/R;
 difference(){
  union(){
   translate([0,0,R-FACE])linear_extrude(height=FACE,scale=1/small,convexity=8)scale([small,small])polygon(gear_profile());
   translate([0,0,R-.15])cylinder(d=6.9,h=3.1);
  }
  translate([0,0,0])cylinder(d=3.15,h=R+4);
 }
}
// 7 equal gears: 3 core, 2 independent 90deg transfers on each side.
module gears(){
 for(s=[-1,1]){
  translate([0,0,PZ])rotate([0,s*90,0])color("#e4bf6b")bevel();
  translate([s*A,0,PZ])rotate([0,-s*90,0])color("#e4bf6b")bevel();
  translate([s*A,0,PZ])rotate([180,0,180/ZT])color("#e4bf6b")bevel();
 }
 translate([0,0,PZ])rotate([0,0,180/ZT])color("#5dacc0")bevel();
}
module rr(w,d,r,h,z=0){translate([0,0,z])linear_extrude(height=h)offset(r=r)square([w-2*r,d-2*r],center=true);}
sections=[[0,64,54],[2,70,59],[7,75,64],[17,76,66],[29,75,65],[40,73.5,62],[49,72,60],[55,72,56],[59,69,51],[63,52,43],[66,39,38]];
module skin(inner=0){
 p=[for(a=sections)[a[0],a[1]-2*inner,a[2]-2*inner]];
 oval_loft(p,2.65,3,72);
}
module slot(l,w,h){hull()for(u=[-l/2,l/2])translate([u,0,0])cylinder(d=w,h=h,center=true);}
module body(){
 difference(){
  union(){
    difference(){skin();translate([0,0,-.1])skin(WALL);}
    // Floor/tray pillars outside LiPo envelope with radial ribs; clip to organic contour.
    intersection(){skin();union(){
      for(s=[-1,1],v=[-15.5,15.5]){
        translate([s*25.5,v,2.2])cylinder(d=5.8,h=9.3);
        translate([s*30,v,6.85])cube([10,4,9.3],center=true);
      }
    }}
  }
  // Open underside/top for removable floor, deck and neck cartridge.
  for(s=[-1,1],v=[-15.5,15.5])translate([s*25.5,v,1])cylinder(d=1.7,h=11);
  oval_plate(63.2,53.2,2.3,-.1,2.65); // removable floor shoulder
  translate([0,0,58])cylinder(d=38,h=12);
  // Lower front charge indication 24 x 4 PMMA + 1 mm/side; separate retaining bezel required.
  translate([0,31,7])rotate([90,0,0])slot(20,4+2*FIT,16);
  // Rear service aperture nominal, not actual connector position.
  translate([0,-30,17.5])rotate([90,0,0])slot(6.2,4.8,14);
 }
}
// Serviceable alternative to the monolithic reference. M2 x 8 candidate,
// measured head OD < 4.4 mandatory. The floor also ties both halves together.
module half_body(front=true){
 difference(){
  intersection(){
   union(){
    body();
    for(s=[-1,1])
     translate([s*35.3,0,17])rotate([90,0,0])cylinder(d=4.4,h=11,center=true);
   }
   translate([0,front?30:-30,34])cube([90,60,72],center=true);
  }
  for(s=[-1,1]){
   translate([s*35.3,0,17])rotate([90,0,0])cylinder(d=front?1.7:2.4,h=12,center=true);
   if(!front)translate([s*35.3,-4,17])rotate([90,0,0])cylinder(d=4.4,h=32);
  }
 }
}
module floor(){
 difference(){
  oval_plate(61.2,51.2,2.2,0,2.65);
  for(x=[-25.5,25.5],y=[-15.5,15.5])translate([x,y,-1])cylinder(d=2.4,h=6);
 }
}
module collar(){
 // Flexible TPU cosmetic bellows; not a load path or verified fatigue design.
 rotate_extrude($fn=96)polygon([[19,0],[18.5,1],[16.5,3],[15.2,5],[15.5,7],[17,8],[15.6,8],[14.1,7],[13.8,5],[15.1,3],[17.1,1],[17.6,0]]);
}
module base_rim(){
 difference(){
  oval_plate(64,54,2.2,0,2.65);
  for(x=[-25.5,25.5],y=[-15.5,15.5])translate([x,y,-1])cylinder(d=4.8,h=5);
 }
}
module tray(){
 difference(){
  oval_plate(66,55,1.8);
  for(x=[-29,29])translate([x,0,-1])cube([5,30,5],center=true);
  for(x=[-25.5,25.5],y=[-15.5,15.5])translate([x,y,-1])cylinder(d=2.4,h=6);
 }
}
module servo_deck(){
 // Servo case/ear positions are estimates. Adjustable loose slots, drill real ears later.
 difference(){
  oval_plate(67,53,2.5);
  for(s=[-1,1]){translate([s*A,0,-1])rr(16,28,1.4,5);translate([s*36,0,1])cube([9,28,6],center=true);}
  translate([0,0,-1])rr(25,32,4,5);
  translate([0,-23,-1])rr(14,8,1,5); // vibration motor envelope
  for(s=[-1,1],y=[-16.7,16.7])translate([s*A,y,1])rotate([0,0,90])slot(1,2.4,6);
 }
}
module ringX(x,z,d=11, bore=7.25, thick=3.5){
 translate([x,0,z])rotate([0,90,0])difference(){
  cylinder(d=d,h=thick,center=true);
  cylinder(d=bore,h=thick+2,center=true);
 }
}
module bearing_bridge(){
 // Two fixed bearings per input, outer support swept against transfer gear in bench test.
 // 3 x 7 x 3 bearings, nominal slip fit 7.25; retain mechanically, not solely friction.
 difference(){
  union(){
   for(s=[-1,1],xx=[14.2,31.1]){
     ringX(s*xx,0,9.5,7.25,3.0);
     if(xx<A)translate([s*xx,0,-5.4])cube([2.8,9,4.5],center=true);
     else{
      // Route the outer support behind the full swept tooth envelope.
      translate([s*xx,-6.2,0])cube([2.8,5.8,3],center=true);
      translate([s*xx,-8,-3])cube([3,2.6,8],center=true);
     }
   }
   for(s=[-1,1])
     // rear beams brace rings; keep drive shaft/gear teeth open at y=0
     translate([s*22.65,-10.5,-6.5])cube([19.9,4.6,3],center=true);
   for(s=[-1,1],xx=[14.2,31.1])
     if(xx<A)translate([s*xx,-5.4,-6.5])cube([3,11.2,3],center=true);
  }
  for(s=[-1,1],xx=[14.2,31.1])translate([s*xx,-10.5,-9])cylinder(d=2.4,h=6);
  // Open all bearing seats AFTER adding braces. Relieve the outer post at each gear.
  for(s=[-1,1]){
   for(xx=[14.2,31.1])translate([s*xx,0,0])rotate([0,90,0])cylinder(d=7.25,h=4,center=true);
   translate([s*A,0,-R-GAP])cylinder(r=TIP+GAP,h=FACE+2*GAP);
  }
 }
}
module carrier(){
 // Rotating pitch carrier: independently supported on 3mm side shafts via 7mm bearings.
 // Side gear hubs end at +/-9.3; carrier bearings centered +/-10.9. Fit/stack lengths TBD.
 difference(){
  union(){
  for(s=[-1,1]){
    ringX(s*10.9,0,10.3,7.25,2.8);
    translate([s*10.9,-7.8,4.5])cube([2.8,3.2,13],center=true);
    translate([s*10.9,-4.6,0])cube([2.6,9,3.8],center=true);
  }
  // Bridge behind gear; output bearing at +11.3.
  translate([0,-7.8,11.3])cube([25,3.2,3.5],center=true);
  translate([0,-4,11.3])cube([10.3,8.3,3.3],center=true);
  translate([0,0,11.3])difference(){cylinder(d=10.5,h=3.5,center=true);cylinder(d=7.25,h=5,center=true);}
  }
  for(s=[-1,1])translate([s*10.9,0,0])rotate([0,90,0])cylinder(d=7.25,h=4,center=true);
  translate([0,0,11.3])cylinder(d=7.25,h=5,center=true);
 }
}
// Actual load path: 3mm steel output shaft + commercial retaining collar, not latch.
// Female shoe goes inside head; male key transfers torque and a replaceable latch retains axial load.
module dock_male(){
 difference(){
  union(){cylinder(d=13,h=3.1);translate([0,0,4.5])cube([12,8,3],center=true);}
  translate([0,0,-1])cylinder(d=3.2,h=10);
  // M2 cross-hole for shaft collar fastening; actual nut/shaft flat must be fitted.
  translate([0,0,1.5])rotate([90,0,0])cylinder(d=2.4,h=16,center=true);
  // transverse retaining groove for latch tongue (NOT torque bearing)
  translate([0,-4,4.55])cube([9.2,2,1.8],center=true);
 }
}
module dock_female(){
 // Shoulder sits on the two head bosses at z=74.6. Rear tongue is a separate coupon.
 difference(){
  rr(25,15,3.8,4.8);
  translate([0,0,1.9])cube([12+2*FIT,8+2*FIT,4],center=true);
  // External wire relief on the forward edge, separate from both M2 holes.
  translate([0,7.7,-1])cylinder(d=4,h=8);
  for(s=[-1,1])translate([s*10,0,-1])cylinder(d=2.4,h=7);
  translate([0,-6.2,1.45])cube([9.2,4,1.8],center=true);
 }
}
module dock_latch(){
 // Replaceable flex tab coupon; material fatigue NOT qualified.
 difference(){
  union(){cube([10,2.5,12],center=true);translate([0,3.25,-4.5])cube([8,4.5,.6],center=true);}
  translate([0,0,3])rotate([90,0,0])cylinder(d=2.4,h=5,center=true);
 }
}
module mesh_fixture(){
 // Bench proof of 90 degree apex, no servo or head; fits two 3mm smooth shafts.
 difference(){
  union(){
   translate([0,0,-13.5])cube([32,26,3],center=true);
   translate([13.5,0,0])cube([4,14,24],center=true);
   translate([0,0,-9.5])cube([13,14,5],center=true);
  }
  translate([13.5,0,0])rotate([0,90,0])cylinder(d=3.2,h=10,center=true);
  translate([0,0,-10])cylinder(d=3.2,h=13,center=true);
 }
}
module coupon(){
 difference(){
  cube([58,23,4],center=true);
  for(i=[0:4])translate([-23+10*i,-5,0])cylinder(d=[1.7,2.4,3.15,7.25,7.5][i],h=6,center=true);
  translate([16,5,0])cube([13.2,9.2,6],center=true);
  translate([-4,5,0])cube([14,10,6],center=true);
 }
 translate([38,0,0])cube([12,8,4],center=true);
}
module box_at(c,d,col){color(col,.7)translate(c)cube(d,center=true);}
module envelopes(){
 box_at([0,0,6.85],[42,37,8],"#ccb063");
 box_at([0,-19,17.5],[25,21,7],"#368b6e");
 box_at([0,9,17.5],[20,19,7],"#4073a5");
 box_at([0,0,26],[18,30,7],"#437eac");
 box_at([0,0,37],[18,35,9],"#3b6885");
 box_at([0,23,25.5],[15,10,7],"#576577");
 box_at([0,-23,26],[18,10,9],"#66707c");
 for(s=[-1,1])box_at([s*A,0,28],[14,26,29],"#3679b0");
 box_at([0,-23,42],[12,6,12],"#737a80");
}
module printhead(){
 // Import validated earlier shell as visual envelope. Local head Y -> global Z.
 translate([0,0,HEAD_Z])rotate([90,0,0]){
  color("#eeeee7",.65)import("../head/STL/Bas_on_prototip_MIKROFON.stl");
  color("#eeeee7",.65)import("../head/STL/Bas_arka_YAN_IZGARA_PROTOTIP.stl");
  color("#14212a")import("../head/STL/Pleksi_3mm_Formlu_REFERANS.stl");
 }
}
module assembly(){
 color("#e6e9e5",.22)body();color("#5aa9a1")translate([0,0,-2.2])base_rim();color("#dde2df")floor();color("#21292f")translate([0,0,65])collar();color("#a6b7af")translate([0,0,11.5])tray();
 color("#abb4be")translate([0,0,41.5])servo_deck();
 envelopes();gears();
 color("#79818a")translate([0,0,PZ])bearing_bridge();
 color("#455863")translate([0,0,PZ])carrier();
 color("#cebaa3")translate([0,0,66.7])dock_male();
 color("#8697a3")translate([0,0,69.8])dock_female();
 printhead();
}
if(part=="body")body();
else if(part=="body_front")half_body(true);
else if(part=="body_rear")half_body(false);
else if(part=="floor")floor();
else if(part=="collar")collar();
else if(part=="base_rim")base_rim();
else if(part=="tray")tray();
else if(part=="servo_deck")servo_deck();
else if(part=="bearing_bridge")bearing_bridge();
else if(part=="carrier")carrier();
else if(part=="dock_male")dock_male();
else if(part=="dock_female")dock_female();
else if(part=="dock_latch")dock_latch();
else if(part=="gear_test")translate([0,0,-(R-FACE)])bevel();
else if(part=="mesh_fixture")mesh_fixture();
else if(part=="coupon")coupon();
else assembly();

// MINO v0.4.1 manual bench fixture + fit gauges. mm.
// TEST ONLY: outside robot; no head or energized servo, no load claim.
// X left/right, Y front (+), Z up. Reuses revised v0.4.1 gear/bridge positions.
part="assembly"; // stand | rail | bridge_fixture | servo_gauge | cable_gauge | bearing_gauge | assembly
$fn=72;
ax=22.65;
module rr(w,d,r,h,z=0){
 translate([0,0,z])linear_extrude(height=h)offset(r=r)square([w-2*r,d-2*r],center=true);
}
module slot(d,l,h){
 hull()for(v=[-l/2,l/2])translate([0,v,0])cylinder(d=d,h=h,center=true);
}
module stand(){
 difference(){
  union(){
    translate([0,-10,0])rr(86,64,4,5);
    for(s=[-1,1]) {
      translate([s*ax,-23,23])cube([24,10,36],center=true);
      // Gussets brace rear of posts; no part of a moving gear path.
      hull(){
        translate([s*ax,-31,5])cube([12,4,2],center=true);
        translate([s*ax,-26,33])cube([12,3,3],center=true);
      }
    }
  }
  // 4 base bolt holes for fastening test stand to workbench via removable fixture.
  for(x=[-36,36],y=[-34,14])translate([x,y,-1])cylinder(d=4.5,h=7);
  // Independent M2 pilots to attach each removable support rail; do not drill into electronics.
  for(s=[-1,1],u=[-6,6])translate([s*ax+u,-23,32])cylinder(d=1.7,h=10);
 }
}
module rail(){
 // 2 copies. Placed at X=±22.65,Y=-18.25,Z=41.
 // 4mm bridge support: bridge fixture holes at y=+3.25 relative;
 // rear stand-hole line at y=-4.75. M2 clearance and access from below before gears.
 difference(){
  rr(24,21.5,1.5,4);
  for(x=[-8.45,8.45])translate([x,3.25,-1])cylinder(d=2.4,h=6);
  for(x=[-6,6])translate([x,-4.75,-1])cylinder(d=2.4,h=6);
 }
}
module bridge_fixture(){
 // Bench-only adaptation of current bridge: wider rear mounting feet preserve axis geometry.
 // Original rear driver access overlaps braces; relocate bench bolt axes to Y=-15.
 // Not intended to fit the production shell. Two mirrored solids.
 difference(){
   union(){
     import("../STL/bearing_bridge.stl");
     for(s=[-1,1])translate([s*ax,-14.55,-6.5])cube([22,6.1,3],center=true);
   }
   for(s=[-1,1],xx=[14.2,31.1])translate([s*xx,-15,-10])cylinder(d=2.4,h=8);
 }
}
module servo_gauge(){
 // Coupon for physical SG90 case + ear-hole pitch. Not a load-bearing motor holder.
 difference(){
  rr(40,46,3,3);
  translate([0,0,-1])rr(16,28,1.4,5);
  for(y=[-16.7,16.7])translate([0,y,1.5])slot(2.4,1,6);
  // notch identifies reference front edge (+Y)
  translate([15,23,1.5])cube([3,3,5],center=true);
 }
}
module cable_gauge(){
 // Try actual complete insulated cable bundle, no forcing. Left to right Ø4..7.
 difference(){
   rr(82,18,2,3);
   for(i=[0:6]){
     x=-33+11*i;d=4+i*.5;
     translate([x,1.4,-1])cylinder(d=d,h=5);
     translate([x,-5.4,2.55])linear_extrude(.6)
       text(str(d),size=2.9,halign="center",valign="center",font="DejaVu Sans:style=Bold");
   }
 }
}
module bearing_gauge(){
 // Real 3mm shaft/7mm bearing should be compared with physical coupon, not squeezed.
 sizes=[3.0,3.15,3.2,3.3,7,7.15,7.25,7.35,7.5];
 difference(){
   rr(83,22,2,3);
   for(i=[0:8]){
      x=-36+9*i;d=sizes[i];
      translate([x,1.5,-1])cylinder(d=d,h=5);
      translate([x,-6,2.55])linear_extrude(.6)
       text(str(d),size=2.3,halign="center",valign="center",font="DejaVu Sans:style=Bold");
   }
 }
}
module gears(){
 for(s=[-1,1]){
   translate([0,0,53])rotate([0,s*90,0])color("#dfb967")translate([0,0,4.2])import("../STL/gear_test.stl");
   translate([s*25.5,0,53])rotate([0,-s*90,0])color("#dfb967")translate([0,0,4.2])import("../STL/gear_test.stl");
   translate([s*25.5,0,53])rotate([180,0,11.25])color("#dfb967")translate([0,0,4.2])import("../STL/gear_test.stl");
 }
 translate([0,0,53])rotate([0,0,11.25])color("#78b5b5")translate([0,0,4.2])import("../STL/gear_test.stl");
}
module assembly(){
 color("#dbe8e3")stand();
 for(s=[-1,1])translate([s*ax,-18.25,41])color("#8fafbb")rail();
 color("#687d8c")translate([0,0,53])bridge_fixture();
 color("#879db5")translate([0,0,53])import("../STL/carrier.stl");
 gears();
}
if(part=="stand")stand();
else if(part=="rail")rail();
else if(part=="bridge_fixture")bridge_fixture();
else if(part=="servo_gauge")servo_gauge();
else if(part=="cable_gauge")cable_gauge();
else if(part=="bearing_gauge")bearing_gauge();
else assembly();

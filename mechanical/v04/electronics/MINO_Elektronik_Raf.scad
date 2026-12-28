// MINO v0.4.1 electronics accessory. Replaces tray.stl ONLY. mm.
// Printer tolerances are nominal; measure bare PCBs and cable before fitting.
include <../neck/organic_loft.scad>
part="tray"; $fn=64;
module board_mounts(){
 // C3: rear; MAX: front. M2 blind pilot in raised insulating boss.
 for(x=[-15.5,15.5],y=[-22,-6,12])
  translate([x,y,1.8]) cylinder(d=4.6,h=3.5);
}
module wire_anchors(){
 // Raised bridge for soft lacing; nothing passes under the battery-side plane.
 for(x=[-14.5,14.5])
  translate([x,22,1.6])difference(){
   hull()for(y=[-2,2])translate([0,y,0])cylinder(d=4,h=3.4);
   translate([0,0,1.5])cube([5,2.4,1.9],center=true);
  }
}
module tray(){
 difference(){
  union(){oval_plate(66,55,1.8,0,2.65);board_mounts();wire_anchors();}
  for(x=[-29,29])translate([x,0,-1])cube([5,30,5],center=true);
  for(x=[-25.5,25.5],y=[-15.5,15.5])translate([x,y,-1])cylinder(d=2.4,h=6);
  for(x=[-15.5,15.5],y=[-22,-6,12])translate([x,y,2.1])cylinder(d=1.7,h=3.5);
 }
}
// Slotted retaining tab. A measured insulating shim under lip sets PCB height.
// NOT a universal clamp; only bare PCB edge, never parts, solder, antenna or USB.
module clip(){
 difference(){
  hull()for(x=[-2,4])translate([x,0,0])cylinder(d=5.2,h=1.8);
  hull()for(x=[-2,0])translate([x,0,-.2])cylinder(d=2.4,h=2.2);
 }
}
// Drill-to-fit unassigned power-card coupon. No final position asserted.
module coupon(){
 difference(){
  hull()for(x=[-9,9],y=[-13,13])translate([x,y,0])cylinder(d=4,h=1.6);
  for(x=[-9,9],y=[-9,0,9])translate([x,y,-1])cylinder(d=2.4,h=4);
 }
}
// Two mirrored isolated rack sides for the nominal shifted power stack.
// Mount origin [±15.5, 0, 16.8]; stainless/metal hardware only outside PCB edges.
// Actual PCB/terminal heights, screw lengths, heat and RF still require measurement.
module riser(){
 difference(){
  union(){
   translate([-2.3,-11,0])cube([4.6,8,2]);
   translate([-1.5,-10,0])cube([3,3,15.7]);
   translate([-7,-13,5.2])cube([8.8,25,1.4]);
   translate([-7,-23,14.3])cube([8.8,30,1.4]);
  }
  translate([0,-6,-.2])cylinder(d=2.4,h=2.4);
  translate([0,-6,2])cylinder(d=4.4,h=15);
  // Strap slots for actual bare PCB edge, no strap across inductors or antennas.
  for(p=[[-4,-11,5],[-4,10,5],[-4,-21,14],[-4,5,14]])
   translate(p)cube([2,2,3],center=false);
 }
}
if(part=="riser_R")riser();
else if(part=="riser_L")mirror([1,0,0])riser();
else if(part=="tray")tray();
else if(part=="clip")clip();
else if(part=="coupon")coupon();

// MINO original head design, preliminary; mm. X width, Y vertical, Z rearward.
// Head only; no validated differential mount. CAD profile for 2.8-3 mm PMMA.
include <../../neck/organic_loft.scad>
part="assembly"; // front | rear | rear_vent | carrier_L | carrier_R | mold_master | mold_gauge | visor | assembly | cutaway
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
    intersection(){union(){
      shell();ledge();
      cap_posts(-3.5,7.5);
      // Bottom M2 bosses for separate keyed dock shoe. Pilot through lower shell, hidden.
      for(s=[-1,1])translate([s*10,-23,0])rotate([90,0,0])cylinder(d=5.8,h=7.5,center=true);
      // Flat underside for the keyed shoe, tied to the front half only.
      translate([0,-22.35,-3.8])cube([31,2.1,15],center=true);
      // Four adjustable-carrier pilot bosses; side rails connect into shell.
      for(s=[-1,1],v=[-13,13]){
        translate([s*20.5,v,-10.4])cylinder(r=2.7,h=4.0);
        translate([s*26.3,v,-8.4]) cube([14.4,5,4],center=true);
      }
    }outer();translate([0,0,-48+seam])cube([120,120,96],center=true);}
    pocket();
    cap_axes()translate([0,0,-2])cylinder(d=1.7,h=8);
    for(s=[-1,1])translate([s*10,-23,0])rotate([90,0,0])cylinder(d=1.7,h=11,center=true);
    // Mic port, centered and facing forward, on rim above visor. Short sealed duct / port alignment to be fitted.
    translate([0,22,-22]) cylinder(d=2,h=14,center=true);
    for(s=[-1,1],v=[-13,13]) translate([s*20.5,v,-10])cylinder(d=1.7,h=5);
    // Neck cable route only, not a load-bearing neck coupling.
    translate([0,-28.4,0])cube([27,10,17],center=true);
    translate([0,-24,-8.7])rotate([90,0,0])cylinder(d=5.5,h=12,center=true);
  }
}
module rear_cap(){
  difference(){
    union(){
      intersection(){shell();translate([0,0,50+seam+face_gap])cube([120,120,100],center=true);}
      cap_posts(4.25,4.0);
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
    translate([0,-28.4,0])cube([27,10,17],center=true);
    // Clear the front posts and their radial ribs for axial assembly.
    for(s=[-1,1],v=[-12.5,12.5])
     translate([s*29.4,v,2.8])cube([12,6.6,2.91],center=true);
    cap_axes(){
     translate([0,0,4])cylinder(d=2.4,h=14);
     translate([0,0,8.25])cylinder(d=4.4,h=20);
    }
    // Clear the front half's boss and reinforcement within the insertion sleeve.
    translate([0,-25,2.5])cube([33,12,5],center=true);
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
      translate([s*19.65,0,0])cube([8.1,38,2],center=true);
      for(v=[-13,13])translate([s*17.9,v,0])cube([9.5,7,2],center=true);
    }
    for(v=[-13,13])translate([s*20.5,v,0])slot(2.4,3.6,5);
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
module assembly(cut=false) {
  color("#e7e7df",cut?.25:1)part_front();
  color("#f2f0e8",cut?.15:1)rear_vent();
  color("#11191e",cut?.25:1)visor();
  color("#16594f",.85)translate([0,0,board_z+board_t/2])cube([board_w,board_h,board_t],center=true);
  color("#48d6d2")translate([0,0,board_z-.05])cube([29.42,14.7,.1],center=true);
  if(cut){
    color("#e8a33d")translate([0,14,board_z+board_t+4.8])cube([16,6,9],center=true);
    color("#e8a33d")translate([0,17.5,9.1])cube([14,3,12],center=true);
    color("#5a7fac")translate([0,13.5,-15])cube([15,12,4],center=true); // mic envelope only, port alignment to be verified
    color("#899aa4")carrier_at(1);
    color("#899aa4")carrier_at(-1);
  }
}
if(part=="front")part_front();
else if(part=="rear")rear_cap();
else if(part=="rear_vent")rear_vent();
else if(part=="carrier_L")translate([19.65,0,1])carrier(-1);
else if(part=="carrier_R")translate([-19.65,0,1])carrier(1);
else if(part=="mold_master")mold_master();
else if(part=="mold_gauge")mold_gauge();
else if(part=="visor")visor();
else if(part=="cutaway")assembly(true);
else assembly(false);

// MINO C3 v0.3 STACK - original parametric proof-of-fit (mm).
// All module envelopes below are estimates, not verified dimensions.
// Change part, press F6, export STL. Never force a LiPo into this prototype.
part="assembly"; // assembly | cutaway | exploded | body | lid | tray1 | tray2 | head_front | head_back | visor_bezel | yoke | horn_disc | tilt_saddle
$fn=48;
BW=60; BD=56; BH=47;
FIT=1.0; // per mating face, where applicable (not thread pilots)
wall=1.8; floor_t=2.0; BR=8;
lid_t=2.5; tray1_z=12.8; tray2_z=26;
tray_t=1.8;
HW=48; HD=40; HH=34; HR=7;
visor_w=35; visor_h=23; screen_w=24; screen_h=13; // measure visible OLED
head_gap=FIT;
pivot_y=2; yoke_z=BH+lid_t+2.5;
pivot_h=26; head_z=yoke_z+pivot_h; // 78 mm axis, 95 mm maximum nominal height
head_inner=HW-2*wall;
servo_x=13+2*FIT; servo_y=24+2*FIT; servo_y_center=6.5;
pan_axis_x=0; pan_axis_y=0;
post_xy=[[25,22.5],[-25,22.5],[25,-22.5],[-25,-22.5]];

// E = [name, center (x,y,z), size (x,y,z), color]; envelopes include carrier thickness
// except the front OLED, an unpowered proof-of-fit cuboid. Ports/wires need extra reserve.
base_E=[
 ["LiPo", [0,-1,6.8],[42,37,8],"#DBB04C"],         // 40 x 35 from mat, +margin; thickness assumed
 ["C3",[ -12.5,4,18.1],[25,21,7],"#23634C"],          // PCB + connector
 ["MAX98357A",[12.5,4,18.1],[20,19,7],"#356B9E"],
 ["MOSFET+passives",[13,-15,18.1],[19,12,7],"#64798B"],
 ["capacitor horizontal",[-12.5,-14.5,19.1],[20,11,9],"#475569"],
 ["charge board",[-18,3,31.3],[18,30,7],"#4C86AE"],
 ["boost board",[18,1.8,32.3],[18,35,9],"#2E6F87"],
 ["pan SG90",[0,6.5,34.4],[13,24,23],"#367AB2"],
 ["speaker",[0,-23.5,35],[20,5,20],"#303945"],
 ["motor coin",[0,21.5,36],[10,5,10],"#7C8795"]
];
head_E=[
 ["OLED PCB",[0,-14.5,head_z],[29.5,5,29.5],"#256980"],
 ["tilt SG90",[7.0,5,head_z],[26,24,13],"#367AB2"],
 ["INMP441",[-13,9,head_z+11],[15,12,4],"#526C7A"],
 ["TTP223",[10,-5,head_z+13],[14,12,3],"#A85F60"]
];
module rb(w,d,h,r){
 r1=min(r,min(w,d)/2-.1);
 hull()for(x=[-1,1],y=[-1,1])translate([x*(w/2-r1),y*(d/2-r1),-h/2])cylinder(h=h,r=r1);
}
module round_slot(x,y,z,w,d,h=10,r=2){translate([x,y,z])rb(w,d,h,r);}
module post(x,y,z,h){
 translate([x,y,z])difference(){cylinder(h=h,d=5.8);translate([0,0,-.1])cylinder(h=h+.2,d=1.7);}
}
// Shelf supports integrated into side walls. The battery area has no screws or clips pushing down.
module shelf_ledges(z){
 for(s=[-1,1])translate([s*(BW/2-wall-1),0,z-.9])cube([3,38,1.8],center=true);
}
module body(){
 difference(){
   intersection(){
    union(){
      translate([0,0,BH/2])difference(){
        rb(BW,BD,BH,BR);
        translate([0,0,floor_t/2+.1])rb(BW-2*wall,BD-2*wall,BH-floor_t+.2,BR-wall);
      }
      shelf_ledges(tray1_z); shelf_ledges(tray2_z);
      for(p=post_xy)post(p[0],p[1],floor_t,BH-floor_t-.5);
    }
    translate([0,0,BH/2])rb(BW,BD,BH,BR);
   }
   // Front speaker vent (center z35) and rear cable/service openings.
   for(x=[-8:4:8])translate([x,-BD/2,35])rotate([90,0,0])rb(1.6,13,8,.7);
   // USB/service windows are approximate; align to actual connector edges.
   round_slot(-12.5,BD/2,18.5,12,8,8,1.5);
   round_slot(-17.5,BD/2,31.5,12,8,7,1.5);
   round_slot(18,BD/2,32.5,12,8,8,1.5);
   // Rear-side vents away from cell; no vents or sharp screws in floor.
   for(s=[-1,1], yy=[-8,-3,2,7])translate([s*BW/2,yy,36])rotate([0,90,0])rb(13,1.5,8,.7);
   // Lower cell lead exit channel at left rear, broad rounded shape.
   round_slot(0,BD/2,7,10,8,5,1.5);
 }
}
module tray_plate(z=0){
 translate([0,0,z+tray_t/2])rb(56.4-2*FIT,49.5,tray_t,6);
}
module tray1(){
 difference(){
   tray_plate();
   for(p=post_xy)translate([p[0],p[1],0])cylinder(h=7,d=5.8+2*FIT,center=true);
   // Cable slots OUTSIDE the padded LiPo footprint; route leads gently.
   for(x=[-25.2,25.2])round_slot(x,0,0,3.3,12,7,1);
   round_slot(0,22,0,8,4,7,1);
 }
 // Low locator bumps, leave boards removable: insulating tape/stand-offs required.
 for(x=[-24,0,23])translate([x,17,tray_t])cube([1.5,4,1.5],center=true);
}
module tray2(){
 difference(){
    tray_plate();
    for(p=post_xy)translate([p[0],p[1],0])cylinder(h=7,d=5.8+2*FIT,center=true);
    round_slot(0,servo_y_center,0,15.1,27,7,2);
    round_slot(0,-22,0,25,11,7,2);
    for(x=[-24.5,24.5])round_slot(x,0,0,4.3,19,7,1.3);
    // wire exit at rear, center away from board outlines
    round_slot(0,22,0,8,6,7,1.5);
 }
}
module lid(){
 difference(){
    union(){
      translate([0,0,lid_t/2])rb(BW,BD,lid_t,BR);
      translate([0,0,-.65])difference(){
        rb(BW-2*wall-2*FIT,BD-2*wall-2*FIT,1.8,BR-wall);
        rb(BW-2*wall-2*FIT-2.4,BD-2*wall-2*FIT-2.4,2.3,BR-wall-1.3);
      }
    }
    // Pan servo mounts directly below this adjustable plate; not a spline fit.
    round_slot(0,servo_y_center,0,servo_x,servo_y,9,1);
    for(y=[servo_y_center-15.6,servo_y_center+15.6])
      round_slot(0,y,0,2.6,4.8,9,1.2);
    // Open slot to guide flex cable, not through horn.
    round_slot(12,-4,0,6,12,9,2);
    for(p=post_xy){translate([p[0],p[1],0])cylinder(d=2.4,h=10,center=true);translate([p[0],p[1],-1.1])cylinder(d=5.8+2*FIT,h=2.5,center=true);}
 }
}
module head_shell(){
 difference(){
   rb(HW,HD,HH,HR);
   rb(HW-2*wall,HD-2*wall,HH-2*wall,HR-wall);
   translate([0,-HD/2,0])rotate([90,0,0])rb(visor_w,visor_h,8,5);
   // Top mic holes; align bottom-port INMP441 after real PCB orientation measured
   for(x=[-15,-12,-9])translate([x,9,HH/2])cylinder(h=8,d=1.5,center=true);
   // Tilt axis: servo horn on right; smooth passive pivot on left.
   translate([HW/2,pivot_y,0])rotate([0,90,0])cylinder(d=9,h=8,center=true);
   translate([-HW/2,pivot_y,0])rotate([0,90,0])cylinder(d=3.3,h=8,center=true);
   round_slot(0,5,-HH/2,10,6,8,2);
   for(s=[-1,1],yy=[-10,10])translate([s*HW/2,yy,-10.5])rotate([0,90,0])cylinder(d=2.4,h=8,center=true);
 }
}
module head_front(){
 intersection(){head_shell();translate([0,-HD/4-.1,0])cube([HW+3,HD/2+.2,HH+3],center=true);}
}
module head_back(){
 intersection(){head_shell();translate([0,HD/4+head_gap/2,0])cube([HW+3,HD/2-head_gap,HH+3],center=true);}
}
module visor_bezel(){
 difference(){
    rb(visor_w+2,visor_h+2,1.8,5.6);
    rb(screen_w,screen_h,4,2);
 }
}
module head_joiner(){
 difference(){translate([0,0,1.5])rb(24,7,3,2);for(x=[-10,10])translate([x,0,0])cylinder(h=8,d=1.7,center=true);}
}
module horn_disc(){
 difference(){cylinder(d=23,h=2.5);translate([0,0,-.5])cylinder(d=3.2,h=4);
   for(x=[-7,7])translate([x,0,-.5])cylinder(d=2.1,h=4);}
}
module yoke(){
 inner=HW+2*FIT; arm=3.5; x=inner/2+arm/2;
 difference(){
   union(){
     translate([0,0,1.4])rb(inner+2*arm,17,2.8,4);
     for(s=[-1,1])hull(){
       translate([s*x,pivot_y,5])cube([arm,11,7],center=true);
       translate([s*x,pivot_y,pivot_h])rotate([0,90,0])cylinder(h=arm,d=10,center=true);
     }
   }
   translate([0,0,0])cylinder(h=8,d=3.2,center=true);
   for(x2=[-7,7])translate([x2,0,0])cylinder(h=8,d=2.1,center=true);
   translate([12,-4,0])rb(6,7,8,1.5);
   for(s=[-1,1])translate([s*x,pivot_y,pivot_h])rotate([0,90,0])cylinder(h=10,d=s==1?3.2:3.3,center=true);
 }
}
module tilt_saddle(){
 // Flat mini adapter, to be fitted INSIDE head, tabs may need drill/trim.
 // This holds the servo body to the moving head while its horn anchors to fixed yoke.
 difference(){
   translate([0,0,1.2])rb(33,20,2.4,2);
   translate([0,0,1.2])rb(24+2*FIT,13+2*FIT,6,1);
   for(x=[-14.8,14.8])round_slot(x,0,1,2.6,5,7,1);
 }
}
// Test coupon: 1.6/1.7/1.8 mm M2 pilot, 2.4 mm clearance; 10 mm gauge and 12 mm slot.
module tolerance_coupon(){
 difference(){
  translate([0,0,2])rb(48,20,4,3);
  for(i=[0:3])translate([-17+i*7,-5,2])cylinder(d=[1.6,1.7,1.8,2.4][i],h=6,center=true);
  translate([13,2,2])cube([12,8,6],center=true);
 }
 translate([32,0,2])cube([10,6,4],center=true);
}
module envelope(e){color(e[3],.9)translate(e[1])cube(e[2],center=true);}
module head_at(z=0, show=false){
 translate([0,0,z]){
   color("#eef2f1",show?.25:1)translate([0,0,head_z])head_front();
   color("#eef2f1",show?.25:1)translate([0,0,head_z])head_back();
   color("#111d27")translate([0,-HD/2-.9,head_z])rotate([90,0,0])visor_bezel();
   color("#122b35")translate([0,-HD/2+.1,head_z])rotate([90,0,0])rb(screen_w,screen_h,.5,2);
   for(x=[-6,6])color("#66ded9")translate([x,-HD/2-.2,head_z])rotate([90,0,0])rb(6,9,.6,2);
   if(show)for(e=head_E)envelope(e);
 }
}
module assembly(show=false){
 color("#eef2f1",show?.18:1)body();
 if(show){
    color("#AAC1C4",.55)translate([0,0,tray1_z])tray1();
    color("#AAC1C4",.55)translate([0,0,tray2_z])tray2();
    for(e=base_E)envelope(e);
 }
 color("#2ca7a6",show?.3:1)translate([0,0,BH])lid();
 color("#435163")translate([0,0,BH+lid_t])horn_disc();
 color("#d4e1e0")translate([0,0,yoke_z])yoke();
 head_at(0,show);
}
module exploded(){
 color("#eef2f1",.25)body();
 envelope(base_E[0]);
 color("#AAC1C4")translate([0,0,tray1_z+10])tray1();
 for(i=[1:4])translate([0,0,10])envelope(base_E[i]);
 color("#AAC1C4")translate([0,0,tray2_z+21])tray2();
 for(i=[5:9])translate([0,0,21])envelope(base_E[i]);
 color("#2ca7a6")translate([0,0,BH+32])lid();
 color("#435163")translate([0,0,BH+lid_t+34])horn_disc();
 color("#d4e1e0")translate([0,0,yoke_z+43])yoke();
 head_at(54,true);
}
if(part=="assembly")assembly(false);
else if(part=="cutaway")assembly(true);
else if(part=="exploded")exploded();
else if(part=="body")body();
else if(part=="lid")lid();
else if(part=="tray1")tray1();
else if(part=="tray2")tray2();
else if(part=="head_front")head_front();
else if(part=="head_back")head_back();
else if(part=="visor_bezel")visor_bezel();
else if(part=="yoke")yoke();
else if(part=="horn_disc")horn_disc();
else if(part=="tilt_saddle")tilt_saddle();
else if(part=="head_joiner")head_joiner();
else if(part=="tolerance_coupon")tolerance_coupon();

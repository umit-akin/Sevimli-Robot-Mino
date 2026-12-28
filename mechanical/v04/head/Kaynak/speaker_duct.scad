// Approximate one-speaker Y/acoustic plenum sample. Head local coordinates.
// Replace OD and thickness with measured part; this is NOT qualified acoustics.
speaker_od=20; speaker_thickness=5; FIT=.6; wall=1.4;
$fn=64;
// Outlet aligns nominally with rear shell side grilles at local z~10, y=-6,0,6.
// Speaker faces rear, z+; plenum volume and seal must be measured through dry fit.
module plenum_outer(){hull(){
 translate([0,0,8])cylinder(d=speaker_od+2*FIT+2*wall,h=8);
 for(s=[-1,1])translate([s*23,0,10.7])cube([4,17,6.5],center=true);
}}
module plenum_air(){hull(){
 translate([0,0,9.2])cylinder(d=speaker_od+2*FIT,h=5.6);
 for(s=[-1,1])translate([s*26,0,10.7])cube([8,14.2,3.7],center=true);
}}
difference(){
 union(){plenum_outer();translate([0,0,8-speaker_thickness])cylinder(d=speaker_od+2*FIT+2*wall,h=speaker_thickness+1);}
 plenum_air();
 translate([0,0,8-speaker_thickness-.1])cylinder(d=speaker_od+2*FIT,h=speaker_thickness+2.2);
}

// MINO v0.6 birlesik gorunum. PAN ve TILT degerlerini degistirip F5 ile bak (olcu denetimi: testler/mekanik_denetim.py).
// Sinirlar: yazilim pan +-25, tilt +-10; mekanik durdurucu pan +-30, tilt +-13.
include <olculer.scad>
use <govde.scad>
use <bas.scad>
PAN=15; TILT=-6;            // TILT + : one egilme
SEFFAF=true;                // govde ve bas kabugu yari saydam
PATLAT=0;                   // 0..1 arasi: parcalari ayir
part="hepsi";
module bas_konumu(){translate([0,0,HEAD_Z])rotate([90,0,0])children();}
module egil(a){translate([0,-AZ,HEAD_Z+AY])rotate([-a,0,0])translate([0,AZ,-HEAD_Z-AY])children();}
a=SEFFAF?.25:1; P=PATLAT*60;
color("#e6e9e5",a){translate([0,P,0])yari(true);translate([0,-P,0])yari(false);}
color("#5aa9a1")translate([0,0,-P*.5])taban();
color("#dde2df")sasi();
color("#abb4be")translate([0,0,P*.4])servo_tablasi();
color("#3679b0")translate([0,0,E+P*.2])sg90(false);
translate([0,0,P*.8])rotate([0,0,PAN]){
 color("#3a3f45"){donen_tabla();boyun_flex();}
 color("#3a3f45")bas_konumu()direk();
 translate([0,0,P*.6])egil(TILT)bas_konumu(){
  color("#d98c5f")braket();
  color("#3679b0")tilt_konumu()sg90(false);
  color("#16594f")oled_zarf();
  color("#e7e7df",a)translate([0,0,-P])part_front();
  color("#11191e",.6)translate([0,0,-P*1.4])visor();
  color("#f2f0e8",a)translate([0,0,P])rear_vent();
 }
}

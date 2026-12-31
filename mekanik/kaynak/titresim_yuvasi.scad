// 10 x 3 mm, 3 V coin ERM motor. Iki adet bas; ince yapisma bandi ile tabana sabitle.
// Ayri taban revizyonunda ayni yuva geometrisi kullanilir.
part="yuva";
module coin_yuva(d=10,h=3){
  $fn=64;
  difference(){
    cylinder(d=d+3.6,h=.8+h-.4);
    translate([0,0,.8])cylinder(d=d+.6,h=h+1);
    // Kablo cikisi; alt 0.8 mm tabaka kesilmez.
    translate([-2.2,0,.8])cube([4.4,d+3, h+1]);
  }
}
module coin_zarf(){cylinder(d=10,h=3,$fn=64);}
if(part=="yuva")coin_yuva();

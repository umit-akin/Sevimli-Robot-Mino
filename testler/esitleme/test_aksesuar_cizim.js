/* Requires npm @napi-rs/canvas for visual proof, not used by the shipped APK. */
const assert=require('node:assert/strict'),fs=require('fs'),path=require('path'),{createCanvas}=require('@napi-rs/canvas');
global.Aksesuar=require('../../android/app/src/main/assets/aksesuar.js');
global.window={devicePixelRatio:1};
global.document={createElement:()=>createCanvas(1,1)};
const {Head}=require('../../android/app/src/main/assets/bas.js');
const output=process.argv[2]||'gecici/aksesuar-cizimleri';fs.mkdirSync(output,{recursive:true});
const combos=[['Aksesuarsız',{}],['Kulak',{top:'ears'}],['Anten',{top:'antenna',color:'blue'}],['Şapka',{top:'hat',color:'gold'}],['Kurdele',{bow:true}],['Şapka + kurdele + dino',{top:'hat',bow:true,back:'dino',color:'mint'}],['Sivri arkalık',{back:'spikes',color:'purple'}]];
const board=createCanvas(900,1000),b=board.getContext('2d');b.fillStyle='#102227';b.fillRect(0,0,900,1000);
let n=0;
for(const [label,acc] of combos){
 const c=createCanvas(300,260);c.clientWidth=300;c.clientHeight=260;const head=new Head(c);head.accessories=acc;
 const face=new Uint8Array(1024);const pix=(x,y)=>{face[(y>>3)*128+x]|=1<<(y&7)};
 for(const ex of [40,88])for(let y=20;y<38;y++)for(let x=ex-12;x<ex+12;x++)if(((x-ex)/12)**2+((y-29)/9)**2<1)pix(x,y);
 for(let x=54;x<=74;x++)for(let k=0;k<2;k++)pix(x,48-Math.round((x-64)**2/24)+k);
 head.setScreen(face);head.draw(100,{pan:0,tilt:0,asleep:false,live:true,hold:0});
 const d=c.getContext('2d').getImageData(0,0,300,260).data;
 let minY=260,maxY=-1,minX=300,maxX=-1;
 for(let y=0;y<260;y++)for(let x=0;x<300;x++)if(d[(y*300+x)*4+3]>150){minY=Math.min(minY,y);maxY=Math.max(maxY,y);minX=Math.min(minX,x);maxX=Math.max(maxX,x);}
 assert(minY>1&&maxY<259&&minX>1&&maxX<299,label+' clipped');
 const col=n%3,row=Math.floor(n/3);b.drawImage(c,col*300,row*325+5);b.fillStyle='#e8f5f2';b.font='bold 18px sans-serif';b.textAlign='center';b.fillText(label,col*300+150,row*325+286);
 fs.writeFileSync(path.join(output,n+'.png'),c.toBuffer('image/png'));
 console.log('GECTI '+label+' bounds '+[minX,minY,maxX,maxY].join(','));
 n++;
}
fs.writeFileSync(path.join(output,'Mino-aksesuar-onizleme.png'),board.toBuffer('image/png'));

// Eski/bozuk durum paketi grafik perspektifini negatif hale getirmesin.
const raw=createCanvas(300,260);raw.clientWidth=300;raw.clientHeight=260;const safeHead=new Head(raw);
for(const pose of [{pan:127,tilt:-128},{pan:NaN,tilt:Infinity},{pan:25,tilt:10}]){for(let i=0;i<12;i++)safeHead.draw(100,{...pose,asleep:false,live:true,hold:0});assert(Math.abs(safeHead.pan)<=45&&Math.abs(safeHead.tilt)<=25);assert(Number.isFinite(safeHead.box.x)&&Number.isFinite(safeHead.box.y));}
console.log('GECTI grafik: bozuk veya sinir disi pozda perspektif guvenli');

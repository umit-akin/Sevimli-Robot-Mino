// v0.9.3 app-life tests: wire validation, merge safety, display, gating, original memory stories.
const assert=require('node:assert/strict');
const M=require('../../android/app/src/main/assets/mino.js');
let pass=0;function test(name,fn){fn();pass++;console.log('GECTI '+name);}
const mk=(version=2,opts={})=>{
  const b=Buffer.alloc(version===2?90:78);b[0]=version;Buffer.from('MİNO').copy(b,1);b.set([80,70,30,55,7],21);
  b.writeUInt16LE(opts.wins||0,26);b.writeUInt16LE(opts.rounds||0,28);
  b.writeUInt32LE(opts.interactions||0,30);b.writeUInt32LE(opts.touches||0,34);b.writeUInt32LE(opts.feeds||0,38);b.writeUInt32LE(opts.pets||0,42);b.writeUInt16LE(opts.lessons||0,46);b.writeUInt16LE(opts.confirmed||0,48);b.fill(50,50,58);if(opts.fav!==undefined)b[50+opts.fav]=80;
  if(version===2){b.writeUInt32LE(opts.active||0,78);b[82]=opts.memory||0;b[83]=opts.peak||0;b.writeUInt32LE(opts.day||0,84);b.writeUInt16LE(opts.daily||0,88);}
  return b.toString('base64url');
};
const state=(level,growth)=>({level,growth,mood:7,bond:50,flags:0,activity:0});
test('Sekiz dönem ve 360 günlük hedef',()=>{
 assert.deepEqual(M.AGE_HOURS,[0,60,216,480,840,1200,1800,2160]);assert.equal(M.MAX_ACTIVE,7776000);assert.equal(M.DAILY_LIMIT,21600);
 M.AGE_HOURS.forEach((h,i)=>{assert.equal(M.stageOf(h*3600),i+1);if(i)assert.equal(M.stageOf(h*3600-1),i);});
 assert.equal(M.LEVELS.at(-1),'Ölümsüz Arkadaş');
});
test('V1 eski profil okunur, V2 tam alanlar',()=>{
 assert.equal(M.parseProfileWire(mk(1)).version,1);
 const p=M.parseProfileWire(mk(2,{active:4320000,day:20821,daily:18000,memory:63,peak:100,feeds:12,touches:8,pets:7,wins:3,rounds:4,interactions:111,lessons:5,confirmed:3,fav:2}));
 assert.equal(p.version,2);assert.equal(p.activeSeconds,4320000);assert.equal(p.dailySeconds,18000);assert.equal(p.dayOrdinal,20821);assert.equal(p.name,'MİNO');assert.equal(p.feeds,12);assert.equal(p.peakBond,100);assert.equal(p.memoryFlags,63);assert.equal(p.like[2],80);
});
test('Bozuk V2 yaş, gün, günlük kota, anı ve bağ reddediliyor',()=>{
 for(const bad of [
  {active:7776001}, {memory:64}, {peak:101}, {day:19999},{day:60001},
  {daily:1,active:1,day:0},{daily:21601,active:99999,day:20821},{daily:1,active:0,day:20821}])
  assert(!M.validProfileWire(mk(2,bad)),JSON.stringify(bad));
 const b=Buffer.from(mk(2),'base64url');b[0]=1;assert(!M.validProfileWire(b.toString('base64url')));
});
test('Profil aktarımı yaşamı geriletmez, aynı gün yeniden kota açmaz',()=>{
 const s=mk(2,{active:100000,day:20830,daily:220,peak:80,memory:2,feeds:4});
 const r=mk(2,{active:200000,day:20830,daily:19000,peak:40,memory:1,touches:9});
 const p=M.parseProfileWire(M.mergeProfileGrowth(s,r));assert.equal(p.activeSeconds,200000);assert.equal(p.dayOrdinal,20830);assert.equal(p.dailySeconds,19000);assert.equal(p.memoryFlags,3);assert.equal(p.peakBond,80);assert.equal(p.feeds,4);assert.equal(p.touches,0);
 const newer=M.parseProfileWire(M.mergeProfileGrowth(s,mk(2,{active:210000,day:20831,daily:500})));assert.equal(newer.dayOrdinal,20831);assert.equal(newer.dailySeconds,500);
 assert.equal(M.mergeProfileGrowth(s,mk(1)),s);
});
test('Eski sürüme V2 gönderilemez ve MTU kontrolü var',()=>{
 assert.match(M.canPushProfile(mk(2),mk(1),160),/güncelle/);assert.match(M.canPushProfile(mk(2),mk(2),134),/paket/);assert.equal(M.canPushProfile(mk(2),mk(2),135),'');assert.equal(M.canPushProfile(mk(1),mk(1),119),'');
});
test('Gerçek state paketinden yaşam kodu ve eski uyumluluk',()=>{
 const m=new M.Mirror(); const b=Buffer.alloc(20);b[0]=83;b[15]=3;b[18]=11;b[19]=M.check(b,19);m.feed(b,1);assert.equal(m.state.growth,10);assert.equal(M.lifeView(m.state,null).name,'Ergen');
 b[18]=0;b[15]=3;b[19]=M.check(b,19);m.feed(b,2);assert.equal(m.state.growth,null);const v=M.lifeView(m.state,null);assert(v.legacy);assert.equal(v.name,'Genç');assert.match(v.description,/firmware/);
});
test('Bebek sesleri, eğitim/dans/oyun kilidi ve emniyet kontrolleri',()=>{
 const s=state(1,0);for(const x of ['dance','dance4','teach 8','lesson','quiz','game','g1','act 8'])assert(!M.available(s,x),x);
 for(const x of ['stop','sleep','wake','stroke','feed','t5'])assert(M.available(s,x),x);
 assert(M.available(state(2,3),'lesson'));assert(!M.available(state(5,50),'ai happy'));assert(M.available(state(6,56),'ai happy'));
 for(let j=17;j<=19;j++)assert.match(M.tell({type:M.E.SAY,label:j},'Mino').note,/anlamsız ses/);
 assert.match(M.tell({type:M.E.GROWTH,label:8},'Mino').text,/Ölümsüz Arkadaş/);
});
test('Net gelişim zamanı ve deneyim eşiği açıklanıyor',()=>{
 const p=M.parseProfileWire(mk(2,{active:215999,daily:0}));const v=M.lifeView(state(1,2),p);assert.equal(v.stage,1);assert(v.progress>2);assert.match(v.remaining,/deneyim gerekir/);assert.match(v.remaining,/Besle/);
 const z=M.lifeView(state(8,100),M.parseProfileWire(mk(2,{active:7776000})));assert.equal(z.progress,100);assert.match(z.active,/2160 sa/);
 const d=new Date(2026,11,30,12,0,0);assert.equal(M.localDay(d),Math.floor(Date.UTC(2026,11,30)/86400000));
});
test('Anılar ve kişilik yalnız gerçek sayaç ve tercihleri yansıtır',()=>{
 const p=M.parseProfileWire(mk(2,{active:6500000,memory:63,peak:85,feeds:12,touches:8,pets:7,wins:3,rounds:4,interactions:111,lessons:5,confirmed:3,fav:2}));
 const lines=M.memorySummary(p).join('\n');assert.match(lines,/12 öğün/);assert.match(lines,/8 · okşama: 7/);assert.match(lines,/3\/4/);assert.match(lines,/Disko/);assert.match(lines,/%85/);
 const story=M.memoryStory(p,0);assert.match(story,/Hayalî/);assert.match(story,/12/);assert.notEqual(story,M.memoryStory(p,1));
 const touchOnly=M.memorySummary(M.parseProfileWire(mk(2,{memory:1}))).join('');assert.match(touchOnly,/Dokunma/);assert(!touchOnly.includes('Beslenme'));
 const feedOnly=M.memorySummary(M.parseProfileWire(mk(2,{memory:2}))).join('');assert.match(feedOnly,/Beslenme/);assert(!feedOnly.includes('Dokunma'));
 const mood=M.personality(p,{bond:80},{accuracy:90,lessons:5});assert.match(mood,/bağlı/);assert.match(mood,/derslerde başarılı/);assert.match(mood,/Disko/);assert(M.curiosity(p,{lessons:5},4).includes('oyun'));
});
console.log('GECTI '+pass+'/'+pass+' yaşam ve arayüz test grubu');

test('Yedekten dönüş yaşamı ve deneyim sayaçlarını geriletmez, dosyaları toplayarak yaş üretmez',()=>{
 const local=mk(2,{active:200000,day:20830,daily:19000,peak:40,memory:1,touches:9,lessons:7,rounds:9,wins:5});
 const file=mk(2,{active:100000,day:20830,daily:220,peak:80,memory:2,feeds:4,wins:2,rounds:4,interactions:111});
 const p=M.parseProfileWire(M.restoreProfileWire(file,local));assert.equal(p.activeSeconds,200000);assert.equal(p.dailySeconds,19000);
 assert.equal(p.memoryFlags,3);assert.equal(p.peakBond,80);assert.equal(p.touches,9);assert.equal(p.feeds,4);assert.equal(p.wins,5);assert.equal(p.rounds,9);
 assert.equal(p.lessons,7);assert.equal(p.interactions,111);assert.equal(M.restoreProfileWire(mk(1),local),'');assert.equal(M.restoreProfileWire('invalid',local),'');
 const repeat=M.parseProfileWire(M.restoreProfileWire(file,M.restoreProfileWire(file,local)));assert.deepEqual(repeat,p);
});

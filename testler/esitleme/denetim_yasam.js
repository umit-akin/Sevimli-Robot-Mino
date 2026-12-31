'use strict';
/* Independent lifecycle + real radio protocol format test, using the actual firmware in
   the native simulator. Boundary seeding uses native-only test-age (not in the APK,
   ESP32 firmware, or either radio command set). Real actions advance elapsed seconds. */
const assert = require('assert/strict');
const fs = require('fs');
const { Mino, World, Score, finish } = require('./ortak');
const exe = process.argv[2], which = process.argv[3] || 'hepsi', report = process.argv[4];
const boundaries=[0,60,216,480,840,1200,1800,2160].map(x=>x*3600);
const day=20821, limit=21600;
const E=Mino.E,A=Mino.A;
const checks=[];
function ok(kind,name,value,details='') {
  checks.push({kind,name,ok:!!value,details});
  console.log((value?'GECTI':'KALDI')+' '+kind+': '+name+(details?' ('+details+')':''));
}
async function audit(kind) {
  const w=new World(exe,{kind,mtu:160,lat:[8,25]},{age:0,seed:5234});
  const ck=(name,pass,details='')=>ok(kind,name,pass,details);
  const run=ms=>w.run(ms);
  const cmd=async(c,ms=1000)=>{w.session.command(c,w.now);await run(ms);};
  const fixture=async(age,d=day,daily=0)=>{
    assert.equal((await w.robot.ask('test-age '+age+' '+d+' '+daily))[0],'ok');await run(100);
  };
  const state=()=>w.mirror.state||{};
  const readProfile=async()=>Mino.parseProfileWire((await w.robot.ask('profile'))[0]);
  try{
    await w.boot([]);
    await run(7000);
    ck('Yeni robot Bebek, acilis ve yalniz bekleme yas kazandirmaz',w.truth.age===0&&w.truth.level===1);
    ck('Hat baglandi',await w.connect());
    ck('Bebek durum paketi her iki tarafta',await w.until(()=>w.session.live&&w.mirror.state.level===1&&w.mirror.state.growth===0,2500));
    await run(4000);
    await cmd('t1',3000);
    ck('Takvim gunu yoksa etkilesim bile yas kazandirmaz',w.truth.age===0);
    await cmd('day '+day,1000);
    ck('Kimlik dogrulamali takvim gunu robota ulasti',w.truth.day===day);
    const e0=w.events.length, b0=w.truth.bond;
    await cmd('stroke',3000);
    const ev=w.events.slice(e0).filter(e=>e.type===E.SAY);
    ck('Bebek anlamsiz sesler disinda konusmaz',ev.length>0&&ev.every(e=>e.label>=17&&e.label<=19));
    ck('Etkilesim aktif saniye kazandirir (dizginli)',w.truth.age>0&&w.truth.age<=6,'active='+w.truth.age);
    ck('Sevgi iliskisini guclendirir',w.truth.bond>=b0);
    await cmd('dance5',1500);
    ck('Bebek dansa zorlanamaz',w.truth.activity!==A.DANCE&&state().activity!==A.DANCE);
    await cmd('game',1500);
    ck('Bebek sayi oyununa zorlanamaz',w.truth.game!==3);
    if(kind==='ble'){await cmd('lesson',1500);ck('Bebek resmi derse zorlanamaz',w.truth.activity!==A.LESSON);}
    const ageBefore=w.truth.age;
    await run(8000);
    ck('8 saniye en cok 8 saniye yas kazandirir',w.truth.age-ageBefore<=9);
    await cmd('sleep',1500);const sleepAge=w.truth.age;await run(3000);
    ck('Uyku yas kazandirmaz',w.truth.sleeping===1&&w.truth.age===sleepAge);
    await cmd('wake',3000);
    ck('Guvenli uyandirma her evrede calisir',w.truth.sleeping===0);
    // A new day must not be accepted from a bad PIN (raw carrier path).
    if(kind==='ble')await w.robot.ask('write 000000|day '+(day+1));
    else await w.robot.ask('http 999 /cmd pin=000000&cmd=day%20'+(day+1));
    await run(1500);
    ck('Yanlis PIN takvim/kapasiteyi degistiremez',w.truth.day===day);
    // Daily cap and reconnect for near 6h already accrued. Use actual actions, no fast-forward into the future.
    await fixture(boundaries[1]-10,day,limit-1);
    await cmd('stroke',3500);
    ck('Gunluk 6 saat sinirinda tam durur',w.truth.daily===limit&&w.truth.age===boundaries[1]-9);
    const capped=w.truth.age;
    await cmd('t1',2000);await cmd('day '+day,1000);await cmd('day '+(day-1),1000);await cmd('t1',2000);
    ck('Ayni veya geriye cekilmis gun siniri sifirlamaz',w.truth.age===capped&&w.truth.daily===limit&&w.truth.day===day);
    await w.cut();await run(6000);ck('Yeniden baglanir',await w.connect(false));await run(2000);
    await cmd('day '+day,1000);await cmd('wake',1000);await cmd('t1',2000);
    ck('Yeniden baglanti gunluk siniri sifirlamaz',w.truth.age===capped&&w.truth.daily===limit);
    await cmd('day '+(day+1),1200);
    ck('Sonraki gun yalniz gunluk butceyi acar',w.truth.day===day+1&&w.truth.daily<limit&&w.truth.age>=capped);
    // Verify the baby actually needs its first feeding and human touch (not just time).
    await fixture(boundaries[1]-1,day+1,0);
    await cmd('t1',2600);
    ck('Etkilesim deneyimi olmadan esik asilmiyor (Bebek besleme sart)',w.truth.level===1&&w.truth.age===boundaries[1]-1);
    const first=w.events.length;await cmd('feed',3200);
    ck('Gercek besleme deneyimi gecisi acar (Bebek→Cocuk)',w.truth.level===2&&state().level===2&&w.events.slice(first).filter(e=>e.type===E.GROWTH&&e.label===2).length===1);
    // Another gate: at the child→teen boundary, touch/time cannot substitute for lessons.
    await fixture(boundaries[2]-1,day+1,0);await cmd('t1',2500);
    ck('Cocuk egitim deneyimi olmadan Ergen olamaz',w.truth.level===2&&w.truth.age===boundaries[2]-1);
    // Remaining transport transitions: seed completed education/play/care milestones
    // in the native test fixture, and one second before each agreed boundary.
    // No production age or milestone bypass; an actual action must still advance time.
    assert.equal((await w.robot.ask('test-milestones'))[0],'ok');
    for(let i=2;i<boundaries.length;i++){
      await fixture(boundaries[i]-1,day+1,0);
      const n=w.events.length;await run(180);
      ck('Esik '+i+' oncesi evre '+i,w.truth.level===i&&state().level===i);
      await cmd('t1',2200);
      const matched=await w.until(()=>w.truth.level===i+1&&state().level===i+1,1500);
      ck('Esik '+i+' sonrasi evre '+(i+1)+' her iki tarafta',matched,'active='+w.truth.age);
      ck('Evre degisimi tekil olay olarak geldi',w.events.slice(n).filter(e=>e.type===E.GROWTH&&e.label===i+1).length===1);
      if(i===2){
        await cmd('dance5',2500);
        ck('Ergen evresinde dans acildi',w.truth.activity===A.DANCE||state().activity===A.DANCE);
        await cmd('stop',1500);
      }
    }
    const max=w.truth.age;await cmd('t1',2000);ck('Olumsuz arkadas evresinde yas 2160 saatte doyar',max===boundaries[7]&&w.truth.age===max&&state().growth===100);
    const profile=await readProfile();
    ck('Profil v2 yas ve anilari eksiksiz tasir',profile&&profile.version===2&&profile.activeSeconds===w.truth.age&&profile.dayOrdinal===w.truth.day&&profile.dailySeconds===w.truth.daily&&profile.memoryFlags===w.truth.memories&&profile.peakBond===w.truth.peak);
    if(kind==='ble'){
      const raw=(await w.robot.ask('profile'))[0];
      await run(600);
      const fromGatt=(await w.robot.ask('read profile'))[0];
      ck('BLE GATT 120 karakterlik profil okunur',fromGatt&&fromGatt.startsWith('R ')&&fromGatt.slice(2).length===120&&Mino.validProfileWire(fromGatt.slice(2)));
      await cmd('sync '+raw,1800);
      ck('BLE GATT 132 bayt kimlikli profil aktarimi bozulmaz',(await readProfile()).activeSeconds===boundaries[7]);
      const legacy=Buffer.from(raw,'base64url').subarray(0,78);legacy[0]=1;
      await cmd('sync '+legacy.toString('base64url'),1500);
      ck('Eski 104 karakterlik profil yeni yasi geriye almaz',(await readProfile()).activeSeconds===boundaries[7]);
    }
    ck('Canli paket ayrisma hatasi yok',w.mirror.bad===0);
  } catch(err) {ck('Denetim tamamlandi',false,String(err.stack||err));}
  finally {w.stop();}
}
(async()=>{
  for(const k of ['ble','wifi'])if(which==='hepsi'||which===k)await audit(k);
  const passed=checks.filter(x=>x.ok).length;
  if(report)fs.writeFileSync(report,JSON.stringify({passed,total:checks.length,checks},null,2));
  console.log((passed===checks.length?'GECTI':'KALDI')+' yasam protokolleri '+passed+'/'+checks.length);
  const score=new Score('yasam protokolleri');for(const c of checks)score.add(c.kind,c.ok,c.name);finish(score,99);
})().catch(e=>{console.error(e);process.exitCode=1;});

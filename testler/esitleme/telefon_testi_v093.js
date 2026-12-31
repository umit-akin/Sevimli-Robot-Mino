'use strict';
/* Android test APK üzerinde Wi-Fi HTTP denemesi: kurulu APK, emulator icinden bilgisayardaki sanal robota (gercek robot yazilimi) yerel Wi-Fi hattiyla baglanir.
   Dugmeler WebView icinde tetiklenir; bas dokunusu CDP dokunma olayi ile gonderilir; sonuc robotun kendisinden okunur. Ekran goruntuleri de buradan cikar.

   Kullanim: node testler/esitleme/telefon_testi_v093.js APK SANAL_MINO_PROGRAMI GORUNTU_KLASORU [SURUM]
   Gerekenler: calisan bir emulator, adb, python3, Node 22 (yerlesik WebSocket). */
const { execFileSync, spawn } = require('child_process'), fs = require('fs'), path = require('path');
const [, , apk, exe, shots, version = '0.9.3'] = process.argv, root = path.join(__dirname, '../..'), PKG = 'com.mino.companion', PORT = 8093;
const adb = (...a) => execFileSync('adb', a, { encoding: 'utf8', maxBuffer: 1 << 26 }), sleep = ms => new Promise(r => setTimeout(r, ms));
const results = [], check = (name, ok, more) => { results.push([name, !!ok]); console.log((ok ? 'GECTI  ' : 'KALDI  ') + name + (more === undefined ? '' : ' (' + more + ')')); };
async function until(f, ms, step) { const end = Date.now() + ms; for (;;) { let v; try { v = await f(); } catch (e) { v = null; } if (v) return v; if (Date.now() > end) return null; await sleep(step || 150); } }
const robot = async line => (await fetch('http://127.0.0.1:' + PORT + '/komut', { method: 'POST', body: line })).text();
async function truth() { const t = {}; for (const p of (await robot('truth')).split(/\s+/)) { const i = p.indexOf('='); if (i > 0) t[p.slice(0, i)] = p.slice(i + 1); } return t; }

let page = null;
class Page {                                                  // WebView'a baglanir; yalniz okumak ve metin kutularini doldurmak icin
  static async open() {
    const pid = adb('shell', 'pidof', PKG).trim().split(' ')[0]; if (!pid) return null;
    adb('forward', 'tcp:9333', 'localabstract:webview_devtools_remote_' + pid);
    const list = await (await fetch('http://127.0.0.1:9333/json')).json(), t = list.find(x => /index\.html/.test(x.url)); if (!t) return null;
    const p = new Page(); p.ws = new WebSocket(t.webSocketDebuggerUrl.replace(/^ws:\/\/[^/]*/, 'ws://127.0.0.1:9333')); p.wait = new Map(); p.id = 0; p.ws.onmessage = e => { const m = JSON.parse(e.data), f = p.wait.get(m.id); if (f) { p.wait.delete(m.id); f(m); } };
    await new Promise((ok, no) => { p.ws.onopen = ok; p.ws.onerror = () => no(new Error('WebView')); }); return p;
  }
  call(method,params) { return new Promise((ok,no)=>{ const id=++this.id,t=setTimeout(()=>no(Error('zaman asimi: '+method)),8000);this.wait.set(id,m=>{clearTimeout(t);if(m.error||!m.result||m.result.exceptionDetails)no(Error(JSON.stringify(m).slice(0,500)));else ok(m.result);});this.ws.send(JSON.stringify({id,method,params})); }); }
  async eval(js){const r=await this.call('Runtime.evaluate',{expression:js,awaitPromise:true,returnByValue:true});return r.result.value;}
}
const js = s => page.eval(s);
async function tap(sel) { // WebView CSS pixels, Android status/navigation bar offset is intentionally excluded.
  const q=JSON.stringify(sel);
  if(sel!=='#head'){
    await js('(()=>{const e=document.querySelector('+q+');if(!e||!e.getClientRects().length)throw Error("Dugme gorunmuyor: "+'+q+');e.scrollIntoView({block:"center",behavior:"instant"});e.click()})()');
  }else{
    const [x,y]=await js('(()=>{const e=document.querySelector('+q+');e.scrollIntoView({block:"center",behavior:"instant"});const r=e.getBoundingClientRect();return [r.left+r.width/2,r.top+r.height/2]})()');
    await page.call('Input.dispatchTouchEvent',{type:'touchStart',touchPoints:[{x,y}]}); await sleep(90);
    await page.call('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]});
  }
  await sleep(200);
}
const shot = n => { if (shots) { fs.mkdirSync(shots, { recursive: true }); fs.writeFileSync(path.join(shots, n + '.png'), execFileSync('adb', ['exec-out', 'screencap', '-p'], { maxBuffer: 1 << 26 })); } };
const start = () => adb('shell', 'am', 'start', '-W', '-n', PKG + '/.MainActivity');
const heads = async () => +(await js('MinoTest.mirror.last===null?-1:MinoTest.mirror.last'));
(async () => {
  const server = spawn('python3',[path.join(root,'araclar/sanal_sunucu.py'),exe,'--port',String(PORT)],{stdio:['ignore','inherit','inherit']});
  const must = (name,ok,more) => {check(name,ok,more);if(!ok)throw Error(name);};
  try{
    must('Wi-Fi HTTP sanal robot sunucusu açıldı',await until(()=>robot('truth'),15000));
    adb('install','-r',apk);adb('logcat','-c');start();
    page=await until(()=>Page.open(),35000,700);must('Android APK açıldı',page);
    must('APK gerçek sürümü '+version,await js('MinoNative.version()')===version);
    must('Gömülü Sanal Mino çalışıyor',await until(()=>js('MinoTest.stage==="on"&&MinoTest.kind==="demo"'),30000));
    must('Gömülü firmware Bebek evresinde açılıyor',await until(()=>js('MinoTest.mirror.state&&MinoTest.mirror.state.level===1&&MinoTest.mirror.state.growth===0'),7000));
    must('Bebek evresi ve etkileşim süresi arayüzde',await until(()=>js('document.getElementById("life-home-name").textContent.includes("Bebek")'),6000));shot('00_bebek');
    await tap('nav [data-page="ders"]');
    must('Bebek yaşam ve eğitim açıklaması',await js('document.getElementById("level").textContent.includes("Bebek")&&!document.getElementById("life-training-note").hidden'));shot('00b_yasam');
    must('Aksesuar sayfası',await js('!!document.querySelector("nav [data-page=aksesuar]")'));await tap('nav [data-page="aksesuar"]');must('Aksesuar bölümü görünür',await js('!document.getElementById("p-aksesuar").hidden'));await tap('[data-acc-top="ears"]');
    must('Kedi kulağı seçildi',await js('document.querySelector("[data-acc-top=ears]").getAttribute("aria-pressed")==="true"'));shot('01_aksesuar');
    await tap('[data-acc-top="antenna"]');must('Anten seçildi',await js('document.querySelector("[data-acc-top=antenna]").getAttribute("aria-pressed")==="true"'));shot('01b_anten');
    await tap('[data-acc-top="hat"]');must('Şapka seçildi',await js('document.querySelector("[data-acc-top=hat]").getAttribute("aria-pressed")==="true"'));shot('01c_sapka');await tap("#acc-bow");must("Kurdele seçildi",await js('document.getElementById("acc-bow").getAttribute("aria-pressed")==="true"'));shot('01d_kurdele');
    await tap('[data-acc-top="ears"]');
    await tap('nav [data-page="ayar"]');
    must('GitHub kontrol düğmesi mevcut',await js('!!document.getElementById("update-check")'));shot('02_guncelleme');
    const demoPin=(await robot("demo-pin")).trim();
    await js('(()=>{document.getElementById("pin2").value='+JSON.stringify(demoPin)+';document.getElementById("ip").value="10.0.2.2:'+PORT+'"})()');
    // Mature fixture is in the native test robot only; no app/firmware bypass.
    must('Wi-Fi test robotunun olgun evre fikstürü',String(await robot('test-age '+840*3600)).trim()==='ok');
    await js('void MinoTest.connect("wifi")');
    must('Wi-Fi HTTP ile bağlandı',await until(()=>js('MinoTest.stage==="on"&&MinoTest.kind==="wifi"'),20000));
    must('Robot bağlantıyı gördü',await until(async()=> (await truth()).linked==='1',7000));
    must('Robot OLED görüntüsü uygulamada',await until(()=>js('MinoTest.mirror.screen.some(v=>v)'),10000));
    must('Wi-Fi durumunda olgun yaşam evresi güncellendi',await until(()=>js('document.getElementById("life-home-name").textContent.includes("Olgun")&&MinoTest.mirror.state.level===5'),6000));
    await sleep(3800);shot('03_wifi');
    const before=await truth(),food=Number(before.food),head=await heads();
    must('Besleme komutu kabul edildi',await js('MinoTest.send("feed")'));
    must('Besleme robot durumunu değiştirdi',await until(async()=>{const t=await truth();return (await heads())!==head&&Number(t.food)>food;},12000),food);
    must('Uygulama tokluk değeri robotla eşleşti',await until(async()=>+(await js('MinoTest.mirror.state.food'))===+(await truth()).food,10000));
    await sleep(3500);
    const prev=await heads();await tap('#head');
    must('Ekrana dokunma Wi-Fi üzerinden robota ulaştı',await until(async()=>(await heads())!==prev&&(await js('document.getElementById("log").textContent')).includes('Ekrandan dokundun'),12000));
    await sleep(3500);await js('MinoTest.send("dance5")');
    must('Dans + hareket Wi-Fi üzerinden canlı',await until(()=>js('MinoTest.mirror.state.activity===Mino.A.DANCE&&Math.abs(MinoTest.mirror.state.pan)>3'),10000));shot('04_wifi_dans');
    await js('void MinoTest.connect("demo")');
    must('Wi-Fi bağlantısını kapatınca sanal yaşama döndü',await until(()=>js('MinoTest.stage==="on"&&MinoTest.kind==="demo"'),35000));
    await tap('nav [data-page="aksesuar"]');must('Bağlantı değişiminde aksesuar korundu',await js('document.querySelector("[data-acc-top=ears]").getAttribute("aria-pressed")==="true"'));shot('05_aksesuar_korundu');
    await sleep(1000);adb('shell','am','force-stop',PKG);start();page=await until(()=>Page.open(),35000,700);must('Yeniden açıldı',page);
    must('Yeniden açılışta aksesuar tercihi saklandı',await until(()=>js('document.querySelector("[data-acc-top=ears]").getAttribute("aria-pressed")==="true"'),12000));
    must('Yeni sürüm kontrol alanı duruyor',await js('document.getElementById("update-current").textContent.includes('+JSON.stringify(version)+')'));
    const crash=adb('logcat','-d','-b','crash');must('Android çökme kaydı yok',!crash.includes(PKG));shot('06_yeniden_acilis');
  }catch(e){check('Deneme tamamlandı',false,e.stack);try{shot('hata')}catch(_){}}
  finally{server.kill();if(page&&page.ws)page.ws.close();}
  const ok=results.filter(r=>r[1]).length;console.log('Android Wi-Fi HTTP: '+ok+'/'+results.length);
  if(shots){fs.mkdirSync(shots,{recursive:true});fs.writeFileSync(path.join(shots,'sonuc.json'),JSON.stringify({kind:'Android debug APK + emulator + gerçek HTTP; robot yazılımı sanal',ok,total:results.length,sonuc:results},null,2));}
  process.exit(ok===results.length?0:1);
})();

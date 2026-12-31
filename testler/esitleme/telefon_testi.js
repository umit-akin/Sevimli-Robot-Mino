'use strict';
/* Android'de uctan uca deneme: kurulu APK, emulator icinden bilgisayardaki sanal robota (gercek robot yazilimi) yerel Wi-Fi hattiyla baglanir.
   Dokunuslar adb ile parmakla yapilir gibi yollanir, sonuc robotun kendisinden okunur. Ekran goruntuleri de buradan cikar.

   Kullanim: node testler/esitleme/telefon_testi.js APK SANAL_MINO_PROGRAMI GORUNTU_KLASORU
   Gerekenler: calisan bir emulator, adb, python3, Node 22 (yerlesik WebSocket). */
const { execFileSync, spawn } = require('child_process'), fs = require('fs'), path = require('path');
const [, , apk, exe, shots] = process.argv, root = path.join(__dirname, '../..'), PKG = 'com.mino.companion', PORT = 8093;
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
  eval(js) { return new Promise((ok, no) => { const id = ++this.id, t = setTimeout(() => no(new Error('zaman asimi: ' + js)), 8000); this.wait.set(id, m => { clearTimeout(t); const r = m.result; if (!r || r.exceptionDetails) no(new Error(JSON.stringify(m).slice(0, 300))); else ok(r.result.value); }); this.ws.send(JSON.stringify({ id: id, method: 'Runtime.evaluate', params: { expression: js, awaitPromise: true, returnByValue: true } })); }); }
}
const js = s => page.eval(s);
async function spot(sel) {                                    // ogenin ekrandaki gercek yeri (piksel); Android 15'te sayfa ekranin tamamini kaplar
  const r = await js('(()=>{const e=document.querySelector(' + JSON.stringify(sel) + ');e.scrollIntoView({block:"center"});const r=e.getBoundingClientRect(),k=devicePixelRatio;return [(r.left+r.width/2)*k,(r.top+r.height/2)*k,r.width*k,r.height*k]})()'); return r.map(Math.round);
}
async function tap(sel) { const [x, y] = await spot(sel); await sleep(80); adb('shell', 'input', 'tap', String(x), String(y)); }
const shot = n => { if (shots) { fs.mkdirSync(shots, { recursive: true }); fs.writeFileSync(path.join(shots, n + '.png'), execFileSync('adb', ['exec-out', 'screencap', '-p'], { maxBuffer: 1 << 26 })); } };
const start = () => adb('shell', 'am', 'start', '-W', '-n', PKG + '/.MainActivity');
const heads = async () => +(await js('MinoTest.mirror.last===null?-1:MinoTest.mirror.last'));
const same = () => until(async () => { const id = await js('MinoTest.mirror.picId'), a = await js('[...MinoTest.mirror.screen].map(v=>v.toString(16).padStart(2,"0")).join("")'), t = await truth(); return id && t.ekran === a; }, 6000, 60);

(async () => {
  const server = spawn('python3', [path.join(root, 'araclar/sanal_sunucu.py'), exe, '--port', String(PORT)], { stdio: ['ignore', 'inherit', 'inherit'] });
  try {
    check('sanal robot calisiyor', await until(() => robot('truth'), 15000));
    adb('install', '-r', apk); adb('logcat', '-c'); start();
    page = await until(() => Page.open(), 30000, 700); check('uygulama acildi', page); if (!page) throw new Error('sayfa yok');
    await until(() => js('!!window.MinoTest'), 8000); await sleep(1500);
    // Android 15'te sayfa durum cubugunun altindan baslar; bosluk sayfanin icinde birakilmali, yoksa ust satir saatle cakisir.
    check('ust satir durum cubuguyla cakismiyor', await js('parseInt(getComputedStyle(document.documentElement).getPropertyValue("--top"))||0') > 10);
    check('bagli degilken Mino uyuyor', /uyuyor/.test(await js('document.getElementById("caption").textContent'))); shot('1_acilis');

    await js('(()=>{document.getElementById("pin").value="000001";document.getElementById("ip").value="10.0.2.2:' + PORT + '"})()');
    await js('MinoTest.connect("wifi")'); check('yanlis PIN soylenir', await until(() => js('/PIN/.test(document.getElementById("trouble").textContent)'), 9000));
    await js('document.getElementById("pin").value='+JSON.stringify((await robot("demo-pin")).trim())); const t0 = Date.now(); await js('MinoTest.connect("wifi")');
    check('baglandi', await until(() => js('MinoTest.stage==="on"'), 10000), Date.now() - t0 + ' ms');
    check('robot baglantiyi goruyor ve sevindi', await until(async () => (await truth()).linked === '1' && js('MinoTest.mirror.state.mood===Mino.MOODS.indexOf("yildiz")'), 5000)); await sleep(900); shot('2_baglandi'); await sleep(3500);
    check('basta robotun ekrani var', await js('MinoTest.mirror.screen.some(v=>v)'));

    let e = await heads(); await tap('#head'); check('ekrandaki basa dokunma robota gecti', await until(async () => (await heads()) !== e && js('/Ekrandan dokundun/.test(document.getElementById("log").textContent)'), 5000)); await sleep(700); shot('3_dokunma'); await sleep(3500);
    const [x, y, w] = await spot('#head'); adb('shell', 'input', 'swipe', String(Math.round(x - w * .2)), String(y), String(Math.round(x + w * .2)), String(y), '450');
    check('oksama robota gecti', await until(() => js('/iki kez dokundun|çok mutlu/i.test(document.getElementById("log").textContent)'), 5000)); await sleep(500); shot('4_oksama'); await sleep(3500);

    await robot('say 1'); check('sesli komut yaziyla gorunuyor', await until(() => js('/“Merhaba” dedin/.test(document.getElementById("talk").textContent)'), 6000)); await sleep(400); shot('5_sesli_komut'); await sleep(3500);
    await js('MinoTest.send("dance5")'); check('dans basladi', await until(() => js('MinoTest.mirror.state.activity===3&&Math.abs(MinoTest.mirror.state.pan)>8'), 9000, 40)); shot('6_dans');
    await js('MinoTest.send("stop")'); await sleep(2500); await js('MinoTest.send("sleep")'); check('uyutma', await until(() => js('MinoTest.mirror.has(Mino.F.SLEEP)'), 5000)); await sleep(3000); shot('7_uyku');
    await js('MinoTest.send("wake")'); await sleep(2500);
    for (const [p, n] of [['ses', '8_konusma'], ['ders', '9_egitim'], ['ayar', '10_ayarlar']]) { const b = 'nav button[data-page="' + p + '"]'; if (await js('!!document.querySelector(' + JSON.stringify(b) + ')')) { await tap(b); await sleep(700); check('sayfa acildi: ' + p, await js('!document.getElementById("p-' + p + '").hidden')); shot(n); } else check('sayfa var: ' + p, false); }
    await tap('nav button[data-page="mino"]');

    adb('shell', 'input', 'keyevent', 'KEYCODE_HOME'); check('uygulamadan cikinca robot beklemeye gecti', await until(async () => { const t = await truth(); return t.standby === '1' && t.sleeping === '1' && t.linked === '0'; }, 5000));
    await robot('press 120'); check('basina dokununca uygulamasiz uyandi', await until(async () => { const t = await truth(); return t.sleeping === '0' && t.linked === '0'; }, 4000));
    start(); check('donunce kendisi yeniden baglandi', await until(() => js('MinoTest.stage==="on"'), 12000)); check('goruntu robotla ayni', await same());
    adb('shell', 'settings', 'put', 'system', 'accelerometer_rotation', '0'); adb('shell', 'settings', 'put', 'system', 'user_rotation', '1'); await sleep(2500); check('ekran donunce baglanti surdu', await js('MinoTest.stage==="on"')); shot('11_yatay'); adb('shell', 'settings', 'put', 'system', 'user_rotation', '0'); await sleep(2000);

    await js('document.getElementById("bye").click()'); await sleep(1200); await js('document.getElementById("demo").click()');
    check('robotsuz deneme (Sanal Mino) telefonda calisiyor', await until(() => js('MinoTest.stage==="on"&&MinoTest.kind==="demo"'), 20000)); await sleep(5000); await js('document.querySelector("main").scrollTop=0'); shot('12_sanal_mino');
    const crash = adb('logcat', '-d', '-b', 'crash'); check('uygulama cokmedi', !crash.includes(PKG), crash.slice(0, 400) || undefined);
  } catch (e) { check('deneme tamamlandi', false, e.stack); shot('hata'); }
  finally { server.kill(); }
  const ok = results.filter(r => r[1]).length, rate = 100 * ok / results.length; console.log('Telefon denemesi: ' + ok + '/' + results.length + ' (%' + rate.toFixed(1) + ')');
  if (shots) fs.writeFileSync(path.join(shots, 'sonuc.json'), JSON.stringify({ basari: rate, sonuc: results }, null, 1));
  process.exit(rate > 96 ? 0 : 1);
})();

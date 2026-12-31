'use strict';
/* 1. DENETIM - TUTARLILIK: robotta olan uygulamada, uygulamada yapilan robotta gorunuyor mu?
   Kullanim: node testler/esitleme/denetim_tutarlilik.js SANAL_MINO [ble|wifi|hepsi] [rapor.json]
   Goruntu, ruh hali, durum ve bas acisi 100 ms'de bir robotun o anki gercegiyle karsilastirilir; ayrica her davranis tek tek denenir. */
const { Mino, World, Score, finish, toHex } = require('./ortak');
const { E, F, A } = Mino;
const exe = process.argv[2], which = process.argv[3] || 'hepsi', report = process.argv[4];
const MOOD = Object.fromEntries(Mino.MOODS.map((m, i) => [m, i]));
// Sesli komut -> robotta gorulmesi gereken yuz, soylenen cumle (KWS::STOP sessizdir)
const VOICE = [[1, 'mutlu'], [2, 'gozkirp'], [3, 'kahkaha'], [4, 'uzgun'], [5, 'saskin'], [7, 'saskin'], [8, 'oyuncu'], [9, 'asik'], [10, 'merakli'], [11, 'yildiz'], [12, 'utangac']];
const WORDS = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 15];

async function audit(kind, score) {
  const slack = kind === 'ble' ? 400 : 600, tag = kind === 'ble' ? 'Bluetooth' : 'Wi-Fi';
  const w = new World(exe, { kind, lat: kind === 'ble' ? [8, 40] : [10, 60] }, { seed: 11 }); await w.boot(WORDS);
  const ok = (name, v) => score.add(tag + ' davranis', v, name + ' (t=' + Math.round(w.now) + ')');
  let next = 0, watching = true;
  const sample = () => {
    if (!w.session.live || !watching || w.now < next) return; next = w.now + 100;
    const m = w.match(slack); score.add(tag + ' ekran goruntusu', m.picture, 't=' + w.now); score.add(tag + ' yuz ifadesi', m.mood, 't=' + w.now + ' ' + w.mirror.state.mood + '/' + w.truth.mood);
    score.add(tag + ' durum ve gostergeler', m.state, 't=' + w.now); score.add(tag + ' bas hareketi', m.head, 't=' + w.now + ' ' + w.mirror.state.pan + '/' + w.truth.pan);
  };
  const run = ms => w.run(ms, sample);
  const until = async (f, ms) => { const end = w.now + ms; while (w.now < end) { if (f()) return true; await run(20); } return !!f(); };
  const saw = (from, type, label, a) => w.events.slice(from).some(e => e.type === type && (label === undefined || e.label === label) && (a === undefined || e.a === a));
  const both = (mood, ms) => until(() => w.truth.mood === MOOD[mood], ms).then(async r => r && await until(() => w.mirror.state.mood === MOOD[mood], 700));   // once robotta, sonra uygulamada
  const press = async ms => { await w.robot.ask('press ' + ms); await run(ms + 40); };
  const tap = async n => { for (let i = 0; i < n; i++) { await press(110); await run(110); } await run(400); };
  const speak = async l => { await run(500); await until(() => !w.truth.loud || !(w.truth.flags & F.SPEAK), 4000); await run(900); await w.robot.ask('say ' + l); };
  const calm = async () => { await until(() => w.truth.activity === A.FREE && !(w.truth.flags & F.SPEAK), 9000); await run(2600); };
  const idle = async () => { await w.robot.ask('serial mode calm'); await run(100); };

  // Baglanma: simge cikar, Mino sevinir
  await run(7000); const before = w.truth.ekran; let n = w.events.length;
  ok('baglanir', await w.connect()); ok('uygulama 2 sn icinde canli', await until(() => w.session.live && w.mirror.picId, 2000));
  ok('robot bagliyi biliyor', w.truth.linked === 1 && w.mirror.has(F.LINK)); ok('robotun yuzu sevinir', await both('mutlu', 600) || await both('yildiz', 2500));
  ok('baglanti yazisi', await until(() => saw(n, E.LINK), 500)); ok('sevinc sesi', await until(() => w.truth.loud > 0, 1500));
  ok('baglanti karti ekranda', w.truth.ekran !== before); await run(2000); ok('karttan sonra da sevincli', [MOOD.mutlu, MOOD.yildiz].includes(w.truth.mood) && w.mirror.state.mood === w.truth.mood); await run(1500);
  const icon = () => { let k = 0; for (let y = 54; y < 63; y++) for (let x = 114; x < 128; x++) k += Mino.lit(w.mirror.screen, x, y); return k; };
  ok('kalici baglanti simgesi (robot = uygulama)', icon() >= 20); await idle(); await calm();

  // Ekrandaki Mino'ya dokunma gercek robota gecer
  n = w.events.length; w.session.command('t1', w.now); ok('ekrana vurunca robot sevinir', await both('mutlu', 700)); ok('vurma yazisi', await until(() => saw(n, E.TOUCH, 1, 1), 500)); ok('robot "Efendim?" der', await until(() => saw(n, E.SAY, 15), 600)); await calm();
  n = w.events.length; w.session.command('stroke', w.now); ok('ekranda sevince robot asik olur', await both('asik', 700)); ok('robot basini oynatir', await until(() => Math.abs(w.truth.tilt) > 2, 1500)); ok('"Çok mutlu oldum!"', await until(() => saw(n, E.SAY, 16), 600)); await calm();
  for (let i = 0; i < 6; i++) { w.session.command('t1', w.now); await run(330); } ok('ust uste vurunca sersemler', await both('sersem', 1500)); await calm();

  // Gercek basa dokunma uygulamada gorunur
  n = w.events.length; await tap(1); ok('gercek dokunus uygulamada', saw(n, E.TOUCH, 1, 0) || await until(() => saw(n, E.TOUCH, 1, 0), 500)); ok('ayni sevinc (gercek kare gecisi)', await both('mutlu', 900)); await calm();
  n = w.events.length; await tap(2); if (process.env.AYRINTI) console.log(w.events.slice(n - 3).map(e => [e.type, e.label, e.a, e.at].join('/')).join(' '));
  ok('gercek cift dokunus', await until(() => saw(n, E.TOUCH, 2, 0), 500)); ok('ayni ask', await both('asik', 500)); await calm();

  // Sesli komutlar yazili gorunur ve ayni tepki iki tarafta olur
  for (const [l, mood] of VOICE) {
    n = w.events.length; await speak(l); const name = Mino.WORDS[l];
    ok('"' + name + '" yazili gorunur', await until(() => saw(n, E.HEARD, l), 2500)); ok('"' + name + '" yuzu iki tarafta', await both(mood, 900));
    const e = w.events.slice(n).find(x => x.type === E.HEARD); ok('"' + name + '" metni', !!e && Mino.tell(e).text === '“' + name + '” dedin' && e.a > 60);
    if (l !== 12) ok('"' + name + '" yaniti yazili', await until(() => saw(n, E.SAY, l), 700));
    if (l === 8) { ok('dans uygulamada', await until(() => w.mirror.state.activity === A.DANCE && Math.abs(w.mirror.state.pan) > 3, 5000)); ok('dans eden bas ayni', w.match(slack).head); await until(() => w.truth.activity !== A.DANCE, 15000); }
    await calm();
  }
  n = w.events.length; await w.robot.ask('say 5 1.10'); ok('taninmayan ses de yazilir', await until(() => w.events.slice(n).some(e => [E.UNKNOWN, E.UNSURE, E.HEARD].includes(e.type)), 2500)); await run(6500); await calm();

  // Uygulamadan her komut
  for (const [c, mood] of [['act 1', 'mutlu'], ['act 2', 'gozkirp'], ['act 3', 'kahkaha'], ['act 4', 'uzgun'], ['act 5', 'saskin'], ['act 9', 'asik'], ['act 11', 'yildiz'], ['feed', 'kahkaha'], ['heart', 'asik']]) { w.session.command(c, w.now); ok('komut ' + c, await both(mood, 900)); await calm(); }
  const food = w.mirror.state.food; ok('besleyince tokluk artmis', food === w.truth.food && food > 70);
  for (let d = 1; d <= 8; d++) { w.session.command('dance' + d, w.now); ok('dans ' + d, await until(() => w.mirror.state.activity === A.DANCE && w.mirror.state.detail === d - 1, 1200)); ok('dans ' + d + ' oynar', await until(() => Math.abs(w.mirror.state.pan) + Math.abs(w.mirror.state.tilt) > 3, 4000)); w.session.command('stop', w.now); ok('dans ' + d + ' durur', await until(() => w.truth.activity === A.FREE && w.mirror.state.activity === A.FREE, 1500)); await calm(); }
  w.session.command('faces', w.now); ok('yuz gosterisi', await until(() => w.mirror.state.activity === A.TOUR && w.mirror.state.detail >= 5, 12000)); w.session.command('t1', w.now); ok('gosteriyi ekrandan durdurma', await until(() => w.mirror.state.activity === A.FREE, 1500)); await calm();
  w.session.command('t4', w.now); ok('ekrandan menu', await until(() => w.mirror.state.activity === A.MENU, 900)); w.session.command('t1', w.now); ok('menude ilerleme', await until(() => w.mirror.state.detail === 1, 900)); w.session.command('stroke', w.now); await run(500); ok('menude oksama secim yapmaz', w.truth.activity === A.MENU); await run(8600);
  w.session.command('game', w.now); ok('tahmin oyunu', await until(() => w.mirror.state.game === 3, 1200)); await calm(); w.session.command('g2', w.now); ok('oyun sonucu ayni', await until(() => w.mirror.state.game !== 3 && w.mirror.state.game === w.truth.game, 1200)); await calm();

  // Uyku, uyandirma, kapanis, acilis
  n = w.events.length; w.session.command('sleep', w.now); ok('uyku iki tarafta', await until(() => w.truth.sleeping && w.mirror.has(F.SLEEP), 900)); await run(2500); ok('uyku efekti uygulamada', w.mirror.state.mood === MOOD.uykulu && w.match(slack).picture);
  { const a = toHex(w.mirror.screen); await run(1500); ok('uyku efekti hareketli', toHex(w.mirror.screen) !== a); }
  w.session.command('t1', w.now); ok('ekrana dokununca uyanir', await until(() => !w.truth.sleeping && !w.mirror.has(F.SLEEP), 900)); await calm();
  w.session.command('off', w.now); ok('veda uygulamada', await until(() => w.mirror.state.activity === A.BYE, 900)); ok('kapali gorunur', await until(() => w.mirror.has(F.OFF), 7000)); await run(400); ok('kapaliyken ekran karanlik', !/[1-9a-f]/.test(toHex(w.mirror.screen)));
  w.session.command('t1', w.now); ok('ekrana dokununca acilir', await until(() => w.mirror.state.activity === A.HELLO, 900)); await calm();

  // Uygulamadan cikis: beklemede uyur; basina dokununca uygulamasiz devam eder; yeniden baglaninca sevinir
  for (let k = 0; k < 3; k++) {
    await w.leave(); ok('cikista bekleme', w.truth.standby === 1 && w.truth.sleeping === 1); await w.run(2500); const z = w.truth.ekran; await w.run(1500); ok('beklemede uyku efekti', w.truth.mood === MOOD.uykulu && z !== w.truth.ekran && /[1-9a-f]/.test(w.truth.ekran));
    let blank = 0; for (let i = 0; i < 9; i++) for (let y = 54; y < 63; y++) blank += +(/[^0]/.test(w.truth.ekran.substr((6 * 128 + 118) * 2, 8))); ok('beklemede baglanti simgesi yok', w.truth.linked === 0);
    if (k < 2) {                                              // gercek dunya kipi: uygulama yok, robot kendi basina
      await w.robot.ask('press 110'); await w.run(900); ok('basina dokununca uyanir', !w.truth.sleeping && !w.truth.standby && !w.truth.linked); await w.run(6000); const loud = w.truth.loud;
      await w.robot.ask('say 3'); ok('uygulamasiz sesli komut calisir', await w.until(() => w.truth.mood === MOOD.kahkaha, 3000)); ok('uygulamasiz konusur', await w.until(() => w.truth.loud > loud, 1500)); await w.run(20000); ok('uygulama yokken kendiliginden uyumaz', !w.truth.sleeping);
    }
    n = w.events.length; await w.connect(); ok('yeniden baglaninca uyanik ve mutlu', await until(() => !w.truth.sleeping && w.truth.linked && [MOOD.mutlu, MOOD.yildiz].includes(w.truth.mood), 1500)); ok('yeniden canli', await until(() => w.session.live && w.mirror.picId, 1500)); await calm();
  }
  // Uzaktan ders: kelime uygulamada yazili, ornek sayisi ayni
  if (kind === 'ble') {
    w.session.command('teach 13', w.now); ok('uygulamadan ogretme', await until(() => w.mirror.state.activity === A.TEACH && w.mirror.state.label === 13, 900)); n = w.events.length; await run(1300); await w.robot.ask('say 13'); ok('ogrendi yazisi', await until(() => saw(n, E.LEARNED, 13, 1), 2500)); ok('ornek sayisi uygulamada', await until(() => w.mirror.info.counts[13] === 1, 1500)); await calm();
    w.session.command('lesson', w.now); ok('ders uygulamada', await until(() => w.mirror.state.activity === A.LESSON, 900)); ok('dersin kelimesi', await until(() => w.mirror.state.label < 16, 4000)); w.session.command('t3', w.now); ok('dersi ekrandan bitirme', await until(() => w.mirror.state.activity !== A.LESSON || w.mirror.state.detail === 8, 1500)); await run(6000); await calm();
  }
  // Karisik kullanim: iki taraftan rastgele istekler; goruntu hep ayni kalmali
  const cmds = ['t1', 't2', 'stroke', 'act 1', 'act 5', 'dance3', 'dance8', 'stop', 'feed', 'pet', 'wink', 'sad', 'sleep', 'wake', 'faces', 't4'];
  for (let i = 0; i < 90; i++) { const r = w.rnd(); if (r < .6) w.session.command(cmds[Math.floor(w.rnd() * cmds.length)], w.now); else if (r < .8) await press(60 + w.rnd() * 300); else await w.robot.ask('say ' + (1 + Math.floor(w.rnd() * 12))); await run(300 + w.rnd() * 2500); }
  // Olay sirasi: robotun urettigi her olay uygulamaya bir kez ve sirayla varmis olmali
  let order = true; for (let i = 1; i < w.events.length; i++) order = order && ((w.events[i].seq - w.events[i - 1].seq) & 255) >= 1; ok('olaylar sirali ve tekrarsiz', order); ok('son olay da varmis', await until(() => w.mirror.last === w.truth.head, 1000)); ok('bozuk paket yok', w.mirror.bad === 0); await run(1200); ok('kelime bilgisi ayni', w.sameInfo());
  console.log('  ' + tag + ': ' + Math.round(w.now / 1000) + ' sn sanal kullanim, ' + w.events.length + ' olay, ' + w.mirror.packets + ' paket'); w.stop();
}
(async () => {
  const score = new Score('1. denetim: robot-uygulama tutarliligi (' + which + ')');
  await Promise.all(['ble', 'wifi'].filter(k => which === 'hepsi' || which === k).map(k => audit(k, score)));
  finish(score, 96, report);
})().catch(e => { console.log('HATA ' + e.stack); process.exit(1); });

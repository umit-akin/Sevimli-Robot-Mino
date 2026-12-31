'use strict';
/* 2. DENETIM - BAGLANTI VE CALISMA SURESI: hat kotuyken, koparken ve saatlerce acikken esitleme ayakta kaliyor mu?
   Kullanim: node testler/esitleme/denetim_baglanti.js SANAL_MINO [hat|kopma|uzun|hepsi] [rapor.json]
   Birinci denetimden bagimsizdir: tek tek davranislara degil, bozulma aninda ve sonrasinda ne olduguna bakar. */
const { Mino, World, Score, finish } = require('./ortak');
const { E, F, A } = Mino;
const exe = process.argv[2], which = process.argv[3] || 'hepsi', report = process.argv[4], quick = !!process.env.KISA;
const WORDS = [0, 1, 3, 5, 9, 15], CMDS = ['t1', 't2', 'stroke', 'act 1', 'act 5', 'dance2', 'dance8', 'stop', 'feed', 'pet', 'wink', 'heart', 'faces', 't1', 'act 9'];

/* Uygulamaya varan olaylar robotun urettikleriyle ayni mi: eksik, cift ve sirasi bozuk sayilir. */
class Ledger {
  constructor(w) { this.w = w; this.from = 0; this.missing = 0; this.wrong = 0; this.total = 0; }
  close() {                                                    // hat uzun sure koptuysa halkadan (16) tasan olaylar zaten geri gelmez; bu bolum kapanir
    const e = this.w.events.slice(this.from); this.from = this.w.events.length; this.total += e.length;
    for (let i = 1; i < e.length; i++) { const d = (e[i].seq - e[i - 1].seq) & 255; if (d === 0 || d > 128) this.wrong++; else this.missing += d - 1; }
  }
}
async function use(w, score, group, seconds, slack, seed) {      // rastgele kullanim + 200 ms'de bir karsilastirma
  const end = w.now + seconds * 1000; let next = 0, act = w.now + 500;
  while (w.now < end) {
    if (w.now >= act) {
      const r = w.rnd(); act = w.now + 900 + w.rnd() * 3500;
      if (r < .55) w.session.command(CMDS[Math.floor(w.rnd() * CMDS.length)], w.now); else if (r < .75) await w.robot.ask('press ' + Math.floor(60 + w.rnd() * 250)); else await w.robot.ask('say ' + [1, 3, 5, 9][Math.floor(w.rnd() * 4)]);
    }
    await w.run(w.step);
    if (w.now >= next) { next = w.now + 200; const m = w.match(slack); score.add(group + ': goruntu', m.picture, seed + ' t=' + w.now); score.add(group + ': durum ve bas', m.mood && m.state && m.head, seed + ' t=' + w.now); }
  }
}
async function quality(score) {
  const cases = [
    ['ble', 'iyi hat', { mtu: 128, lat: [8, 40] }, 400], ['ble', 'kucuk paket (MTU 23)', { mtu: 23, lat: [8, 40] }, 1400], ['ble', 'buyuk paket (MTU 247)', { mtu: 247, lat: [8, 40] }, 400],
    ['ble', 'yavas telefon (250 ms)', { lat: [60, 250] }, 900], ['ble', 'tikali radyo', { lat: [8, 60], refuse: .08 }, 700], ['ble', 'telefon bildirim kaciriyor (%2)', { lat: [8, 60], loss: .02 }, 1600],
    ['ble', 'hepsi birden', { mtu: 64, lat: [20, 160], refuse: .04, loss: .01 }, 1900], ['wifi', 'iyi Wi-Fi', { lat: [10, 60] }, 600], ['wifi', 'yavas Wi-Fi (200 ms)', { lat: [40, 200] }, 1300], ['wifi', 'kayipli Wi-Fi (%1)', { lat: [10, 60], loss: .01 }, 2600]];
  await Promise.all([0, 1, 2].map(async lane => { for (let i = lane; i < cases.length; i += 3) {
    const [kind, name, link, slack] = cases[i], w = new World(exe, Object.assign({ kind }, link), { seed: 100 + i }); await w.boot(WORDS); await w.run(6500);
    const t0 = w.now; await w.connect(); score.add('Hat: 3 sn icinde baglanti', await w.until(() => w.session.live && w.mirror.picId, 3000), name + ' ' + (w.now - t0));
    const led = new Ledger(w); await w.run(1500); await use(w, score, 'Hat', quick ? 20 : 90, slack, name);
    await w.until(() => w.mirror.last === w.truth.head, 3000); led.close();
    w.mirror.info = null; score.add('Hat: kelime bilgisi kaybolsa da gelir', await w.until(() => w.sameInfo(), 11000), name);
    for (let k = 0; k < led.total; k++) score.add('Hat: olaylar eksiksiz ve sirali', k >= led.missing + led.wrong, name + ' eksik ' + led.missing + ' yanlis ' + led.wrong);
    const from = w.deadSeen; score.add('Hat: gereksiz kopma yok', from === 0 && w.truth.linked === 1, name); w.stop();
  } }));
}
async function faults(score) {
  const seeds = quick ? 2 : 6, G = 'Kopma: ';
  await Promise.all([0, 1].map(async lane => { for (let s = lane; s < seeds; s += 2) {
    const w = new World(exe, { kind: 'ble', lat: [8, 60] }, { seed: 500 + s }), ok = (g, v, t) => score.add(G + g, v, t + ' tohum ' + s + ' t=' + Math.round(w.now)); await w.boot(WORDS); await w.run(6500);
    const live = async (g, ms) => ok(g, await w.until(() => w.session.live && w.mirror.picId && w.match(500).picture && w.truth.linked, ms), 'canli degil');
    await w.connect(); await live('yeniden baglaninca 2 sn icinde esit', 2000); await w.run(4000);
    for (let i = 0; i < 6; i++) {                              // kisa kopma: robot uyumaz, kacan olaylar sonradan gelir
      const gone = 400 + w.rnd() * 2800, n = w.events.length; await w.cut(); await w.robot.ask('press 100'); await w.run(gone);
      ok('kisa kopmada robot uyumaz', !w.truth.sleeping && !w.truth.standby, 'uyudu'); await w.connect(false); await live('yeniden baglaninca 2 sn icinde esit', 2000);
      ok('kopukken olanlar da yazilir', await w.until(() => w.events.slice(n).some(e => e.type === E.TOUCH && e.a === 0) && w.mirror.last === w.truth.head, 1500), 'dokunus yok'); await w.run(2500 + w.rnd() * 2000);
      if (w.truth.activity !== A.FREE) { w.session.command('stop', w.now); await w.run(1500); }
    }
    for (let i = 0; i < 4; i++) {                              // uzun kopma ve uygulamanin cokmesi: 4 sn sonra bekleme
      if (i % 2) await w.kill(); else await w.cut(); w.appOn = false; const t = w.now; ok('sinyal gidince beklemeye gecer (4-5,5 sn)', await w.until(() => w.truth.standby, 5500) && w.now - t >= 3500, 'sure ' + (w.now - t));
      await w.run(3000 + w.rnd() * 60000); ok('beklemede uyur, kapanmaz', w.truth.sleeping && !w.truth.off && !w.truth.linked && w.truth.mood === 5, 'uyumuyor'); const loud = w.truth.loud;
      if (i < 2) { await w.robot.ask('press 100'); await w.run(1500); ok('dokununca uygulamasiz surer', !w.truth.sleeping && w.truth.loud > loud, 'uyanmadi'); await w.run(8000); ok('dokununca uygulamasiz surer', !w.truth.sleeping, 'yeniden uyudu'); }
      await w.connect(i % 2 === 0); await live('yeniden baglaninca 2 sn icinde esit', 2000); ok('baglaninca uyanir ve sevinir', await w.until(() => !w.truth.sleeping && [1, 16].includes(w.truth.mood), 1500), 'mood ' + w.truth.mood); await w.run(5000);
    }
    await w.cut(); await w.run(1500); await w.robot.ask('press 100'); await w.run(9000); ok('kopma sirasinda dokunan varsa uyumaz', !w.truth.sleeping && !w.truth.linked, 'uyudu'); await w.connect(false); await w.run(4000);
    await w.leave(); for (let i = 0; i < 4; i++) { await w.connect(); await w.run(60 + w.rnd() * 400); await w.leave(); }   // hizla ac-kapa
    await w.run(1500); ok('hizli ac-kapa sonunda bekleme', w.truth.standby === 1 && !w.truth.linked, 'takildi'); await w.connect(); await live('yeniden baglaninca 2 sn icinde esit', 2000);
    // Robotun fisi cekilip takildi: uygulama acik kaldi
    w.robot.stop(); w.robot = new (require('./ortak').Robot)(exe); await w.cut(); await w.robot.ask('test-age ' + w.age); for (const k of WORDS) await w.robot.ask('know ' + k); await w.run(6500); await w.connect(false); await live('robot yeniden baslayinca toparlar', 2500); const n = w.events.length; w.session.command('t1', w.now);
    ok('robot yeniden baslayinca toparlar', await w.until(() => w.events.slice(n).some(e => e.type === E.TOUCH && e.a === 1), 1500), 'olay yok'); w.stop();
    // Wi-Fi: baglanti olayi yoktur; robot 9 sn haber alamayinca beklemeye gecer, ag donunce kendiliginden toparlanir
    const v = new World(exe, { kind: 'wifi', lat: [10, 60] }, { seed: 700 + s }), vk = (g, x, t) => score.add(G + g, x, t + ' wifi tohum ' + s + ' t=' + Math.round(v.now)); await v.boot(WORDS); await v.run(6500); await v.connect(); await v.run(5000);
    for (let i = 0; i < 4; i++) { v.up = false; const gone = 1000 + v.rnd() * 4500; await v.run(gone); vk('Wi-Fi kisa kesinti: uyumaz', !v.truth.sleeping, 'uyudu'); v.up = true; vk('Wi-Fi donunce toparlar', await v.until(() => v.session.live && v.match(700).picture, 3500), 'canli degil'); await v.run(3000); }
    v.up = false; const t = v.now; vk('Wi-Fi gidince beklemeye gecer (8-11 sn)', await v.until(() => v.truth.standby, 11500) && v.now - t > 7000, 'sure ' + (v.now - t)); await v.run(8000); vk('uygulama kopmayi anlar', v.deadSeen > 0, 'anlamadi');
    v.up = true; await v.connect(false); vk('Wi-Fi donunce toparlar', await v.until(() => v.session.live && !v.truth.sleeping && v.truth.linked, 3500), 'canli degil'); await v.run(2000); await v.leave(); await v.run(500); vk('Wi-Fi uygulamadan cikis: bekleme', v.truth.standby === 1, 'uyumadi'); v.stop();
  } }));
}
/* Saatlerce acik: kullanim, bos bekleme, ara sira kopma; sayac tasmasi (49,7 gun) tam ortasina denk gelir. */
async function endurance(score) {
  const G = 'Uzun: ', minutes = quick ? 16 : 75;
  await Promise.all([['ble', 0], ['ble', 4294967296 - minutes * 30000], ['wifi', 2147483648 - minutes * 30000]].map(async ([kind, start], k) => {
    const w = new World(exe, { kind, lat: [8, 60] }, { seed: 900 + k, step: 40, start }), tag = kind + '@' + start; await w.boot(WORDS); await w.run(6500); await w.connect(); await w.run(2000);
    const led = new Ledger(w); let next = 0, act = w.now + 2000, cuts = 0, slept = 0; const end = w.now + minutes * 60000, slack = kind === 'ble' ? 500 : 800;
    while (w.now < end) {
      const phase = Math.floor(w.now / 300000) % 3;             // 5 dk kullan, 5 dk kullan, 5 dk hic dokunma (kendiliginden uyur, bagli kalir)
      if (w.now >= act) { act = w.now + 4000 + w.rnd() * 9000; if (phase < 2) { const r = w.rnd(); if (r < .6) w.session.command(CMDS[Math.floor(w.rnd() * CMDS.length)], w.now); else if (r < .8) await w.robot.ask('press ' + Math.floor(60 + w.rnd() * 250)); else await w.robot.ask('say ' + [1, 3, 5, 9][Math.floor(w.rnd() * 4)]); } }
      await w.run(200); if (w.truth.sleeping) slept++;
      const m = w.match(slack); score.add(G + 'goruntu', m.picture, tag + ' t=' + w.now); score.add(G + 'durum ve bas', m.mood && m.state && m.head, tag + ' t=' + w.now); score.add(G + 'baglanti ayakta', w.truth.linked === 1 && w.session.live, tag + ' t=' + w.now);
      if (kind === 'ble' && w.now >= next + 600000) { next = w.now; cuts++; await w.cut(); await w.run(1000 + w.rnd() * 1500); await w.connect(false); await w.run(1500); }
    }
    await w.until(() => w.mirror.last === w.truth.head, 2000); led.close(); for (let i = 0; i < led.total; i++) score.add(G + 'olaylar eksiksiz ve sirali', i >= led.missing + led.wrong, tag + ' eksik ' + led.missing + ' yanlis ' + led.wrong);
    score.add(G + 'saat tasmasi atlatildi', !start || (w.truth.t >>> 0) !== undefined && (start < 3e9 ? w.truth.t > 2147483648 : w.truth.t < 2147483648), tag + ' t=' + w.truth.t); score.add(G + 'bos kalinca uyur ama bagli kalir', slept > 100, tag + ' ' + slept); score.add(G + 'kelime bilgisi ayni', w.sameInfo(), tag); score.add(G + 'bozuk paket yok', w.mirror.bad === 0, tag);
    console.log('  ' + tag + ': ' + (w.now / 3600000).toFixed(2) + ' saat, ' + w.pack + ' paket, ' + led.total + ' olay, ' + cuts + ' kisa kopma, robot saati ' + w.truth.t); w.stop();
  }));
}
(async () => {
  const score = new Score('2. denetim: baglanti ve calisma suresi (' + which + ')');
  if (which === 'hepsi' || which === 'hat') await quality(score);
  if (which === 'hepsi' || which === 'kopma') await faults(score);
  if (which === 'hepsi' || which === 'uzun') await endurance(score);
  finish(score, 96, report);
})().catch(e => { console.log('HATA ' + e.stack); process.exit(1); });

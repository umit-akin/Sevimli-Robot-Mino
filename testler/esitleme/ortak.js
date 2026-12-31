'use strict';
/* Iki denetimin ortak parcasi: robotun gercek yazilimi (sanal_mino) ile uygulamanin gercek JavaScript'i (mino.js)
   arasina gecikmesi, tikanmasi ve kopmasi ayarlanabilen bir hat koyar. Saat sanaldir; saatler dakikalara sigar. */
const path = require('path'), { spawn } = require('child_process');
const Mino = require(path.join(__dirname, '../../android/app/src/main/assets/mino.js'));

class Robot {
  constructor(exe) { this.exe = exe; this.start(); }
  start() {
    this.p = spawn(this.exe, [], { stdio: ['pipe', 'pipe', 'inherit'] }); this.wait = []; this.recent = []; this.ended = false; this.part = ''; this.lines = [];
    this.p.stdout.setEncoding('utf8');
    this.p.stdout.on('data', d => {
      const a = (this.part + d).split('\n'); this.part = a.pop();
      for (const raw of a) { const l = raw.replace(/\r$/, ''); if (l === '.') { const w = this.wait.shift(); const r = this.lines; this.lines = []; w(r); } else this.lines.push(l); }
    });
    this.p.on('error', e => { throw e; });
    this.p.on('exit', (code, sig) => { if (!this.ended) { console.log('HATA sanal robot coktu (kod ' + code + ' ' + sig + ')\n  son istekler: ' + this.recent.slice(-14).join(' ; ')); process.exit(1); } });
  }
  ask(line) { this.recent.push(line); if (this.recent.length > 60) this.recent.splice(0, 30); return new Promise(r => { this.wait.push(r); this.p.stdin.write(line + '\n'); }); }
  stop() { this.ended = true; this.p.stdin.end(); }
}
function readTruth(line) {
  const t = {}; for (const kv of line.slice(2).split(' ')) { const i = kv.indexOf('='); t[kv.slice(0, i)] = kv.slice(i + 1); }
  for (const k in t) if (k !== 'ekran' && k !== 'kareler' && k !== 'bilgi') t[k] = +t[k];
  t.kareler = t.kareler.split(',').map(Number);
  t.pan /= 2; t.tilt /= 2; return t;
}
function digest(b) { let h = 2166136261; for (let i = 0; i < b.length; i++) h = Math.imul(h ^ b[i], 16777619) >>> 0; return h; }
const toHex = b => Buffer.from(b).toString('hex');

/* Tekrarlanabilir rastgele sayi */
function dice(seed) { let s = seed >>> 0; return () => { s = (Math.imul(s, 1664525) + 1013904223) >>> 0; return ((s ^ (s >>> 15)) >>> 0) / 4294967296; }; }

class World {
  /* link: {kind:'ble'|'wifi', mtu, lat:[en az, en cok], loss:0..1 (telefon bildirimi kacirir), refuse:0..1 (robotun tamponu dolu)} */
  constructor(exe, link, opts) {
    opts = opts || {};
    this.link = Object.assign({ kind: 'ble', mtu: 160, lat: [8, 40], loss: 0, refuse: 0 }, link);
    this.robot = new Robot(exe); this.rnd = dice(opts.seed || 7); this.step = opts.step || 20; this.now = 0; this.up = false; this.appOn = false; this.appTick = -1e9;
    this.toApp = []; this.toRobot = []; this.replies = new Map(); this.httpId = 1; this.lastArrive = 0; this.lastSend = 0; this.sent = []; this.ready = [];
    this.history = []; this.events = []; this.robotEvents = []; this.deadSeen = 0; this.dropped = 0; this.pack = 0; this.refusals = 0; this.epoch = 0; this.begin = opts.start || 0; this.age = opts.age === undefined ? 840*3600 : opts.age;
    const self = this;
    this.pipe = this.link.kind === 'ble'
      ? { send: c => self.bleSend(c), dead: () => { self.deadSeen++; } }
      : new Mino.WifiPipe((p, a) => self.http(p, a));
    if (this.link.kind === 'wifi') this.pipe.dead = () => { self.deadSeen++; };
    this.session = new Mino.Session(this.pipe); this.session.mirror.onEvent = e => this.events.push(e);
    this.mirror = this.session.mirror;
  }
  async boot(words) {
    if (this.begin) await this.robot.ask('now ' + this.begin);
    await this.robot.ask('seed ' + Math.floor(this.rnd() * 4e9));
    // Old behavior audits deliberately exercise the mature-stage feature set.
    // The independent lifecycle audit starts at age 0 and verifies every threshold.
    const r = await this.robot.ask('test-age ' + this.age); if (r[0] !== 'ok') throw new Error('Native QA fixture unavailable');
    for (const w of words || []) await this.robot.ask('know ' + w);
    if (this.link.kind === 'wifi') await this.robot.ask('wifi');
    await this.run(this.step);
  }
  delay() { const [a, b] = this.link.lat; return a + this.rnd() * (b - a); }
  /* Bluetooth: yazma sirayla gider, onayi doner */
  bleSend(c) { const at = Math.max(this.now + this.delay(), this.lastSend); this.lastSend = at; this.toRobot.push({ at, line: 'write ' + this.demoPin + '|' + c.replace(/%/g, '%25').replace(/\n/g, '%0A').replace(/\+/g, '%2B'), cmd: c, epoch: this.epoch }); this.sent.push({ t: this.now, c }); }
  /* Wi-Fi: istek gider, robot loop() icinde yanitlar, yanit doner; hat yoksa zaman asimi */
  http(p, a) {
    if (a.cmd) this.sent.push({ t: this.now, c: a.cmd });
    return new Promise(res => {
      const id = this.httpId++, args = Object.assign({ pin: this.demoPin }, a), q = Object.keys(args).map(k => k + '=' + encodeURIComponent(args[k])).join('&');
      if (!this.up || this.rnd() < this.link.loss) { this.ready.push({ at: this.now + 1500, f: () => res({ code: 0, body: '' }) }); return; }
      this.replies.set(id, res); this.toRobot.push({ at: this.now + this.delay(), line: 'http ' + id + ' ' + p + ' ' + q, epoch: this.epoch });
    });
  }
  /* Telefon tarafi */
  async connect(fresh) {                                      // hat kurulur ve uygulama oturumu acar
    this.demoPin=(await this.robot.ask('demo-pin'))[0]; if(!/^\d{6}$/.test(this.demoPin))throw Error('mock PIN unavailable');
    if (this.link.kind === 'ble') { const r = await this.robot.ask('conn ' + this.link.mtu); if (r[0] !== 'ok') return false; }
    this.up = true; this.appOn = true; this.epoch++; this.lastArrive = this.lastSend = 0;
    if (this.link.kind === 'wifi') this.pipe.start(this.session);
    this.session.open(this.now, fresh !== false); return true;
  }
  async cut() {                                                // sinyal koptu; uygulama da kopmayi ogrenir
    this.up = false; this.epoch++; this.toApp.length = 0; this.toRobot.length = 0;
    for (const [, f] of this.replies) f({ code: 0, body: '' }); this.replies.clear();
    if (this.link.kind === 'ble') await this.robot.ask('drop');
  }
  async leave() {                                              // uygulamadan cikis: once "unlink", sonra hat kapanir (MainActivity.leave)
    this.session.close(); this.appOn = false; if (this.link.kind === 'wifi') this.pipe.stop();
    const line = this.link.kind === 'ble' ? 'write ' + this.demoPin + '|unlink' : 'http ' + this.httpId++ + ' /cmd pin=' + this.demoPin + '&cmd=unlink';
    await this.robot.ask(line); await this.run(200); await this.cut();
  }
  async kill() { this.session.close(); this.appOn = false; if (this.link.kind === 'wifi') this.pipe.stop(); await this.cut(); }   // uygulama coktu: veda yok
  async run(ms, each) {
    const end = this.now + ms;
    while (this.now < end - .5) {
      const until = this.now + this.step, asks = [];
      for (const m of this.toRobot.filter(m => m.at <= until)) asks.push(this.robot.ask(m.line).then(r => {
        if (m.line[0] === 'w' && m.epoch === this.epoch) { const ok = r[0] === 'ok'; this.ready.push({ at: until + this.delay(), f: () => { if (this.appOn && m.epoch === this.epoch) this.session.acked(ok, this.now); } }); }
      }));
      this.toRobot = this.toRobot.filter(m => m.at > until);
      if (this.link.refuse && this.rnd() < this.link.refuse) asks.push(this.robot.ask('refuse ' + (1 + Math.floor(this.rnd() * 6))));
      const run = this.robot.ask('run ' + this.step), tr = this.robot.ask('truth');
      await Promise.all(asks); const lines = await run, truth = readTruth((await tr)[0]);
      if (this.base === undefined) this.base = truth.t - this.now - this.step;
      this.now = until; truth.at = this.now; this.truth = truth; this.refusals = truth.refused;
      this.history.push(truth); while (this.history.length && this.history[0].at < this.now - 3000) this.history.shift();
      for (const l of lines) {
        if (l[0] === 'N') {
          const hex = l.split(' ')[2]; this.pack++;
          if (this.rnd() < this.link.loss) { this.dropped++; continue; }
          const at = Math.max(this.now + this.delay() * .5, this.lastArrive); this.lastArrive = at; this.toApp.push({ at, hex });
        } else if (l[0] === 'H') {
          const m = /^H \d+ (\d+) (\d+) ?(.*)$/.exec(l), f = this.replies.get(+m[1]); this.replies.delete(+m[1]);
          if (f && this.rnd() >= this.link.loss) this.ready.push({ at: this.now + this.delay() * .5, f: () => f({ code: +m[2], body: m[3] }) }); else if (f) this.ready.push({ at: this.now + 1500, f: () => f({ code: 0, body: '' }) });
        }
      }
      while (this.toApp.length && this.toApp[0].at <= this.now) { const p = this.toApp.shift(); if (this.appOn) this.mirror.feed(Mino.fromHex(p.hex), this.now); }
      const due = this.ready.filter(r => r.at <= this.now); this.ready = this.ready.filter(r => r.at > this.now); for (const r of due) r.f();
      if (due.length) await new Promise(setImmediate);
      if (this.appOn && this.now - this.appTick >= 50) { this.appTick = this.now; this.session.tick(this.now); if (this.link.kind === 'wifi') this.pipe.tick(this.now, () => this.now); }
      if (each) each(this);
    }
  }
  async until(f, ms) { const end = this.now + ms; while (this.now < end) { if (f(this)) return true; await this.run(this.step); } return !!f(this); }
  /* Uygulamadaki goruntu, robotun son "pay" ms icindeki gercek hallerinden biri mi? */
  match(slack) {
    const s = this.mirror.state; if (!s) return { picture: false, mood: false, state: false, head: false };
    const h = this.history.filter(t => t.at >= this.now - slack), pic = digest(this.mirror.screen);
    const near = (v, k) => h.some((t, i) => { const p = h[i ? i - 1 : 0][k]; return v >= Math.min(p, t[k]) - 1 && v <= Math.max(p, t[k]) + 1; });   // iki olcum arasinda gecilen aci da gercektir
    return { picture: h.some(t => t.kareler.includes(pic)), mood: h.some(t => t.mood === s.mood),
      state: h.some(t => t.flags === s.flags && t.activity === s.activity && t.food === s.food && t.bond === s.bond && t.energy === s.energy && t.wins === s.wins && t.level === s.level),
      head: near(s.pan, 'pan') && near(s.tilt, 'tilt') };
  }
  /* Kelime sayilari, seviye ve ders bilgisi robottakiyle ayni mi? */
  sameInfo() {
    const i = this.mirror.info; if (!i) return false;
    return this.truth.bilgi === toHex([73, ...i.counts, i.level | i.favourite << 4, i.lessons, i.accuracy]);
  }
  stop() { this.robot.stop(); }
}
class Score {
  constructor(name) { this.name = name; this.rows = new Map(); this.fails = []; }
  add(group, ok, what) { const r = this.rows.get(group) || { ok: 0, n: 0 }; r.n++; if (ok) r.ok++; else if (this.fails.length < 60) this.fails.push(group + ': ' + what); this.rows.set(group, r); return ok; }
  rate(group) { const r = this.rows.get(group); return r ? 100 * r.ok / r.n : 0; }
  /* Basari orani, en zayif grubun oranidir: cok sayidaki kolay olcum zayif olani gizlemesin. */
  worst() { return Math.min(...[...this.rows.keys()].map(k => this.rate(k))); }
  print() {
    console.log('\n' + this.name);
    for (const [k, r] of this.rows) console.log('  ' + k.padEnd(46) + String(r.ok).padStart(7) + '/' + String(r.n).padEnd(7) + ' %' + (100 * r.ok / r.n).toFixed(2));
    for (const f of this.fails.slice(0, 25)) console.log('  KALDI ' + f);
    console.log('  Basari orani (en zayif grup): %' + this.worst().toFixed(2));
  }
}
/* Surekli olcumlerde (goruntu, yuz, durum, aci) hattin gecikmesi tek tuk kare kacirabilir: en az %99. Oteki her satir bir davranistir: tek eksigi bile denetimi birakir. */
const MEASURED = /goruntu|yuz ifadesi|durum ve|bas hareketi/, MEASURED_MIN = 99;
let finished = false; process.on('exit', c => { if (!finished && !c) { console.log('HATA denetim sonuna varmadan bitti'); process.exitCode = 1; } });   // sessizce yarida kalmak basari sayilmasin
function finish(score, limit, file) {
  finished = true;
  score.print(); const weak = [...score.rows.keys()].filter(k => score.rate(k) < (MEASURED.test(k) ? MEASURED_MIN : 100)), ok = score.worst() > limit && !weak.length;
  for (const k of weak) console.log('  YETERSIZ ' + k + ': %' + score.rate(k).toFixed(2) + (MEASURED.test(k) ? ', en az %' + MEASURED_MIN : ', eksiksiz olmali'));
  if (file) require('fs').writeFileSync(file, JSON.stringify({ ad: score.name, oran: +score.worst().toFixed(2), sinir: limit, gecti: ok, gruplar: [...score.rows].map(([k, r]) => ({ ad: k, dogru: r.ok, toplam: r.n })), kalanlar: score.fails }, null, 1) + '\n');
  console.log(ok ? 'GECTI  ' + score.name + ': %' + score.worst().toFixed(2) + ' > %' + limit : 'KALDI  ' + score.name); process.exitCode = ok ? 0 : 1;
}
module.exports = { Mino, World, Robot, Score, finish, dice, readTruth, toHex };

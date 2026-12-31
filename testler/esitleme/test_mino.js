'use strict';
/* Uygulama cekirdeginin birim testleri: robot kaynaklariyla ayni listeler, dokunma, girdi denetimi, bozuk paketler. */
const fs = require('fs'), path = require('path'), assert = require('assert');
const root = path.join(__dirname, '../..'), M = require(path.join(root, 'android/app/src/main/assets/mino.js'));
const read = f => fs.readFileSync(path.join(root, f), 'utf8');
// Siralar robotla ayni mi?
const list = (src, re) => re.exec(src)[1].match(/"([^"]*)"/g).map(s => s.slice(1, -1));
assert.deepStrictEqual(M.KEYS, list(read('yazilim/MINO_C3/model.h'), /names\[CLASSES\]=\{([^}]*)\}/));
assert.deepStrictEqual(M.MOODS, [...read('yazilim/MINO_C3/expr.h').split('LOOKS[MOODS]={')[1].split('\n};')[0].matchAll(/^\s*\{"([a-z]+)"/gm)].map(m => m[1]));
assert.strictEqual(M.MOOD_NAMES.length, M.MOODS.length);
assert.deepStrictEqual(M.DANCES.map(s => s.toLocaleUpperCase('tr')), [...read('yazilim/MINO_C3/dance.h').matchAll(/move\("[a-z]+","([^"]+)"/g)].map(m => m[1]));
assert.deepStrictEqual(M.LEVELS.map(s => s.toLocaleUpperCase('tr')), list(read('yazilim/MINO_C3/learn.h'), /N\[\]=\{([^}]*)\}/));
assert.deepStrictEqual(M.SAYS.slice(0,17), read('sesler/yanitlar.csv').trim().split(/\r?\n/).slice(1).map(l => l.split(',').slice(2, -1).join(',').replace(/^"|"$/g, '')));
const live = read('yazilim/MINO_C3/live.h'), names = k => new RegExp('enum ' + k + ':uint8_t\\{([^}]*)\\}').exec(live)[1].split(',');
names('Type').forEach((n, i) => assert.strictEqual(M.E[n.slice(2)], i, n)); names('Activity').forEach((n, i) => assert.strictEqual(M.A[n.slice(2)], i, n));
names('Flag').forEach(n => { const [k, v] = n.split('='); assert.strictEqual(M.F[k.slice(2)], +v, n); });
const beh = read('yazilim/MINO_C3/behavior.h'), cfg = read('yazilim/MINO_C3/config.h'); assert(beh.includes('n-up>=' + M.TAP_GAP)); assert(cfg.includes('HOLD_SLEEP_MS=' + M.HOLD_SLEEP) && cfg.includes('HOLD_OFF_MS=' + M.HOLD_OFF));
// Sayfadaki her komutu robot taniyor mu? (Wi-Fi izin listesi veya BLE komutlari)
const page = read('android/app/src/main/assets/index.html'), robot = read('yazilim/MINO_C3/app.cpp') + read('yazilim/MINO_C3/protocol.h');
for (const [, c] of page.matchAll(/data-cmd="([^"]+)"/g)) assert(robot.includes('"' + c + '"') || (/^act (\d+)$/.test(c) && +RegExp.$1 >= 1 && +RegExp.$1 <= 12), 'robot bilmiyor: ' + c);
for (const id of new Set([...read('android/app/src/main/assets/app.js').matchAll(/\$\('([a-z][\w-]*)'\)/g)].map(m => m[1]))) assert(page.includes('id="' + id + '"'), 'sayfada yok: ' + id);
// Dokunma: tek, cift, uc, uzun, cok uzun, oksama
function touch(f) { const out = [], g = new M.Gesture(c => out.push(c)); let t = 1000; f({ down: () => g.down(50, 50, t), up: () => g.up(t), move: x => g.move(x, 50, t, 200), wait: ms => { for (let i = 0; i < ms; i += 10) { t += 10; g.tick(t); } } }); return out.join(); }
const tap = (h, n) => { for (let i = 0; i < n; i++) { h.down(); h.wait(80); h.up(); h.wait(120); } h.wait(500); };
assert.strictEqual(touch(h => tap(h, 1)), 't1'); assert.strictEqual(touch(h => tap(h, 2)), 't2'); assert.strictEqual(touch(h => tap(h, 3)), 't4'); assert.strictEqual(touch(h => tap(h, 5)), 't4');
assert.strictEqual(touch(h => { h.down(); h.wait(1500); h.up(); h.wait(500); }), 't3'); assert.strictEqual(touch(h => { h.down(); h.wait(6000); h.up(); h.wait(500); }), 't5');
assert.strictEqual(touch(h => { h.down(); for (let x = 50; x < 200; x += 10) { h.wait(20); h.move(x); } h.up(); h.wait(900); }), 'stroke');
// Girdi denetimi
for (const a of ['192.168.4.1', '10.0.2.2:8080', '172.16.0.9', '172.31.255.1']) assert.strictEqual(M.localAddress(a), a);
for (const a of ['8.8.8.8', '172.32.0.1', '192.168.4', '192.168.4.1/x', '192.168.4.1:1', '192.168.4.300', 'evil.com', '10.0.0.1@evil.com']) assert.strictEqual(M.localAddress(a), '', a);
assert.strictEqual(M.settingsCommand({ name: 'Mino', bond: 25, volume: 35, playful: true, online: false }).cmd, 'config Mino|25|35|1|0'); assert(M.settingsCommand({ name: 'a|b' }).error); assert(M.settingsCommand({ name: 'ş'.repeat(11) }).error);
assert.strictEqual(M.joinCommand('Ev', 'parola123').cmd, 'join Ev\nparola123'); assert(M.joinCommand('', 'parola123').error); assert(M.joinCommand('Ev', 'kisa').error);
assert.strictEqual(M.parseSettings('MINO|25|35|1|0|-|off|0|0').name, 'MINO'); assert.strictEqual(M.parseSettings('bozuk'), null);
// Bozuk ve rastgele paketler uygulamayi dusurmez, durumu kirletmez
const m = new M.Mirror(); let seed = 3; const rnd = n => (seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0, (seed >>> 9) % n);
for (let i = 0; i < 200000; i++) { const b = new Uint8Array(rnd(125)); for (let k = 0; k < b.length; k++) b[k] = rnd(256); if (b.length && i % 2) b[0] = [83, 69, 73, 80][rnd(4)]; m.feed(b, i); }
assert(m.screen.length === 1024 && (m.last === null || m.last < 256));
// Her olay ve durum icin yazi var, "undefined" yok
for (let t = 1; t <= 21; t++) for (let l = 0; l < 17; l++) for (const a of [0, 1, 2]) { const s = M.tell({ type: t, label: l, a, b: 1 }, 'Mino'); assert(s && s.text !== undefined && !/undefined|NaN/.test(JSON.stringify(s)), t + '/' + l); }
console.log('GECTI uygulama cekirdegi: listeler robotla ayni, dokunma, girdi denetimi, 200000 bozuk paket');

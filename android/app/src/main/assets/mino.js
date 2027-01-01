/* Mino uygulamasinin cekirdegi: canli paketleri cozer, oturumu yurutur, olaylari yaziya cevirir, dokunuslari tanir.
   Ekrana bagli degildir; ayni dosya testlerde Node ile, telefonda WebView ile calisir.
   Paketleri ureten taraf: yazilim/MINO_C3/live.h */
(function (root, make) {
  if (typeof module === 'object' && module.exports) module.exports = make(); else root.Mino = make();
})(typeof self !== 'undefined' ? self : this, function () {
  'use strict';
  const PIC = 1024, RING = 16, PACKED_MAX = PIC + PIC / 128 + 8, PIC_HEAD = 5, MAX_PARTS = Math.ceil(PACKED_MAX / 15);
  const F = { SLEEP: 1, OFF: 2, SPEAK: 4, HEAR: 8, MUTE: 16, STANDBY: 32, NECK: 64, LINK: 128 };
  const A = { FREE: 0, HELLO: 1, BYE: 2, DANCE: 3, LESSON: 4, ASK: 5, MENU: 6, TOUR: 7, TEACH: 8, WEATHER: 9 };
  const E = { NONE: 0, HEARD: 1, UNSURE: 2, UNKNOWN: 3, QUIET: 4, LOUD: 5, SAY: 6, ACTION: 7, TOUCH: 8, LEARNED: 9, REPEAT: 10, QUIZ: 11, LESSON: 12,
    DANCE: 13, LIKED: 14, ANSWER: 15, LINK: 16, UNLINK: 17, SLEEP: 18, WAKE: 19, OFF: 20, ON: 21, GROWTH: 22 };
  // Siralar robotla aynidir (model.h, sesler/yanitlar.csv, expr.h, dance.h); testler/test_esitleme.js karsilastirir.
  const KEYS = ['unknown', 'merhaba', 'gozkirp', 'gulumse', 'uzul', 'sasir', 'uyu', 'uyan', 'dans', 'kalp', 'nasilsin', 'aferin', 'dur', 'ozel1', 'ozel2', 'hey'];
  const WORDS = ['Farklı ses', 'Merhaba', 'Göz kırp', 'Gülümse', 'Üzül', 'Şaşır', 'Uyu', 'Uyan', 'Dans et', 'Kalp', 'Nasılsın', 'Aferin', 'Dur', 'Özel 1', 'Özel 2', 'Hey Mino'];
  const SAYS = ['Efendim?', 'Merhaba! Ben Mino!', 'Tabii!', 'Yaşasın!', 'Aaa, üzüldüm.', 'Vay canına!', 'İyi geceler!', 'Günaydın!', 'Haydi dans!', 'Seni seviyorum!',
    'Çok iyiyim!', 'Teşekkür ederim!', 'Tamam.', 'Bunu öğrendim!', 'Harika!', 'Efendim?', 'Çok mutlu oldum!'];
  const DOES = ['', 'selam verdi', 'göz kırptı', 'kahkaha attı', 'üzüldü', 'şaşırdı', 'uykuya daldı', 'uyandı', 'dansa hazırlanıyor', 'kalp gönderdi', 'halini anlattı', 'ödülüne sevindi', 'durdu'];
  const MOODS = ['notr', 'mutlu', 'gozkirp', 'uzgun', 'saskin', 'uykulu', 'asik', 'merakli', 'oyuncu', 'dinler', 'utangac', 'kizgin', 'aglar', 'kahkaha', 'sersem', 'havali',
    'yildiz', 'dusunur', 'karisik', 'gururlu', 'esner', 'muzik', 'sikilmis', 'korkmus', 'ac', 'eyvah'];
  const MOOD_NAMES = ['Sakin', 'Mutlu', 'Göz kırpıyor', 'Üzgün', 'Şaşkın', 'Uykulu', 'Âşık', 'Meraklı', 'Oyuncu', 'Dinliyor', 'Utangaç', 'Kızgın', 'Ağlıyor', 'Kahkaha atıyor', 'Sersem', 'Havalı',
    'Hayran', 'Düşünüyor', 'Kafası karışık', 'Gururlu', 'Esniyor', 'Müzik dinliyor', 'Sıkılmış', 'Korkmuş', 'Acıkmış', 'Eyvah'];
  const DANCES = ['Sallan', 'Robot', 'Disko', 'Vals', 'Halay', 'Horon', 'Yılan', 'Serbest'];
  const LEGACY_LEVELS = ['Bebek', 'Çocuk', 'Genç', 'Usta'];
  const LEVELS = ['Bebek', 'Çocuk', 'Ergen', 'Genç', 'Olgun', 'Usta', 'Yaşlı', 'Ölümsüz Arkadaş'];
  const AGE_HOURS = [0, 60, 216, 480, 840, 1200, 1800, 2160], MAX_ACTIVE = 7776000, DAILY_LIMIT = 21600;
  const BABBLE = ['Bı-bı…', 'Mmm…', 'Iıh…'];
  const LIFES = [
    'Çevresini tanıyor; korkunca güvenli bir dokunuşla sakinleşir. Henüz anlaşılır kelimeler söylemez.',
    'Kelimeleri ve oyunları öğrenir. İlgi gördükçe bağ kurar ve mutlu olur.',
    'Enerjik, oyuncu ve biraz bağımsız; en sevdiği dansları kendi seçer.',
    'Alışkanlıklarını hatırlar, çalıştığı kelimelerde ve sınavlarda ustalaşır.',
    'Meraklı bir sohbet arkadaşı; tanıyamadığı kelimeleri sorar, öğrenmeye açık.',
    'İzin verdiğinde bağlı bir yapay zekâ hizmetinden bilgi ve fikir alabilir.',
    'Bazen unutur ama kaydedilmiş deneyimleri saklar; onlardan esinlenen masallar anlatır.',
    'Öğrendiklerini, tercihlerini ve hatıralarını sürdüren kalıcı bir arkadaş simülasyonu.'
  ];
  const MILESTONES=[
    'Besle ve başını okşa.', 'Bir eğitim tamamla ve en az 3 kelime öğret.', 'Bir dansı bitir ve bir sayı oyununu tamamla.',
    'En az 5 kelime öğret ve 2 gerçek dersi tamamla.', 'En az 5 kelime öğret; 3 gerçek ders veya sorusuna 1 onay.',
    'Geçmişte %40 bağ düzeyine ulaş.', 'Beslenme, dokunma, oyun, dans ve eğitim hatırası biriktir; geçmişte %60 bağ düzeyine ulaş.'
  ];
  const stageOf = sec => AGE_HOURS.reduce((n,h,i)=>sec>=h*3600?i+1:n,1);
  const localDay = (d = new Date()) => Math.floor(Date.UTC(d.getFullYear(),d.getMonth(),d.getDate())/86400000);
  function lifeView(s, p) {
    if(!s) return {name:'Bağlanıyor…',description:'Mino’nun gelişim kaydı bekleniyor.',legacy:false,stage:0,progress:null,remaining:'',daily:''};
    if(s.growth===null||s.growth===undefined) return {name:LEGACY_LEVELS[s.level-1]||'Bilinmiyor',description:'Eski robot yazılımı: 360 günlük yaşam döngüsü için robot firmware’ini v0.9.3’e güncelle.',legacy:true,stage:0,progress:null,remaining:'',daily:''};
    const lv=Math.max(1,Math.min(8,s.level)), exact=!!p&&p.version===2&&stageOf(p.activeSeconds)===lv, sec=exact?p.activeSeconds:Math.max(AGE_HOURS[lv-1]*3600,Math.min(MAX_ACTIVE,s.growth*MAX_ACTIVE/100));
    const total=exact?Math.floor(sec/60):Math.floor(sec/3600)*60;
    const fmt=m=>Math.floor(m/60)+' sa '+(m%60)+' dk';
    const next=lv>=8?'Son aşama tamamlandı; hatıralar korunuyor.':exact&&AGE_HOURS[lv]*3600-sec<=1?'Bir sonraki evre için deneyim gerekir: '+MILESTONES[lv-1]:(exact?'':'Yaklaşık ')+fmt(Math.max(0,Math.ceil((AGE_HOURS[lv]*3600-sec)/60)))+' etkin süre hedefi → '+LEVELS[lv]+'. Deneyim: '+MILESTONES[lv-1];
    return {name:LEVELS[lv-1],description:LIFES[lv-1],legacy:false,stage:lv,progress:exact?sec/MAX_ACTIVE*100:s.growth,remaining:next,
      active:(exact?'':'Yaklaşık ')+fmt(total)+' / 2160 sa etkin süre',
      daily:exact?(p.dayOrdinal>localDay()?'Telefon tarihi kayıtlı günden önce; gelişim sürekliliği korunuyor.':fmt(Math.floor((p.dayOrdinal===localDay()?p.dailySeconds:0)/60))+' / 6 sa bugün'):'Günlük 6 saat sınırı · ayrıntılı kayıt için Bluetooth'
    };
  }
  function available(s,c) {
    if(!s||s.growth===null||s.growth===undefined) return true;
    if(s.level<2 && /^(?:dance(?:[1-8])?|game|g[123]|lesson|quiz|teach(?: .+)?|act 8)$/.test(c)) return false;
    if(s.level<6 && /^(?:ai |aiask )/.test(c)) return false;
    return true;
  }
  function memorySummary(p) {
    if(!p) return [];
    const bits=p.memoryFlags||0, out=[];
    if(p.feeds)out.push('Beslenme: '+p.feeds+' öğün');else if(bits&2)out.push('Beslenme hatırası korunuyor.');
    if(p.touches||p.pets)out.push('Dokunuş: '+p.touches+' · okşama: '+p.pets);else if(bits&1)out.push('Dokunma hatırası korunuyor.');
    if(p.rounds)out.push('Oyun: '+p.wins+'/'+p.rounds+' başarı');else if(bits&4)out.push('Oyun hatırası korunuyor.');
    if(p.like.some(x=>x!==50))out.push('Dans tercihi: '+DANCES[p.like.indexOf(Math.max(...p.like))]);else if(bits&8)out.push('Dans hatırası korunuyor.');
    if(p.lessons)out.push('Ders: '+p.lessons);else if(bits&16)out.push('Ders hatırası korunuyor.');
    if(p.interactions||p.confirmed)out.push('Etkileşim: '+p.interactions+' · onaylanan kelime: '+p.confirmed);else if(bits&32)out.push('Soru ve yanıt hatırası korunuyor.');
    if(p.version===2&&p.peakBond>0) out.push('En yüksek bağ: %'+p.peakBond);
    return out;
  }
  function personality(p,s,i){
    const out=[];
    if(s&&s.bond>=75)out.push('güvenli ve bağlı');
    else if(s&&s.bond<30)out.push('çekingen, ilgiye açık');
    if(i&&i.accuracy>=70&&i.lessons>0)out.push('derslerde başarılı');
    if(p&&p.like.some(n=>n!==50))out.push(DANCES[p.like.indexOf(Math.max(...p.like))]+' dansına düşkün');
    if(p&&p.rounds>0)out.push(p.wins*2>=p.rounds?'oyunlarda deneyimli':'oyunlarda gelişiyor');
    if(p&&p.confirmed>0)out.push('geri bildirime açık');
    return out.length?out.join(' · '):'Kişiliği birlikte geçirdiğiniz zamanla şekilleniyor.';
  }
  function memoryStory(p,variant=0){
    const lines=memorySummary(p); const v=Math.abs(Number.isFinite(variant)?Math.trunc(variant):0)%3;
    if(!lines.length)return 'Bir gün küçük bir ışık, dostluk yolculuğuna çıkmış. Henüz yazılmamış anılarını cebinde taşıyor; ilk macerasını sabırla beklemiş.';
    const facts=[];
    if(p.feeds>0)facts.push('birlikte geçirilen '+p.feeds+' öğünü birer küçük fener gibi');
    if(p.pets>0)facts.push(p.pets+' okşamayı yumuşak bir rüzgâr gibi');
    if(p.rounds>0)facts.push(p.rounds+' oyunu renkli taşlar gibi');
    if(p.lessons>0)facts.push(p.lessons+' dersi parlayan yıldızlar gibi');
    if(p.like.some(x=>x!==50))facts.push(DANCES[p.like.indexOf(Math.max(...p.like))]+' dansının ritmini çalan bir çan gibi');
    if(p.interactions>0)facts.push(p.interactions+' etkileşimi küçük kıvılcımlar gibi');
    const middle=facts.length?facts.slice(v%facts.length).concat(facts.slice(0,v%facts.length)).slice(0,3).join(', ')+' hayal etmiş.':'dostlukta biriktirdiği küçük izleri hatırına dizmiş.';
    return ['Hayalî bir bahçede Mino, anılarını tohumlara dönüştürmüş; ','Hayalî bir gece yolculuğunda Mino, eski defterini açmış; ','Hayalî bir adada Mino, tahta köprüsünden geçerken geçmişi düşünmüş; '][v]+middle+' En değerli hazinenin sabırla geçirilen zaman olduğunu anlatmış.';
  }
  function curiosity(p,i,turn=0){
    const q=['Bugün öğrendiğin en ilginç şey neydi?','Sence iyi bir arkadaşlığı ne güçlendirir?','Bana yeni bir kelime öğretmek ister misin?','Birlikte hangi küçük keşfe çıkalım?'];
    if(p&&p.rounds)q.push('Bir sonraki oyunda nasıl daha iyi düşünebilirim?');
    if(i&&i.lessons)q.push('Öğrendiğimiz kelimeleri hangi yeni durumda kullanalım?');
    if(p&&p.like.some(n=>n!==50))q.push('Sevdiğimiz dansı değiştirecek yeni bir ritim düşünür müsün?');
    return q[Math.abs(Math.trunc(turn)||0)%q.length];
  }
  const MIN_KNOWN = 3;

  function check(b, n) { let c = 0x5A; for (let i = 0; i < n; i++) c = (((c << 1) | (c >> 7)) ^ b[i]) & 255; return c; }
  function unpack(p) {                                        // PackBits; bozuk veri icin null
    const out = new Uint8Array(PIC); let o = 0;
    for (let i = 0; i < p.length;) {
      const h = p[i++];
      if (h < 128) { const n = h + 1; if (i + n > p.length || o + n > PIC) return null; for (let k = 0; k < n; k++) out[o++] = p[i++]; }
      else { const n = h - 126; if (i >= p.length || o + n > PIC) return null; out.fill(p[i++], o, o + n); o += n; }
    }
    return o === PIC ? out : null;
  }
  function fromHex(s) {
    if (typeof s !== 'string' || s.length % 2 || s.length > 2 * (PIC_HEAD + PACKED_MAX) || /[^0-9a-f]/i.test(s)) return new Uint8Array(0);
    const n = s.length >> 1, b = new Uint8Array(n); for (let i = 0; i < n; i++) b[i] = parseInt(s.substr(i * 2, 2), 16); return b;
  }
  const s8 = v => v > 127 ? v - 256 : v;
  function lit(screen, x, y) { return (screen[(y >> 3) * 128 + x] >> (y & 7)) & 1; }

  /* Robotun telefondaki yansimasi. Paketleri dogrular; eksigi gorur ama istemez (isteyen: Session). */
  class Mirror {
    constructor() { this.onEvent = null; this.onPicture = null; this.reset(); }
    reset() {
      this.state = null; this.info = null; this.screen = new Uint8Array(PIC); this.picId = 0; this.picTry = null;
      this.last = null; this.stateAt = 0; this.moveAt = 0; this.picMoveAt = 0; this.gap = false; this.torn = false; this.bad = 0; this.packets = 0;
    }
    feed(b, now) {
      this.packets++;
      const t = b[0];
      if (t === 83) return this.takeState(b, now);
      if (t === 69) return this.takeEvent(b, now);
      if (t === 73) return this.takeInfo(b);
      if (t === 80) return this.takePart(b, now);
      this.bad++; return '';
    }
    takeState(b, now) {
      if (b.length !== 20 || check(b, 19) !== b[19]) { this.bad++; return ''; }
      this.state = { seq: b[1], mood: b[2], pan: s8(b[3]) / 2, tilt: s8(b[4]) / 2, flags: b[5], activity: b[6], detail: b[7], label: b[8], food: b[9], bond: b[10], energy: b[11],
        game: b[12], wins: b[13] | b[14] << 8, level: b[15], pic: b[16], head: b[17], growth:b[18]>=1&&b[18]<=101?b[18]-1:null };
      this.stateAt = now;
      // Robot yeniden basladiysa olay numarasi geriye gider; halkadan uzaksa yeni bir baslangic kabul edilir.
      if (this.last !== null && ((b[17] - this.last) & 255) > RING) this.last = b[17];
      return 'S';
    }
    takeInfo(b) {
      if (b.length !== 20) { this.bad++; return ''; }
      this.info = { counts: Array.from(b.slice(1, 17)), level: b[17] & 15, favourite: b[17] >> 4, lessons: b[18], accuracy: b[19] };
      return 'I';
    }
    takeEvent(b, now) {
      if (b.length !== 7 || check(b, 6) !== b[6]) { this.bad++; return ''; }
      if (this.last !== null) {
        const step = (b[1] - this.last) & 255;
        if (step === 0 || step > 128) return '';              // zaten alinmis
        if (step > 1) { this.gap = true; return ''; }          // arada eksik var: sirayi bozma, yeniden istenecek
      }
      this.last = b[1]; this.gap = false; this.moveAt = now;
      if (this.onEvent) this.onEvent({ seq: b[1], type: b[2], label: b[3], a: b[4], b: b[5], at: now });
      return 'E';
    }
    takePart(b, now) {
      const id = b[1], part = b[2], parts = b[3];
      const reject = malformed => { if (malformed) this.bad++; this.picTry = null; this.torn = true; return ''; };
      // Parca basligi ve PackBits'in ust siniri: kusurlu baslik bellek sisiremez.
      if (b.length <= PIC_HEAD || b.length > PIC_HEAD + PACKED_MAX || !id || !parts || parts > MAX_PARTS || part >= parts || (parts > 1 && b.length > 120)) return reject(true);
      // MTU degisimi veya pic istegi ayni kimlikle yeni bir parca-0 baslatabilir.
      if (part === 0) { this.picTry = { id, next: 0, parts, check: b[4], data: [] }; this.torn = false; }
      const p = this.picTry;
      if (!p || p.id !== id) return reject(false);
      if (p.parts !== parts || p.check !== b[4]) return reject(true);
      if (part < p.next) return ''; // yinelenen parca ilerleme sayilmaz
      if (part !== p.next) return reject(false);
      if (p.data.length + b.length - PIC_HEAD > PACKED_MAX) return reject(true);
      for (let i = PIC_HEAD; i < b.length; i++) p.data.push(b[i]);
      p.next++; this.picMoveAt = now;
      if (p.next < parts) return '';
      this.picTry = null;
      const s = unpack(p.data);
      if (!s || check(s, PIC) !== p.check) return reject(true);
      // Son tam ve dogrulanmis kare asla yarim/bozuk kareyle degistirilmez.
      const changed = !this.picId || !s.every((v, i) => v === this.screen[i]);
      this.picId = id; this.torn = false;
      if (changed) { this.screen = s; if (this.onPicture) this.onPicture(s); }
      return 'P';
    }
    has(flag) { return !!(this.state && this.state.flags & flag); }
  }

  /* Oturum: baglan, nabiz at, eksigi iste, kopani anla. Zaman disaridan verilir; boylece testte sanal saatle calisir.
     pipe.send(komut) her komut icin bir kez cagrilir; sonuc acked(true|false) ile gelir. */
  const PING_MS = 2500, ASK_MS = 500, WEAK_MS = 3500, DEAD_MS = 11000, ACK_MS = 6000;
  class Session {
    constructor(pipe) { this.pipe = pipe; this.mirror = new Mirror(); this.on = false; this.queue = []; this.clear(); }
    clear() { this.queue.length = 0; this.busy = null; this.busyAt = 0; this.sentAt = -1e9; this.askAt = -1e9; this.linkAt = -1e9; this.openAt = 0; this.weak = false; this.dead = false; this.lostSince = 0; this.failed = 0; }
    open(now, fresh) {
      this.clear(); if (fresh) this.mirror.reset();
      this.mirror.picTry = null; this.mirror.torn = false; this.mirror.picMoveAt = now; this.mirror.stateAt = 0; this.openAt = now; this.on = true;
      this.push('link', true); this.linkAt = now; this.flush(now);
    }
    close() { this.on = false; this.clear(); }
    get live() { return this.on && !!this.mirror.stateAt && !this.weak; }
    push(c, first) { if (this.queue.indexOf(c) >= 0 && /^(link|ping|pic|evt)/.test(c)) return; if (first) this.queue.unshift(c); else this.queue.push(c); }
    /* Kullanicinin komutu. Kuyruk doluysa reddeder: dakikalar once basilmis bir dugme sonradan calismasin. */
    command(c, now) {
      if (!this.on || this.queue.length >= 6) return false;
      this.queue.push(c); this.flush(now); return true;
    }
    flush(now) {
      if (!this.on || this.busy || !this.queue.length) return;
      const c = this.queue.shift(); this.busy = c; this.busyAt = this.sentAt = now; this.pipe.send(c);
    }
    acked(ok, now) {
      const c = this.busy; this.busy = null;
      if (!ok && c) { this.failed++; if (/^(link|evt|pic)/.test(c)) this.askAt = this.linkAt = now; }
      this.flush(now);
    }
    tick(now) {
      if (!this.on) return;
      const m = this.mirror, s = m.state, heard = m.stateAt || this.openAt;
      if (this.busy && now - this.busyAt > ACK_MS) { this.busy = null; this.failed++; }
      this.weak = now - heard > WEAK_MS;
      if (now - heard > DEAD_MS) { if (!this.dead) { this.dead = true; if (this.pipe.dead) this.pipe.dead(); } return; }
      if ((!m.stateAt || this.weak || !m.has(F.LINK)) && now - this.linkAt > 2000) { this.linkAt = now; this.push('link', true); }
      else if (s && m.stateAt) {
        const behind = m.last === null ? 0 : (s.head - m.last) & 255;
        const eventMissing = m.gap || (behind > 0 && behind <= RING);
        const pictureMissing = m.torn || !!m.picTry || (!!s.pic && s.pic !== m.picId);
        // Ekran parcalari ile olaylarin ilerlemesi ayri zamanlanir; surekli olay
        // trafigi kayip ekrani gizlemez, yavas ama ilerleyen BLE karesi de kesilmez.
        if (!eventMissing && !pictureMissing) this.lostSince = 0; else if (!this.lostSince) this.lostSince = now;
        const eventQuiet = now - Math.max(m.moveAt, this.lostSince) > 400;
        const pictureQuiet = now - Math.max(m.picMoveAt, this.lostSince) > 400;
        if (now - this.askAt > ASK_MS) {
          if (eventMissing && m.last !== null && (m.gap || eventQuiet)) { this.askAt = now; this.push('evt ' + m.last, true); }
          else if (pictureMissing && pictureQuiet) { this.askAt = now; this.push('pic', true); }
        }
      }
      if (now - this.sentAt > PING_MS) this.push('ping');
      this.flush(now);
    }
  }

  /* Wi-Fi hatti: ayni oturumu HTTP uzerinden yurutur. post(yol, alanlar) -> Promise({code, body}); code 0 = ulasilamadi. */
  const POLL_MS = 110, SPACING_MS = 270;
  class WifiPipe {
    constructor(post) { this.post = post; this.session = null; this.wait = null; this.flying = false; this.pollAt = -1e9; this.cmdAt = -1e9; this.on = false; this.trouble = ''; this.run = 0; }
    start(session) { this.session = session; this.wait = null; this.flying = false; this.on = true; this.trouble = ''; this.run++; }
    stop() { this.on = false; this.wait = null; this.run++; }
    send(c) { this.wait = c; }
    tick(now, clock) {
      if (!this.on || this.flying) return;
      const c = this.wait, inner = /^(link|unlink|ping)$/.test(c || '');
      if (c && /^(evt |pic$)/.test(c)) { this.wait = null; if (c === 'pic') this.session.mirror.picId = 0; this.pollAt = -1e9; this.session.acked(true, now); return; }   // yoklama zaten eksigi getirir
      if (c && (inner || now - this.cmdAt >= SPACING_MS)) {
        if (!inner) this.cmdAt = now;
        this.wait = null; this.fly('/cmd', { cmd: c }, clock, r => {
          if (r.code === 429 && /Biraz bekle$/.test(r.body) && !/PIN/.test(r.body)) { this.wait = c; this.cmdAt = clock(); return; }
          this.session.acked(r.code === 200, clock());
        });
      } else if (now - this.pollAt >= POLL_MS) {
        this.pollAt = now; const m = this.session.mirror;
        this.fly('/live', { e: m.last === null ? '' : String(m.last), p: String(m.picId) }, clock, r => { if (r.code === 200) for (const l of r.body.split(/[\n~]/)) if (l) m.feed(fromHex(l), clock()); });
      }
    }
    fly(path, args, clock, done) {
      this.flying = true; const run = this.run;
      this.post(path, args).then(r => r, () => ({ code: 0, body: '' })).then(r => {
        if (run !== this.run) return;
        this.flying = false;
        this.trouble = r.code === 403 ? 'pin' : r.code === 429 && /PIN/.test(r.body) ? 'kilit' : r.code === 404 ? 'eski' : r.code === 0 ? 'yok' : '';
        done(r);
      });
    }
  }

  /* Ekrandaki basa dokunma. Sureler robottaki dokunmatik ile aynidir (behavior.h, config.h); kaydirmak "oksama"dir. */
  const TAP_GAP = 320, HOLD_SLEEP = 850, HOLD_OFF = 8000;
  class Gesture {
    constructor(onCode) { this.onCode = onCode; this.pressed = false; this.taps = 0; this.path = 0; this.sent = false; this.upAt = 0; this.downAt = 0; }
    down(x, y, now) { this.pressed = true; this.sent = false; this.path = 0; this.x = x; this.y = y; this.downAt = now; }
    move(x, y, now, size) {
      if (!this.pressed || this.sent) return;
      this.path += Math.hypot(x - this.x, y - this.y); this.x = x; this.y = y;
      if (this.path > size * 0.45) { this.taps = 0; this.sent = true; this.onCode('stroke'); }
    }
    up(now) {
      if (!this.pressed) return; this.pressed = false;
      if (this.sent) return;
      if (now - this.downAt >= HOLD_SLEEP) { this.taps = 0; this.onCode('t3'); return; }
      if (this.taps < 3) this.taps++; this.upAt = now;
    }
    cancel() { this.pressed = false; this.taps = 0; }
    held(now) { return this.pressed && !this.sent && now - this.downAt >= HOLD_SLEEP ? Math.min(1, (now - this.downAt - HOLD_SLEEP) / (HOLD_OFF - HOLD_SLEEP)) : 0; }
    tick(now) {
      if (this.pressed && !this.sent && now - this.downAt >= HOLD_OFF) { this.sent = true; this.taps = 0; this.onCode('t5'); }
      if (!this.pressed && this.taps && now - this.upAt >= TAP_GAP) { const t = this.taps; this.taps = 0; this.onCode(t === 1 ? 't1' : t === 2 ? 't2' : 't4'); }
    }
  }

  const word = l => WORDS[l] || '';
  const quote = l => '“' + word(l) + '”';
  /* Olay -> yazi. who: 'sen' (sesli komut), 'mino' (robot konustu), 'olay' (oldu), 'ders'. big: basin altinda buyuk gosterilir. */
  function tell(e, name, legacy = false) {
    const n = name || 'Mino';
    switch (e.type) {
      case E.HEARD: return { who: 'sen', text: quote(e.label) + ' dedin', note: 'Sesli komut · %' + e.a + ' benziyor', big: true };
      case E.UNSURE: return { who: 'sen', text: quote(e.label) + ' mi dedin?', note: 'Emin olamadı · %' + e.a, big: true };
      case E.UNKNOWN: return { who: 'sen', text: 'Bir şey söyledin ama tanıyamadı', note: e.label ? 'En yakını: ' + word(e.label) + ' · %' + e.a : 'Önce kelimeyi öğret', big: true };
      case E.QUIET: return { who: 'sen', text: 'Sesin az geldi, biraz daha yüksek söyle', note: 'Ses algılandı' };
      case E.LOUD: return { who: 'sen', text: 'Sesin çok yüksek geldi, biraz uzaklaş', note: 'Ses algılandı' };
      case E.SAY: return { who: 'mino', text: SAYS[e.label] || BABBLE[e.label-17] || '', note: e.label>=17&&e.label<=19?n+' anlamsız ses çıkardı':n+' konuştu', big: true };
      case E.ACTION: return { who: 'olay', text: n + ' ' + (DOES[e.label] || 'tepki verdi') };
      case E.TOUCH: {
        const from = e.a === 1 ? 'Ekrandan ' : e.a === 2 ? 'Uygulamadan ' : 'Robotun başına ';
        const what = e.a === 2 ? 'sevdin' : ['', 'dokundun', 'iki kez dokundun', 'uzun dokundun', 'üç kez dokundun', 'basılı tuttun'][e.label] || 'dokundun';
        return { who: 'olay', text: from + what };
      }
      case E.LEARNED: return { who: 'ders', text: quote(e.label) + ' öğrenildi', note: e.a + ' örnek' + (e.a < MIN_KNOWN ? ' · ' + (MIN_KNOWN - e.a) + ' tane daha gerek' : '') };
      case E.REPEAT: return { who: 'ders', text: quote(e.label) + ' farklı geldi, bir daha söyle' };
      case E.QUIZ: return { who: 'ders', text: quote(e.label) + (e.a ? ' doğru!' : ' tanınamadı, bunu da öğrendi'), note: 'Sınav' };
      case E.LESSON: return { who: 'ders', text: 'Ders bitti: ' + e.a + '/' + e.b + ' doğru', note: 'Seviye: ' + ((legacy?LEGACY_LEVELS:LEVELS)[e.label - 1] || '') };
      case E.DANCE: return { who: 'olay', text: (DANCES[e.label] || 'Dans') + ' dansı başladı' };
      case E.LIKED: return { who: 'olay', text: (DANCES[e.label] || 'Dans') + ' dansını sevdiğini anladı', note: 'Beğeni ' + e.a + '/100' };
      case E.ANSWER: return { who: 'sen', text: e.a === 1 ? 'Evet, ' + quote(e.label) + ' dedin; öğrendi' : e.a === 2 ? 'Yanıt gelmedi, hiçbir şey öğrenmedi' : 'Hayır dedin, hiçbir şey öğrenmedi' };
      case E.LINK: return { who: 'olay', text: n + ' uygulamaya bağlandı, sevindi' };
      case E.UNLINK: return { who: 'olay', text: e.a ? 'Bağlantı koptu, beklemeye geçti' : 'Uygulama kapandı, beklemeye geçti' };
      case E.SLEEP: return { who: 'olay', text: e.a ? n + ' beklemede uyuyor' : n + ' uyuyor' };
      case E.WAKE: return { who: 'olay', text: n + ' uyandı' };
      case E.OFF: return { who: 'olay', text: n + ' kapandı' };
      case E.ON: return { who: 'olay', text: n + ' açıldı' };
      case E.GROWTH: return { who:'mino', text:n+' yeni yaşam evresine geçti: '+(LEVELS[e.label-1]||'Yeni evre'), note:'Birlikte geçirilen etkin zaman', big:true };
    }
    return null;
  }
  /* Basin altindaki tek satirlik durum. */
  function caption(m, name) {
    const s = m.state, n = name || 'Mino';
    if (!s) return '';
    if (s.flags & F.OFF) return n + ' kapalı · uyandırmak için dokun';
    if (s.activity === A.HELLO) return n + ' uyanıyor';
    if (s.activity === A.BYE) return 'Üzgün üzgün el sallıyor';
    if (s.flags & F.SLEEP) return s.flags & F.STANDBY ? 'Beklemede, uyuyor' : 'Uyuyor · uyandırmak için dokun';
    if (s.flags & F.HEAR) return 'Seni dinliyor…';
    if (s.activity === A.DANCE) return (DANCES[s.detail] || 'Dans') + ' dansı';
    if (s.activity === A.LESSON) return s.label < 16 ? 'Ders: ' + quote(s.label) : 'Ders zamanı';
    if (s.activity === A.ASK) return quote(s.label) + ' mi dedin? 1 dokun: evet, 2 dokun: hayır';
    if (s.activity === A.MENU) return 'Menü açık · 1 dokun: sonraki, 2 dokun: seç';
    if (s.activity === A.TOUR) return 'Yüz gösterisi: ' + (MOOD_NAMES[s.detail] || '');
    if (s.activity === A.TEACH) return quote(s.label) + ' için dinliyor: 1 saniye bekle, söyle';
    if (s.activity === A.WEATHER) return 'Hava durumunu gösteriyor';
    if (s.flags & F.SPEAK) return s.growth!==null&&s.growth!==undefined&&s.level===1?'Anlamsız sesler çıkarıyor':'Konuşuyor';
    return MOOD_NAMES[s.mood] || '';
  }
  const bytes = s => typeof TextEncoder !== 'undefined' ? new TextEncoder().encode(s).length : unescape(encodeURIComponent(s)).length;
  // Same UTF-8/name policy as firmware Protocol::validName.
  function validName(s) {
    if(typeof s !== 'string') return false;
    for(const ch of s) {
      const cp=ch.codePointAt(0);
      if(cp<32||(cp>=0x7f&&cp<=0x9f)||cp===124||(cp>=0xd800&&cp<=0xdfff)||
         cp===0x061c||cp===0x200e||cp===0x200f||(cp>=0x2028&&cp<=0x202e)||(cp>=0x2066&&cp<=0x2069)||cp===0xfeff)return false;
    }
    return bytes(s)<=20;
  }
  const decimal=(v,max)=>/^(0|[1-9][0-9]{0,2})$/.test(String(v))&&Number(v)<=max;
  function ipv4(h) {
    const a=String(h).split('.');if(a.length!==4||a.some(v=>!decimal(v,255)))return null;
    return a.map(Number);
  }
  /* Yerel ag adresi: 10.x, 192.168.x, 172.16-31.x; istege bagli :port */
  function localAddress(h) {
    const m = /^([0-9.]+)(?::([1-9][0-9]{1,4}))?$/.exec(String(h).trim()); if (!m) return '';
    const n=ipv4(m[1]);if(!n||(m[2]&&Number(m[2])>65535))return '';
    return n[0] === 10 || (n[0] === 192 && n[1] === 168) || (n[0] === 172 && n[1] >= 16 && n[1] <= 31) ? m[0] : '';
  }
  function parseProfileWire(v) {
    if(typeof v!=='string'||!/^(?:[A-Za-z0-9_-]{104}|[A-Za-z0-9_-]{120})$/.test(v))return null;
    try{
      const raw=atob(v.replace(/-/g,'+').replace(/_/g,'/')), b=Uint8Array.from(raw,x=>x.charCodeAt(0));
      if(!((b.length===78&&b[0]===1)||(b.length===90&&b[0]===2)))return null;
      let end=21;for(let i=1;i<21;i++){if(b[i]===0){end=i;break;}}
      if(end===1||b.slice(end,21).some(x=>x!==0))return null;
      // Strict decode: decodeURIComponent rejects invalid UTF-8 including surrogates and overlong encodings.
      const encoded=Array.from(b.slice(1,end),x=>'%'+x.toString(16).padStart(2,'0')).join('');
      if(!validName(decodeURIComponent(encoded)))return null;
      if(b.slice(21,25).some(x=>x>100)||b[25]>7)return null;
      const wins=b[26]+256*b[27],rounds=b[28]+256*b[29];if(rounds>999||wins>rounds)return null;
      if(b.slice(50,58).some(x=>x<10||x>100))return null;
      let bit=0;const five=()=>{let x=0;for(let i=0;i<5;i++,bit++)if(b[58+(bit>>3)]&(1<<(bit&7)))x|=1<<i;return x;};
      for(let i=0;i<16;i++){if(five()>five())return null;}
      const d=new DataView(b.buffer); const u16=n=>d.getUint16(n,true), u32=n=>d.getUint32(n,true);
      const p={version:b[0],name:decodeURIComponent(encoded),food:b[21],energy:b[22],bond:b[23],volume:b[24],flags:b[25],wins,rounds,interactions:u32(30),touches:u32(34),feeds:u32(38),pets:u32(42),lessons:u16(46),confirmed:u16(48),like:Array.from(b.slice(50,58)),activeSeconds:0,memoryFlags:0,peakBond:0,dayOrdinal:0,dailySeconds:0};
      if(b[0]===2){
        Object.assign(p,{activeSeconds:u32(78),memoryFlags:b[82],peakBond:b[83],dayOrdinal:u32(84),dailySeconds:u16(88)});
        if(p.activeSeconds>MAX_ACTIVE||p.memoryFlags>63||p.peakBond>100||(p.dayOrdinal!==0&&(p.dayOrdinal<20000||p.dayOrdinal>60000))||p.dailySeconds>DAILY_LIMIT||p.dailySeconds>p.activeSeconds||(p.dayOrdinal===0&&p.dailySeconds>0))return null;
      }
      return p;
    }catch(_){return null;}
  }
  const validProfileWire = v=>!!parseProfileWire(v);
  function mergeProfileGrowth(source,other) {
    // Source owns ordinary preferences/stats, neither side can roll back life progress or memory.
    const a=parseProfileWire(source),b=parseProfileWire(other);
    if(!a||a.version!==2||!b||b.version!==2)return source;
    const raw=Uint8Array.from(atob(source.replace(/-/g,'+').replace(/_/g,'/')),c=>c.charCodeAt(0)),d=new DataView(raw.buffer);
    d.setUint32(78,Math.max(a.activeSeconds,b.activeSeconds),true);
    raw[82]=a.memoryFlags|b.memoryFlags;raw[83]=Math.max(a.peakBond,b.peakBond);
    d.setUint32(84,Math.max(a.dayOrdinal,b.dayOrdinal),true);
    d.setUint16(88,a.dayOrdinal===b.dayOrdinal?Math.max(a.dailySeconds,b.dailySeconds):a.dayOrdinal>b.dayOrdinal?a.dailySeconds:b.dailySeconds,true);
    return btoa(String.fromCharCode(...raw)).replace(/\+/g,'-').replace(/\//g,'_');
  }
  function restoreProfileWire(source,other){
    const a=parseProfileWire(source),b=parseProfileWire(other);
    // Reject legacy import over a full lifecycle. Never manufacture experience by summing files.
    if(!a||(b&&a.version<b.version))return '';
    const wire=mergeProfileGrowth(source,other);if(!b)return wire;
    const raw=Uint8Array.from(atob(wire.replace(/-/g,'+').replace(/_/g,'/')),c=>c.charCodeAt(0)),d=new DataView(raw.buffer);
    d.setUint16(26,Math.max(a.wins,b.wins),true);d.setUint16(28,Math.max(a.rounds,b.rounds),true);
    for(const [idx,key] of [[30,'interactions'],[34,'touches'],[38,'feeds'],[42,'pets']])d.setUint32(idx,Math.max(a[key],b[key]),true);
    for(const [idx,key] of [[46,'lessons'],[48,'confirmed']])d.setUint16(idx,Math.max(a[key],b[key]),true);
    const out=btoa(String.fromCharCode(...raw)).replace(/\+/g,'-').replace(/\//g,'_');
    return validProfileWire(out)?out:'';
  }
  function canPushProfile(source, remote, mtu){
    const a=parseProfileWire(source), b=parseProfileWire(remote);
    if(!a||!b)return 'Taşınabilir profil hazır değil.';
    if(a.version!==b.version)return 'Yaşam kaydını kaybetmemek için önce iki cihazı v0.9.3’e güncelle.';
    if(mtu<(a.version===2?135:119))return 'Bluetooth paket boyutu yetersiz. Yeniden bağlan.';
    return '';
  }
  function parseSettings(v) {
    const a = String(v).split('|');
    if(a.length!==9||!a[0]||!validName(a[0])||!decimal(a[1],100)||!decimal(a[2],100)||
       !decimal(a[3],1)||!decimal(a[4],1)||(a[5]!=='-'&&!ipv4(a[5]))||
       !['off','AP','STA','connecting'].includes(a[6])||!decimal(a[7],32)||!decimal(a[8],32))return null;
    return { name:a[0],bond:+a[1],volume:+a[2],playful:a[3]==='1',online:a[4]==='1',ip:a[5],mode:a[6],hey:+a[7],unknown:+a[8] };
  }
  function settingsCommand(s) {
    const name=String(s.name).trim()||'MINO';
    if(!validName(name))return {error:'Robot adı geçerli UTF-8 olmalı, en çok 20 bayt; denetim karakterleri kullanma.'};
    if(!decimal(s.bond,100)||!decimal(s.volume,100)||typeof s.playful!=='boolean'||typeof s.online!=='boolean')return {error:'Ayar değeri geçersiz.'};
    return {cmd:'config '+name+'|'+s.bond+'|'+s.volume+'|'+(s.playful?1:0)+'|'+(s.online?1:0)};
  }
  function joinCommand(ssid, pass) {
    const n = bytes(ssid), k = bytes(pass);
    if (n < 1 || n > 32 || k > 63 || (k > 0 && k < 8) || /[\r\n]/.test(ssid + pass)) return { error: 'Ağ adı 1–32, parola boş ya da 8–63 karakter olmalı.' };
    return { cmd: 'join ' + ssid + '\n' + pass };
  }
  return { PIC, RING, F, A, E, KEYS, WORDS, SAYS, DOES, MOODS, MOOD_NAMES, DANCES, LEVELS, LEGACY_LEVELS, AGE_HOURS, MAX_ACTIVE, DAILY_LIMIT, LIFES, MILESTONES, BABBLE, MIN_KNOWN, PING_MS, TAP_GAP, HOLD_SLEEP, HOLD_OFF,
    check, unpack, fromHex, lit, Mirror, Session, WifiPipe, Gesture, tell, caption, bytes, validName, validProfileWire, parseProfileWire, mergeProfileGrowth, restoreProfileWire, canPushProfile, stageOf, localDay, lifeView, available, memorySummary, memoryStory, personality, curiosity, localAddress, parseSettings, settingsCommand, joinCommand };
});

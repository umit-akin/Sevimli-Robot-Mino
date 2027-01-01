/* Mino uygulamasinin ekrani. Protokol mino.js, bas bas.js, Bluetooth ve ag MainActivity.java icindedir. */
(function () {
  'use strict';
  const M = window.Mino, $ = id => document.getElementById(id), now = () => performance.now(), { E, F, A } = M;
  let windowAwake=null;
  let VERSION='0.9.7'; // Browser preview fallback; Android reports the actual installed package version.
  try{const v=window.MinoNative&&typeof window.MinoNative.version==='function'?window.MinoNative.version():'';if(/^\d+\.\d+\.\d+$/.test(v))VERSION=v;}catch(_){}
  const native = window.MinoNative ? { post: m => window.MinoNative.post(JSON.stringify(m)), load: () => window.MinoNative.load(), pairedId: () => typeof window.MinoNative.pairedId==='function'?window.MinoNative.pairedId():'' } : null;
  let port = native, demo = null, kind = '', wanted = false, stage = 'off', tries = 0, retry = 0, writeId = 0, headAtOpen = null, settings = null, prefs = { pin: '', keep: false, ip: '192.168.4.1', lat: '', lon: '', url: '', last: '', virtualProfile: '', legacyProfile: '', virtualModels: '', accessories: '', pendingUpdate: '', pendingFirmware: '', pendingFirmwareRobot: '', pendingFirmwareProfile: '' };
  const httpWait = new Map(); let httpId = 1;
  try {
    const stored=JSON.parse((native?native.load():localStorage.getItem('mino-v090'))||'{}');
    if(stored&&typeof stored==='object')for(const k of Object.keys(prefs)){if(typeof stored[k]===typeof prefs[k])prefs[k]=stored[k];}
    prefs.pin='';prefs.keep=false;if(prefs.last==='wifi')prefs.last='';
    if(!M.localAddress(prefs.ip))prefs.ip='192.168.4.1';
    if(!M.validProfileWire(prefs.virtualProfile))prefs.virtualProfile='';
    if(!M.validProfileWire(prefs.legacyProfile)||M.parseProfileWire(prefs.legacyProfile).version!==1)prefs.legacyProfile='';
    if(!/^[0-9a-f]{16416}$/.test(prefs.virtualModels))prefs.virtualModels='';
  }catch(_){ /* bozuk kayit: varsayilan */ }

  // --- Oturum ve hatlar ---
  const blePipe = { send: c => port.post({ op: 'write', id: ++writeId, text: c }), dead: () => lost('Robottan ses yok') };
  const session = new M.Session(blePipe), mirror = session.mirror;
  const http = (o) => new Promise(res => {
    if(!native||httpWait.size>=8){res({code:0,err:!native?'Android ağ köprüsü yok':'Ağ istekleri yoğun'});return;}
    const id=httpId++,timer=setTimeout(()=>{if(httpWait.delete(id))res({code:0,err:'Ağ zaman aşımı'});},Math.max(1000,Math.min(30000,Number(o.timeout)||5000))+1000);
    httpWait.set(id,{res,timer});native.post(Object.assign({op:'http',id},o));
  });
  const form = a => Object.keys(a).map(k => encodeURIComponent(k) + '=' + encodeURIComponent(a[k])).join('&');
  const wifi = new M.WifiPipe((path, args) => http({ url: 'http://' + prefs.ip + path, method: 'POST', type: 'application/x-www-form-urlencoded', body: form(Object.assign({ pin: prefs.pin }, args)), timeout: 2500 }).then(r => ({ code: r.code || 0, body: r.body || '' })));
  wifi.dead = () => { if (wanted && kind==='wifi') lost('Robota ulaşılamıyor'); };

  // Local profile is independent of the optional remembered Bluetooth PIN.
  let stopSave=Promise.resolve();
  let syncPhase = '', profileWait = null, profileId = 0, epoch = 0, demoSaving = false, switching = false, lastProfileAt = 0, offered = false, nativeMtu = 23, activeProfileWire='', remoteWire='', lastDaySent=0, lastDayAt=-1e9, lastClockAt=-1e9, resumeKind='', curiosityTurn=0, storyTurn=0;
  const sleep = ms => new Promise(r => setTimeout(r, ms));
  const validWire=M.validProfileWire;
  function save() { const s = Object.assign({}, prefs); s.pin='';s.keep=false; if (native) native.post({ op: 'save', data: JSON.stringify(s) }); else try { localStorage.setItem('mino-v090', JSON.stringify(s)); } catch (_) {} }
  function remember(v) {
    const p=M.parseProfileWire(v);if(!p)return;
    activeProfileWire=v;
    const local=M.parseProfileWire(prefs.virtualProfile);
    if(p.version===1&&local&&local.version===2){if(v!==prefs.legacyProfile){prefs.legacyProfile=v;save();}return;}
    const merged=M.mergeProfileGrowth(v,prefs.virtualProfile);
    if(merged!==prefs.virtualProfile){prefs.virtualProfile=merged;save();}
  }
  function dayTick(){
    const s=mirror.state, d=M.localDay(), t=now();
    if(stage!=='on'||!session.on||!s||switching||fwFlashing||fwPendingHere())return;
    if(kind==='ble'&&['pending','choose','transfer'].includes(syncPhase))return;
    if(t-lastClockAt>30000){
      const date=new Date(), hhmmss=[date.getHours(),date.getMinutes(),date.getSeconds()].map(x=>String(x).padStart(2,'0')).join('');
      if(session.command('clock '+hhmmss,t))lastClockAt=t;
    }
    if(s.growth===null||s.growth===undefined||d<20000||d>60000)return;
    if(d!==lastDaySent||t-lastDayAt>30000){if(session.command('day '+d,t)){lastDaySent=d;lastDayAt=t;}}
  }
  function rememberModels(v){if(typeof v==='string'&&/^[0-9a-f]{16416}$/.test(v)&&v!==prefs.virtualModels){prefs.virtualModels=v;save();}}
  async function saveDemo(my){const v=await demo.snapshot(),models=await demo.models();if(my===epoch){remember(v);rememberModels(models);}}
  function pairedId(){try{return native?native.pairedId():'';}catch(_){return '';}}
  function updatePairLabel(){const id=pairedId(),label=id?'Kayıtlı robot: MINO-'+id:'Henüz eşleştirilmiş robot yok.';for(const el of ['paired-id','paired-id2'])$(el).textContent=label;}
  function pairRequest(){
    const id=($('robot-id2').value||$('robot-id').value).trim().toLowerCase().replace(/^mino-/,'');
    const code=($('pin2').value||$('pin').value).trim();
    if(!/^[0-9a-f]{12}$/.test(id)||!/^\d{6}$/.test(code)){trouble('Ekrandaki 12 karakterli robot kimliğini ve geçerli 6 rakamı gir.');show('ayar');return;}
    $('pin').value=$('pin2').value='';
    connect('ble',true,{robotId:id,code});
  }
  for(const [a,b] of [['pin','pin2'],['robot-id','robot-id2']])for(const id of [a,b])$(id).oninput=()=>{$(id===a?b:a).value=$(id).value;};
  function cancelProfile() { if (profileWait) { const p = profileWait; profileWait = null; clearTimeout(p.timer); p.resolve(''); } }
  function queryProfile() {
    if (profileWait) return Promise.resolve('');
    return new Promise(resolve => { const p = { id: ++profileId, resolve, timer: setTimeout(() => { if (profileWait === p) { profileWait = null; resolve(''); } }, 4000) }; profileWait = p; port.post({op:'profile',id:p.id}); });
  }
  function closeDialog() { if ($('sync-dialog').open) $('sync-dialog').close(); }
  function resetSync() { cancelProfile(); closeDialog(); syncPhase = ''; offered = false; remoteWire=''; }
  async function connect(k, again, pair, restoredWire) {
    if(fwFlashing){toast('Robot güncellemesi bitene kadar bağlantıyı değiştirme.');return;}
    if (switching || (k === kind && stage === 'on' && !again)) return;
    if(k==='wifi'){trouble('Wi-Fi kumandası kapalı. Güvenli Bluetooth kullan.');return;}
    if(k==='ble'&&!pair&&!pairedId()){trouble('Önce Mino’nun başına 5 saniye basıp kimlik ve kodla eşleştir.');show('ayar');return;}
    if (k !== 'demo' && !native) { trouble('Bu sayfada Bluetooth yok. APK’yı telefona kur.'); return; }
    
    switching = true; const my = ++epoch; clearTimeout(retry);
    if (kind === 'demo' && demo) { try { await saveDemo(my); } catch (_) {} }
    else if (kind === 'ble' && syncPhase === 'active' && stage === 'on' && !profileWait) { const v=await queryProfile();if(my===epoch)remember(v); }
    if (my !== epoch) return;
    if(restoredWire){const merged=M.restoreProfileWire(restoredWire,prefs.virtualProfile);if(!merged){switching=false;throw Error('Yedek daha yeni yaşam kaydı üzerine yüklenemez.');}backupExpected=merged;prefs.virtualProfile=merged;save();backupStatus('Yedek telefona kaydedildi; Sanal Mino yeniden açılıyor.');}
    const previous = port; const oldKind = kind;
    resetSync(); wanted = false; session.close(); wifi.stop(); kind = ''; mirror.reset(); activeProfileWire='';lastDaySent=0;lastDayAt=lastClockAt=-1e9;curiosityTurn=storyTurn=0;$('life-question').textContent='Mino’nun merakını keşfet.';$('life-story').textContent='';$('life-story-speak').hidden=true;$('life-story-stop').hidden=true;$('life-speech-status').textContent='';if(native)native.post({op:'stopStory'});
    if (previous === demo && demo) await demo.leave();
    else if (previous && oldKind) previous.post({op:'close'});
    if (my !== epoch) return;
    wanted = true; kind = k; headAtOpen = null; tries = 0; settings = null; lastProfileAt = 0;
    if (k === 'demo') { await startDemo(my); if(my===epoch)switching=false; return; }
    switching = false; port = native; prefs.last = k; save();
    syncPhase = 'pending'; session.pipe = blePipe; setStage('wait', 'Mino aranıyor…'); native.post(Object.assign({op:'connect'},pair||{}));
  }
  async function startDemo(my) {
    setStage('wait','Sanal Mino açılıyor…');
    try {
      if (!demo) { const exec = await window.sanalExec(); if (!exec) throw Error(); demo = new window.SanalPort(exec, m => { if (kind === 'demo' && port === demo) receive(m); }); }
      if (my !== epoch || kind !== 'demo') return;
      demo.restoreModels = /^[0-9a-f]{16416}$/.test(prefs.virtualModels||'') ? prefs.virtualModels : ''; demo.restore = validWire(prefs.virtualProfile) ? prefs.virtualProfile : ''; port = demo; session.pipe = blePipe; port.post({op:'connect'});
      $('sync-note').textContent = 'Sanal Mino’nun deneyimi bu telefonda saklanır.';
    } catch (_) { if(my!==epoch)return; trouble('Sanal Mino açılamadı. Uygulamayı yeniden başlat.'); setStage('off'); wanted = false; }
  }
  function chooseDemo(){fwReconnectRemaining=0;prefs.last='';resumeKind='';save();connect('demo');}
  function hangup() { if (kind !== 'demo') chooseDemo(); }
  function lost(why) {
    if (!wanted || switching) return;
    if (kind === 'demo') { session.close(); setStage('off'); trouble(why); return; }
    if(kind==='ble'&&fwPendingHere()&&fwReconnectRemaining>0){
      session.close();setStage('wait','Mino yeniden başlatılıyor…');clearTimeout(retry);const my=epoch;--fwReconnectRemaining;
      retry=setTimeout(()=>{if(my===epoch&&wanted&&kind==='ble')connect('ble',true);},2500);return;
    }
    // The virtual companion is always available; preserve the latest verified profile.
    toast(why + ' · Sanal Mino’ya dönülüyor'); connect('demo');
  }
  async function offerSync() {
    if (offered || kind !== 'ble' || syncPhase !== 'pending' || switching || fwFlashing || fwPendingHere()) return;
    offered = true; const my=epoch; const remote = await queryProfile();
    if (my !== epoch || kind !== 'ble' || !wanted || switching) return;
    if (!validWire(remote)) { syncPhase = 'unavailable'; $('sync-note').textContent = 'Profil eşitlemesi kullanılamıyor. Robotun v0.9.0 yazılımını ve Bluetooth bağlantısını kontrol et.'; toast('Eşitleme için v0.9.0 robot yazılımı gerekiyor'); return; }
    remoteWire=remote;activeProfileWire=remote;
    const issue=M.canPushProfile(prefs.virtualProfile,remote,nativeMtu), old=M.parseProfileWire(remote).version===1;
    syncPhase='choose';$('sync-push').disabled=!!issue;$('sync-push').title=issue;
    $('sync-compat').textContent=old?'Eski robotun kaydı ayrı korunur. Yeni yaşam süresi ve hatıralar eski sürüme gönderilmez.':issue||'Yaşam süresi, günlük sayaç ve hatıralar iki cihazda geriye alınmaz.';
    $('sync-choose').hidden = false; $('sync-loading').hidden = true; $('sync-title').textContent = 'Mino ile eşitle';
    $('sync-dialog').showModal();
  }
  function syncCommand(c) { return session.command(c,now()); }
  async function runSync(push) {
    if (syncPhase !== 'choose' || kind !== 'ble') return;
    const my=epoch, source=prefs.virtualProfile; syncPhase='transfer';
    $('sync-choose').hidden=true; $('sync-loading').hidden=false; $('sync-title').textContent='Deneyim aktarılıyor';
    $('sync-progress').textContent=push?'Telefondan robota aktarılıyor.':'Robottan telefona aktarılıyor.';
    try {
      if(!syncCommand('syncshow')) throw Error('Kuyruk dolu');
      await sleep(1600);
      if(my!==epoch||kind!=='ble'||!wanted) return;
      if(push) {
        if(M.canPushProfile(source,remoteWire,nativeMtu))throw Error('Profil aktarımı güvenli değil.');
        const baseline=await queryProfile();if(my!==epoch||kind!=='ble'||!wanted)return;
        if(M.canPushProfile(source,baseline,nativeMtu))throw Error('Robot kaydı okunamadı.');
        const expected=M.mergeProfileGrowth(source,baseline);
        if(!syncCommand('sync '+source)) throw Error('Gönderilemedi');
        let verified=false;
        for(let i=0;i<3;i++) {
          await sleep(800);
          if(my!==epoch||kind!=='ble'||!wanted) return;
          const actual=await queryProfile();
          if(actual===expected){verified=true;remember(actual);break;}
        }
        if(!verified) throw Error('Robot kaydı doğrulanamadı; aktarım durumunu kontrol et.');
      } else {
        const actual=await queryProfile();
        if(my!==epoch||kind!=='ble'||!wanted) return;
        if(!validWire(actual)) throw Error('Robot profili okunamadı');
        remember(actual);
      }
      if(my!==epoch||kind!=='ble'||!wanted) return;
      syncCommand('syncdone'); syncPhase='active'; closeDialog(); readSoon(1200); dayTick();
      $('sync-note').textContent='Profil eşitlendi. Yeni deneyim telefonda da saklanacak.';
      $('head').classList.remove('wake-shake'); void $('head').offsetWidth; $('head').classList.add('wake-shake');
      toast('Eşitleme tamamlandı · Mino uyanıyor!');
    } catch(e) {
      if(my!==epoch||kind!=='ble') return;
      syncCommand('syncabort'); syncPhase='choose'; $('sync-title').textContent='Eşitleme doğrulanamadı';
      $('sync-choose').hidden=false; $('sync-loading').hidden=true; $('sync-note').textContent=e.message; toast(e.message);
    }
  }
  $('sync-push').onclick=()=>runSync(true); $('sync-pull').onclick=()=>runSync(false);
  $('sync-cancel').onclick=chooseDemo; $('sync-dialog').addEventListener('cancel',e=>{e.preventDefault(); if(syncPhase==='choose') chooseDemo();});
  // Stop profile polling while the choice or write verification is pending.
  setInterval(async()=>{
    if(switching||stage!=='on'||profileWait||!wanted||fwFlashing||fwPendingHere())return;
    if(kind==='demo'&&demo&&!demoSaving){demoSaving=true;const my=epoch;try{await saveDemo(my);}catch(_){}finally{demoSaving=false;}}
    else if(kind==='ble'&&syncPhase==='active'){const my=epoch;const v=await queryProfile();if(epoch===my&&syncPhase==='active')remember(v);}
  },1000);
  const realRobot = () => kind === 'ble' || kind === 'wifi';
  function setStage(s, text) {
    stage = s;
    if(realRobot()) $('stage').classList.remove('update-cheer','update-excited'); $('pill').className = s; $('pill').lastElementChild.textContent = text || (s === 'on' ? (kind === 'demo' ? 'Sanal Mino' : kind === 'wifi' ? 'Wi-Fi’de bağlı' : 'Bağlı') : 'Bağlı değil');
    $('link').textContent = s === 'on' ? (kind === 'demo' ? 'Sanal Mino’ya bağlı. Gerçek robot yok; ses ve motor çalışmaz.' : 'Mino’ya bağlı (' + (kind === 'wifi' ? 'yerel Wi-Fi' : 'şifreli Bluetooth') + ').') : text || 'Bağlı değil';
    $('hello').hidden = s === 'on'; $('virtual-banner').hidden = !(s === 'on' && kind === 'demo'); $('side').hidden = !(s === 'on' && kind === 'demo'); $('demo-training').hidden = !(s === 'on' && kind === 'demo'); $('bye').disabled = kind === 'demo' || s === 'off';
    document.querySelectorAll('[data-ble]').forEach(b => { b.disabled = kind === 'wifi'; });
    updateWindowAwake();
  }
  function updateWindowAwake(){const on=stage==='on'&&!mirror.has(F.SLEEP)&&!mirror.has(F.OFF);if(native&&on!==windowAwake){windowAwake=on;native.post({op:'awake',on});}}
  function trouble(t) { $('trouble').textContent = t; $('trouble').hidden = !t; if (t) $('link').textContent = t; }

  // --- MainActivity veya Sanal Mino'dan gelen mesajlar ---
  function receive(m) {
    const t = now();
    if (m.t === 'n') { for (const h of m.d) mirror.feed(M.fromHex(h), t); if (session.on && mirror.state && headAtOpen === null) headAtOpen = mirror.state.head; }
    else if (m.t === 'ack') { if (m.id === writeId) session.acked(!!m.ok, t); if (!m.ok && m.code === 5) trouble('Eşleştirme tamamlanmadı. Telefon sorunca aynı PIN’i gir.'); }
    else if (m.t === 'profile') { if (profileWait && m.id===profileWait.id) { const p=profileWait; profileWait=null; clearTimeout(p.timer); p.resolve(m.ok?m.text:''); } }
    else if (m.t === 'read') takeSettings(m.ok ? M.parseSettings(m.text) : null);
    else if (m.t === 'http') { const f=httpWait.get(m.id);httpWait.delete(m.id);if(f){clearTimeout(f.timer);f.res(m);} }
    else if (m.t === 'speech') $('life-speech-status').textContent=m.msg||'';
    else if (m.t === 'update') updateEvent(m);
    else if (m.t === 'firmware') {if(m.s==='dismissed'){clearFwPending();firmwareCandidate();}else firmwareEvent(m);}
    else if (m.t === 'backup') backupEvent(m);
    else if (m.t === 'insets') { const r = document.documentElement.style; r.setProperty('--top', m.top + 'px'); r.setProperty('--foot', m.bottom + 'px'); head.resize(); }
    else if (m.t === 'life') {
      if (m.s === 'stop') {
        if(kind==='ble'||kind==='wifi')resumeKind=kind;else if(kind==='demo')resumeKind='';
        const my=++epoch; resetSync(); clearTimeout(retry); session.close(); wifi.stop();
        if(kind==='demo'&&demo)stopSave=saveDemo(my).catch(()=>{}).then(()=>demo.leave());
        wanted=false;kind='';setStage('off','Beklemede');
      } else { const my=epoch;stopSave.then(()=>{if(my===epoch&&!wanted){switching=false;const target=resumeKind||'demo';resumeKind='';connect(target);}}); checkUpdate(false); }
    }
    else if (m.t === 'ble') {
      if (kind === 'wifi') return;
      if (m.s === 'ready') { if(kind==='ble'){nativeMtu=m.mtu||23;updatePairLabel();} tries = 0; session.open(t, false); readSoon(1200); }
      else if (m.s === 'closed') lost(m.msg || 'Bağlantı kesildi');
      else if (m.s === 'error') lost(m.msg || 'Bağlantı kurulamadı');
      else setStage('wait', { scan: 'Mino aranıyor…', connect: 'Bağlanıyor…', pair: 'Eşleştiriliyor: Android sorarsa ekrandaki kodu gir', prepare: 'Hazırlanıyor…' }[m.s]);
    }
  }
  window.fromNative = m => { if(kind==='demo' && ['n','ack','read','profile','ble'].includes(m.t)) return; if(!kind&&['n','ack','read','profile','ble'].includes(m.t))return; receive(m); };

  // --- Komutlar ---
  function send(c) {
    if (fwFlashing||fwPendingHere()) { toast('Robot güncellemesinin sonucu bekleniyor.'); return false; }
    if (switching || (kind==='ble' && ['pending','choose','transfer'].includes(syncPhase))) { toast('Önce eşitleme seçimini tamamla'); return false; }
    if (!session.on || stage !== 'on') { toast('Önce Mino’ya bağlan'); show('mino'); return false; }
    if (!M.available(mirror.state,c)) { toast('Bu özellik ileriki yaşam evresinde açılacak.'); return false; }
    if (!session.command(c, now())) { toast('Mino hâlâ öncekileri yapıyor'); return false; }
    return true;
  }
  document.addEventListener('click', e => {
    const b = e.target.closest('button'); if (!b) return;
    if (b.dataset.cmd) send(b.dataset.cmd); else if (b.dataset.side && demo && kind === 'demo' && stage === 'on' && !switching) demo.post({ op: 'side', line: b.dataset.side }); else if (b.dataset.page) show(b.dataset.page);
  });
  $('ble').onclick = $('again').onclick = () => connect('ble'); $('demo').onclick = chooseDemo; $('bye').onclick = hangup; $('pair').onclick=$('pair2').onclick=pairRequest;
  $('pill').onclick = () => show(stage === 'on' ? 'ayar' : 'mino');


  // --- Bas: robotun ekrani, robotun acisi ---
  const head = new window.Bas.Head($('head')), canvas = $('head');
  let clothes;try{clothes=window.Aksesuar.normalize(JSON.parse(prefs.accessories||'{}'));}catch(_){clothes=window.Aksesuar.normalize({});}
  function wardrobe(next,write=true){
    clothes=window.Aksesuar.normalize(next);head.accessories=clothes;
    document.querySelectorAll('[data-acc-top]').forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.accTop===clothes.top)));
    document.querySelectorAll('[data-acc-back]').forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.accBack===clothes.back)));
    $('acc-bow').setAttribute('aria-pressed',String(clothes.bow));$('acc-bow').textContent=clothes.bow?'Kurdeleyi çıkar':'Kurdele tak';$('acc-color').value=clothes.color;
    if(write){prefs.accessories=JSON.stringify(clothes);save();}
  }
  document.querySelectorAll('[data-acc-top]').forEach(b=>b.onclick=()=>wardrobe(window.Aksesuar.select(clothes,'top',b.dataset.accTop)));
  document.querySelectorAll('[data-acc-back]').forEach(b=>b.onclick=()=>wardrobe(window.Aksesuar.select(clothes,'back',b.dataset.accBack)));
  $('acc-bow').onclick=()=>wardrobe(window.Aksesuar.select(clothes,'bow',!clothes.bow));
  $('acc-color').onchange=()=>wardrobe(window.Aksesuar.select(clothes,'color',$('acc-color').value));
  $('acc-clear').onclick=()=>wardrobe({});
  wardrobe(clothes,false);
  const gesture = new M.Gesture(c => { if (send(c)) { if (native) native.post({ op: 'buzz', ms: c === 'stroke' ? 40 : 18 }); } });
  const spot = e => { const r = canvas.getBoundingClientRect(); return [e.clientX - r.left, e.clientY - r.top]; };
  const onHead = (x, y) => { const b = head.box; return !b || (Math.abs(x - b.x) < b.w * .58 && Math.abs(y - b.y) < b.h * .6); };
  canvas.addEventListener('pointerdown', e => { const [x, y] = spot(e); if (!onHead(x, y)) return; if(fwAwait){if(e.isPrimary!==false)fwHeadTap();e.preventDefault();return;} if(fwFlashing)return; canvas.setPointerCapture(e.pointerId); head.tap(); gesture.down(x, y, now()); e.preventDefault(); });
  canvas.addEventListener('pointermove', e => { const [x, y] = spot(e); gesture.move(x, y, now(), head.box ? head.box.w : 200); });
  canvas.addEventListener('pointerup', () => gesture.up(now())); canvas.addEventListener('pointercancel', () => gesture.cancel());
  canvas.addEventListener('keydown', e => { if (e.key === 'Enter' || e.key === ' ') { if(fwAwait){if(!e.repeat)fwHeadTap();}else if(!fwFlashing&&!e.repeat){head.tap();send('t1');}e.preventDefault(); } });
  const blank = new Uint8Array(1024);
  const asleep = new Uint8Array(1024); for (const cx of [40, 88]) for (let i = -14; i <= 14; i++) for (let k = 0; k < 3; k++) { const x = cx + i, y = 30 - Math.round(i * i / 24) + k; asleep[(y >> 3) * 128 + x] |= 1 << (y & 7); }   // bagli degilken kapali gozler
  // Local celebration face: never send a fake display frame back to the robot.
  const joy = new Uint8Array(1024);
  function joyPixel(x,y){if(x>=0&&x<128&&y>=0&&y<64)joy[(y>>3)*128+x]|=1<<(y&7);}
  for(const ex of [40,88])for(let dx=-11;dx<=11;dx++)for(let k=0;k<3;k++)joyPixel(ex+dx,24+Math.round(dx*dx/28)+k);
  for(let dx=-14;dx<=14;dx++)for(let k=0;k<3;k++)joyPixel(64+dx,48-Math.round(dx*dx/26)+k);
  let last = now(), cheerStart=0;
  (function frame() {
    const t = now(), s = mirror.state, live = stage === 'on' && !!s, real=realRobot();
    // Gercek robotta yerel kutlama gozu veya sahte uyku gozu canli OLED'in yerine gecmez.
    // Sinyal zayiflarsa son dogrulanmis kare/aci korunur ve karartilir; henuz kare yoksa bos ekran.
    const retained=real&&!!s&&!!mirror.picId, pose=live||retained?s:null;
    const cheerful=!real&&$('stage').classList.contains('update-cheer');
    const joyful=cheerful||(!real&&$('stage').classList.contains('update-excited'));
    head.setScreen(real?(retained?mirror.screen:blank):joyful?joy:live?mirror.screen:asleep);
    head.draw(Math.min(100, t - last), { pan: pose ? pose.pan : 0, tilt: pose ? pose.tilt : 0, asleep: !joyful&&(!pose || mirror.has(F.SLEEP)||mirror.has(F.OFF)), live: joyful||live, rear: cheerful&&(!window.matchMedia||!window.matchMedia('(prefers-reduced-motion: reduce)').matches)&&t-cheerStart>=362&&t-cheerStart<1088, hold: gesture.held(t) }); last = t; requestAnimationFrame(frame);
  })();
  window.addEventListener('resize', () => head.resize());
  if(typeof ResizeObserver!=='undefined') new ResizeObserver(()=>head.resize()).observe(canvas);

  // --- Yazilar ---
  const talk = $('talk'); let bubbles = [];
  function bubble(t) {
    bubbles = bubbles.filter(b => b.who !== t.who); bubbles.push({ who: t.who, at: now() }); const old = talk.querySelector('.' + t.who); if (old) old.remove();
    const d = document.createElement('div'); d.className = 'say pop ' + t.who; d.textContent = t.text; if (t.note) { const n = document.createElement('small'); n.textContent = t.note; d.appendChild(n); } talk.appendChild(d);
  }
  function log(t) {
    const d = document.createElement('div'), c = document.createElement('time'), s = document.createElement('span'); d.className = t.who; c.textContent = new Date().toLocaleTimeString('tr-TR'); s.textContent = t.text;
    if (t.note) { const n = document.createElement('small'); n.textContent = t.note; s.appendChild(n); }
    d.append(c, s); $('log').prepend(d); while ($('log').childElementCount > 80) $('log').lastElementChild.remove(); $('nolog').hidden = true;
  }
  const robotName = () => settings ? settings.name : 'Mino';
  mirror.onEvent = e => {
    const t = M.tell(e, robotName(),!!(mirror.state&&mirror.state.growth===null)); if (!t) return;
    const past = headAtOpen !== null && ((headAtOpen - e.seq) & 255) < 128;   // kopukken olanlar dokume girer, balon olmaz
    log(past ? Object.assign({}, t, { note: (t.note ? t.note + ' · ' : '') + 'bağlı değilken' }) : t); if (t.big && !past) bubble(t);
    if(e.type===E.GROWTH&&!past)toast('Mino büyüdü! '+(M.LEVELS[e.label-1]||'Yeni evre'));
  };
  let toastTimer = 0; function toast(s) { $('toast').textContent = s; $('toast').classList.add('on'); clearTimeout(toastTimer); toastTimer = setTimeout(() => $('toast').classList.remove('on'), 2200); }
  function show(p) { for (const b of document.querySelectorAll('nav button')) b.setAttribute('aria-selected', b.dataset.page === p); for (const s of document.querySelectorAll('main>section')) s.hidden = s.id !== 'p-' + p; document.querySelector('main').scrollTop = 0; if (p === 'ayar' && stage === 'on' && kind !== 'wifi') readSoon(0); }

  M.DANCES.forEach((d, i) => { const b = document.createElement('button'); b.className = 'btn'; b.textContent = d; b.dataset.cmd = 'dance' + (i + 1); $('dances').appendChild(b); });
  const cell = (l, cmd) => { const b = document.createElement('button'); b.className = 'word'; b.dataset.cmd = cmd; if (/^teach/.test(cmd)) b.dataset.ble = ''; b.innerHTML = '<b></b><small></small>'; b.firstChild.textContent = l === 0 ? 'Farklı sesler' : l === 15 ? 'Hey ' + robotName() : M.WORDS[l]; b.dataset.label = l; return b; };
  for (let l = 1; l <= 12; l++) $('words').appendChild(cell(l, 'act ' + l));
  for (const l of [0, 15, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14]) $('teach').appendChild(cell(l, 'teach ' + l));
  // Explicit user-controlled virtual microphone. Never preload examples or send samples automatically.
  const demoWordLabel=l=>l===15?'Hey '+robotName():M.WORDS[l];
  const demoOptions=M.WORDS.map((_,l)=>{const option=document.createElement('option');option.value=String(l);option.textContent=demoWordLabel(l);$('demo-word').appendChild(option);return option;});
  function demoCanSpeak(){const s=mirror.state;return !!(demo&&kind==='demo'&&stage==='on'&&!switching&&session.on&&s&&s.growth!==null&&s.growth!==undefined&&M.available(s,'teach 0'));}
  function demoPromptLabel(){const s=mirror.state;if(!demoCanSpeak()||!Number.isInteger(s.label)||s.label<0||s.label>=M.WORDS.length)return -1;return s.activity===A.TEACH||s.activity===A.LESSON&&(s.detail===2||s.detail===5)?s.label:-1;}
  function demoSay(l){if(!demoCanSpeak()||!Number.isInteger(l)||l<0||l>=M.WORDS.length)return;demo.post({op:'side',line:'say '+l});}
  $('demo-say').onclick=()=>{const value=$('demo-word').value;if(/^(?:[0-9]|1[0-5])$/.test(value))demoSay(Number(value));};
  $('demo-prompt').onclick=()=>demoSay(demoPromptLabel());
  // Pet::accept (firmware) en az 1100 ms aralik ister. Ilk durum paketinden
  // sonra 1200 ms bekleyerek erken tahminin sessizce reddedilmesini onle.
  let lastGameState = 0, gameShownAt = 0;
  const currentProfile=()=>M.parseProfileWire(activeProfileWire);
  function refreshLife(){
    const s=stage==='on'?mirror.state:null,p=currentProfile(),i=mirror.info,v=M.lifeView(s,p);
    $('level').textContent=v.name;$('life-home-name').textContent=v.name;
    $('life-desc').textContent=v.description;$('life-home-desc').textContent=v.description;
    $('life-progress').hidden=v.progress===null;$('life-progress').value=v.progress||0;
    $('life-total-pct').textContent=v.progress===null?'':(v.progress<1&&v.progress>0?'%'+v.progress.toFixed(2):'%'+v.progress.toFixed(1))+' toplam ilerleme';
    $('life-active').textContent=v.active||'';$('life-daily').textContent=v.daily||'';$('life-next').textContent=v.remaining||'';
    $('life-summary').textContent=s?M.personality(p,s,i):'';$('life-legacy').hidden=!v.legacy;
    [...$('steps').children].forEach((x,k)=>x.classList.toggle('f',k<(v.legacy?(s?s.level:0):v.stage)));
    const baby=!!s&&!v.legacy&&v.stage===1;
    $('life-training-note').hidden=!baby;
    const canDemo=demoCanSpeak(),promptLabel=demoPromptLabel();
    $('demo-word').disabled=$('demo-say').disabled=!canDemo;
    $('demo-prompt').disabled=promptLabel<0;
    $('demo-prompt').textContent=promptLabel<0?'Derste gösterilen sesi söyle':'“'+demoWordLabel(promptLabel)+'” sesini söyle';
    $('demo-training-status').textContent=baby?'Sanal mikrofonla eğitim Çocuk evresinde açılır.':promptLabel>=0?'Mino’nun beklediği ses: '+demoWordLabel(promptLabel):'Hazır olduğunda seçilen sesi tek tek söyle.';
    for(const b of document.querySelectorAll('[data-ble][data-cmd]'))b.disabled=kind==='wifi'||(s&&!M.available(s,b.dataset.cmd));
    for(const b of document.querySelectorAll('[data-cmd^="dance"],[data-cmd="act 8"]'))b.disabled=!s||!M.available(s,b.dataset.cmd);
    $('life-curiosity-card').hidden=v.stage<5;
    $('life-memory-card').hidden=v.stage<7;
    $('life-memory').textContent=p?(M.memorySummary(p).join('\n')||'Henüz kaydedilmiş hatıra yok.'):kind==='wifi'?'Hatıra ayrıntılarını okumak için Bluetooth ile bağlan.':'Profil okunuyor…';
    $('life-story-next').disabled=!p;
    const hasAi=!!s&&!v.legacy&&v.stage>=6;
    $('ai-go').disabled=!hasAi||kind==='wifi'||!settings||!settings.online;$('ai-robot').disabled=!hasAi||kind!=='ble'||!settings||!settings.online;
    $('ai-stage-note').textContent=!hasAi?'Usta evresinde açılır.':kind==='wifi'?'Bağlı hizmet için Bluetooth ile bağlan.':!settings||!settings.online?'Önce Robot ayarlarında çevrimiçi izin ver ve kaydet.':'Açık izinle, seçtiğin HTTPS hizmetinden yanıt alır. Mino bağımsız web taraması yapmaz.';
  }
  $('life-question-next').onclick=()=>{if(stage==='on'&&mirror.state&&mirror.state.growth!==null&&mirror.state.level>=5)$('life-question').textContent=M.curiosity(currentProfile(),mirror.info,curiosityTurn++);};
  $('life-story-next').onclick=()=>{
    const p=currentProfile();if(stage!=='on'||!p||!mirror.state||mirror.state.growth===null||mirror.state.level<7)return;
    $('life-story').textContent=M.memoryStory(p,storyTurn++);
    $('life-speech-status').textContent='';if(native){$('life-story-speak').hidden=false;$('life-story-stop').hidden=false;return;}
    try{$('life-story-speak').hidden=!(window.speechSynthesis&&window.SpeechSynthesisUtterance&&speechSynthesis.getVoices().some(x=>x.localService&&/^tr(?:-|$)/i.test(x.lang)));$('life-story-stop').hidden=$('life-story-speak').hidden;}catch(_){$('life-story-speak').hidden=true;$('life-story-stop').hidden=true;}
  };
  $('life-story-speak').onclick=()=>{
    if(stage!=='on'||!mirror.state||mirror.state.growth===null||mirror.state.level<7||!$('life-story').textContent)return;
    if(native){native.post({op:'readStory',text:$('life-story').textContent});return;}
    try{const voice=speechSynthesis.getVoices().find(x=>x.localService&&/^tr(?:-|$)/i.test(x.lang));if(!voice)return;const utter=new SpeechSynthesisUtterance($('life-story').textContent);utter.voice=voice;utter.lang=voice.lang;speechSynthesis.cancel();speechSynthesis.speak(utter);}catch(_){}
  };
  $('life-story-stop').onclick=()=>{if(native)native.post({op:'stopStory'});else try{speechSynthesis.cancel();}catch(_){}$('life-speech-status').textContent='Okuma durduruldu.';};
  function refresh() {
    const s = mirror.state, i = mirror.info; $('caption').textContent = stage === 'on' ? (realRobot()&&!mirror.picId?'Robot ekranı bekleniyor…':M.caption(mirror, robotName())) : stage === 'wait' ? (realRobot()&&mirror.picId?'Son alınan ekran · bağlantı yenileniyor…':'') : 'Mino beklemede uyuyor'; $('stage').classList.toggle('night', stage !== 'on' || mirror.has(F.SLEEP) || mirror.has(F.OFF));
    for (const k of ['food', 'bond', 'energy']) { $('m-' + k).style.width = (s ? s[k] : 0) + '%'; $('v-' + k).textContent = s ? s[k] : '–'; }
    const down = s && (s.flags & (F.SLEEP | F.OFF)); $('bed').textContent = down ? 'Uyandır' : 'Uyut'; $('bed').dataset.cmd = down ? 'wake' : 'sleep';
    const gameState = stage === 'on' && s ? s.game : 0;
    if (gameState !== lastGameState) { lastGameState = gameState; gameShownAt = now(); }
    const canGuess = gameState === 3 && now() - gameShownAt >= 1200&&M.available(s,'g1');
    document.querySelector('[data-cmd="game"]').disabled = stage !== 'on' || gameState === 3 || !M.available(s,'game');
    document.querySelectorAll('[data-cmd="g1"],[data-cmd="g2"],[data-cmd="g3"]').forEach(b => { b.disabled = !canGuess; });
    if (s && stage === 'on') $('game').textContent = (gameState === 3 ? (canGuess ? 'Bir sayı tuttum: 1, 2 ya da 3?' : 'Mino sayı tutuyor…') : gameState === 1 ? 'Bildin!' : gameState === 2 ? 'Bu kez olmadı.' : 'Mino 1 ile 3 arasında bir sayı tutar.') + ' Kazandığın: ' + s.wins;
    else $('game').textContent = 'Mino 1 ile 3 arasında bir sayı tutar.';
    if (i) {
      for (const b of document.querySelectorAll('.word')) { const n = i.counts[+b.dataset.label], known = n >= M.MIN_KNOWN; b.classList.toggle('known', known); b.lastChild.innerHTML = '<span class="dots">' + [0, 1, 2].map(k => '<i class="' + (k < n ? 'f' : '') + '"></i>').join('') + '</span>' + (known ? n + ' örnek' : n ? (M.MIN_KNOWN - n) + ' tane daha' : 'öğretilmedi'); }
      const known = i.counts.slice(1).filter(n => n >= M.MIN_KNOWN).length; $('progress').textContent = known + ' kelime biliyor · ' + i.lessons + ' ders' + (i.accuracy ? ' · sınav başarısı %' + i.accuracy : '') + ' · en sevdiği dans ' + (M.DANCES[i.favourite] || '');
    }
    refreshLife(); dayTick(); updateWindowAwake();diagnostics();
    const t = now(); for (const b of bubbles) { const d = talk.querySelector('.' + b.who); if (d) d.classList.toggle('old', t - b.at > 7000); }
  }

  // --- Ayarlar ---
  let reading = 0; function readSoon(ms) { clearTimeout(reading); reading = setTimeout(() => { if (stage === 'on' && kind !== 'wifi'&&!fwFlashing&&!fwPendingHere()) port.post({ op: 'read' }); }, ms); }
  function takeSettings(s) {
    if (!s) { $('s-note').textContent = 'Ayarlar okunamadı; bağlantıyı kontrol et.'; return; }
    settings = s; $('name').textContent = s.name; $('s-name').value = s.name; $('s-volume').value = s.volume; $('s-bond').value = s.bond; $('s-playful').checked = s.playful; $('s-online').checked = s.online; ranges();
    $('s-note').textContent = 'Wi-Fi: ' + ({ off: 'kapalı', AP: 'kendi ağı açık', STA: 'eve bağlı', connecting: 'bağlanıyor' }[s.mode] || s.mode) + (s.ip !== '-' ? ' · ' + s.ip : ''); 
    for (const b of document.querySelectorAll('.word[data-label="15"] b')) b.textContent = 'Hey ' + s.name;
    demoOptions[15].textContent=demoWordLabel(15);
  }
  const ranges = () => { $('o-volume').textContent = $('s-volume').value; $('o-bond').textContent = $('s-bond').value; }; $('s-volume').oninput = $('s-bond').oninput = ranges;
  const bleOnly = f => () => { if (kind === 'wifi' && stage === 'on') { toast('Bu ayar için Bluetooth ile bağlan'); return; } f(); };
  $('s-read').onclick = bleOnly(() => readSoon(0));
  $('s-save').onclick = bleOnly(() => { const r = M.settingsCommand({ name: $('s-name').value, bond: $('s-bond').value, volume: $('s-volume').value, playful: $('s-playful').checked, online: $('s-online').checked }); if (r.error) { $('s-note').textContent = r.error; return; } if (send(r.cmd)) { toast('Kaydedildi'); readSoon(1300); } });
  $('w-join').onclick=bleOnly(()=>{if(kind!=='ble'||stage!=='on'){toast('Önce gerçek Mino ile güvenli bağlantı kur.');return;}const r=M.joinCommand($('w-ssid').value,$('w-pass').value);if(r.error){toast(r.error);return;}if(send(r.cmd)){$('w-pass').value='';toast('Ağ bilgisi şifreli bağlantıyla gönderildi.');readSoon(9000);}});


  const online = () => { if (stage !== 'on' || !settings || !settings.online) { toast('Önce bağlan ve “Hava durumu ve yapay zekâ” iznini kaydet'); return false; } return true; };
  $('weather').onclick = bleOnly(async () => {
    if (!online()) return; const lat = parseFloat($('lat').value.replace(',', '.')), lon = parseFloat($('lon').value.replace(',', '.')); if (!(Math.abs(lat) <= 90 && Math.abs(lon) <= 180)) { $('wx').textContent = 'Geçerli enlem ve boylam gir.'; return; }
    const my=epoch; prefs.lat = $('lat').value; prefs.lon = $('lon').value; save(); $('wx').textContent = 'Alınıyor…';
    const r = await http({ url: 'https://api.open-meteo.com/v1/forecast?latitude=' + lat.toFixed(4) + '&longitude=' + lon.toFixed(4) + '&current=temperature_2m,weather_code&timezone=auto', method: 'GET', timeout: 10000 });
    if(my!==epoch||!wanted){$('wx').textContent='Bağlantı değişti; istek iptal edildi.';return;}
    try { const c = JSON.parse(r.body).current, t = Math.round(c.temperature_2m * 10), k = c.weather_code | 0; if (!isFinite(t)) throw 0; $('wx').textContent = (t / 10).toFixed(1).replace('.', ',') + ' °C'; send('wx ' + t + ' ' + k); } catch (e) { $('wx').textContent = 'Hava verisi alınamadı' + (r.err ? ': ' + r.err : '.'); }
  });
  $('ai-go').onclick = bleOnly(async () => {
    const url = $('ai-url').value.trim(), q = $('ai-ask').value.trim(), s=mirror.state;
    if(!s||s.growth===null||s.growth===undefined||s.level<6){toast('Yapay zekâ Usta evresinde açılır');return;}
    if (!online()) return; if (!/^https:\/\/[^\s/]+(?:\/[^\s]*)?$/i.test(url) || !q || q.length>500) { $('ai-out').textContent = 'HTTPS sunucu adresini ve en çok 500 karakterlik sorunu yaz.'; return; }
    const my=epoch; prefs.url = url; save(); $('ai-out').textContent = 'Seçtiğin hizmete soruluyor…';
    // No history, private memories, identifiers, microphone data, or settings are sent here.
    const r = await http({ url, method: 'POST', type: 'application/json', body: JSON.stringify({ message: q, life_stage:s.level }), bearer: $('ai-key').value, timeout: 20000 });
    if(my!==epoch||!wanted||!settings||!settings.online||!mirror.state||mirror.state.level<6){$('ai-out').textContent='Bağlantı veya izin değişti; yanıt iptal edildi.';return;}
    try { if(r.code!==200)throw Error('Sunucu');const a = JSON.parse(r.body); if(!a||typeof a.reply!=='string'||!a.reply.trim())throw Error('Yanıt'); $('ai-out').textContent = a.reply.slice(0,1200); if (typeof a.action==='string'&&/^(happy|sad|surprise|heart|wink|dance|sleep|wake)$/.test(a.action)) send('ai ' + a.action); } catch (e) { $('ai-out').textContent = 'Yanıt alınamadı' + (r.err ? ': ' + r.err : '.'); }
  });


  $('ai-robot').onclick=()=>{const q=$('ai-ask').value.trim();if(kind!=='ble'||!online()||!mirror.state||mirror.state.level<6||!q||M.bytes(q)>110){$('ai-out').textContent='Doğrulanmış gerçek Mino, çevrimiçi izin ve en çok 110 bayt soru gerekli.';return;}if(send('aiask '+q))$('ai-out').textContent='Robotun yapılandırılmış HTTPS hizmetine istek gönderildi. Robot yalnız izinli tepki verir; telefon üzerinden sor seçeneği yazılı yanıt gösterir.';};

  // --- Individually approved GitHub APK and actual robot firmware updates ---
  const U=window.Guncelleme;
  let release=null, checking=false, downloading=false, readyToInstall=false, cheerTimer=0, transferId=0, transferTimer=0;
  let fwReconnectRemaining=5,fwVerifyTimer=0,fwVerifyChecks=0,fwVerificationRequested=false;let releases=[],fwRobot=null,fwCandidate=null,fwBusy=false,fwFlashing=false,fwReady=false,fwQueryEpoch=-1,fwAwait=false,fwFirst=0,fwTapTimer=0;
  $('update-current').textContent='Yüklü sürüm: v'+VERSION;
  const status=t=>{$('update-status').textContent=t;};
  const buttons=()=>{$('update-check').disabled=checking||downloading||fwBusy;
    $('update-install').hidden=!release||!release.asset||!native;
    $('update-install').disabled=downloading||checking||fwBusy;
    $('update-install').textContent=readyToInstall?'Kurulumu aç':'Güncelle';
    $('update-release').hidden=!release||!native;};
  const progress=(n,show=true)=>{const p=$('update-progress');p.hidden=!show;if(n===null)p.removeAttribute('value');else p.value=n;};
  function motion(type,allowReal=false){
    clearTimeout(cheerTimer);const el=$('stage');el.classList.remove('update-excited','update-cheer');void el.offsetWidth;
    if(type&&(!realRobot()||allowReal)){el.classList.add(type==='cheer'?'update-cheer':'update-excited');if(type==='cheer'){cheerStart=now();cheerTimer=setTimeout(()=>el.classList.remove('update-cheer'),1550);}}
  }
  function notifyRelease(r){
    $('update-alert').hidden=false;$('update-alert-text').textContent='Yeni sürüm: '+r.tag+(r.prerelease?' · Test':'');
    $('update-notes').hidden=!r.notes;$('update-notes').textContent=r.notes;
  }
  function clearRelease(){
    release=null;readyToInstall=false;$('update-alert').hidden=true;$('update-notes').hidden=true;$('update-notes').textContent='';buttons();
  }
  async function checkUpdate(manual){
    if(checking||downloading||fwBusy)return;
    if(!native){if(manual)status('GitHub kontrolü Android uygulamasında çalışır.');return;}
    checking=true;buttons();status('GitHub sürümleri kontrol ediliyor…');
    try{
      const r=await http({url:U.API,method:'GET',timeout:12000});
      if(r.code!==200)throw Error(r.code===403||r.code===429?'GitHub istek sınırına ulaşıldı.':r.code===404?'GitHub sürüm listesi bulunamadı.':'GitHub’a ulaşılamadı.');
      releases=JSON.parse(r.body);if(!Array.isArray(releases))throw Error('GitHub sürüm yanıtı geçersiz.');lastBackupCheck='Son başarılı GitHub kontrolü: '+new Date().toLocaleString('tr-TR');const found=U.choose(releases,VERSION);
      if(!found){clearRelease();status('Uygulaman güncel.');}
      else {
        const changed=!release||release.tag!==found.tag||!release.asset||!found.asset||release.asset.url!==found.asset.url;
        if(changed)readyToInstall=false;
        release=found;notifyRelease(found);status(readyToInstall?'APK doğrulandı; Android kurulumu için hazır.':found.tag+(found.prerelease?' test sürümü':' hazır')+(found.asset?' · Android APK mevcut.':' · Android APK henüz eklenmemiş.'));
        if(changed){motion('cheer',true);toast('Mino sevindi! '+found.tag+' yayımlandı.');}
        else if(manual)toast('Yeni sürüm hazır.');
      }
      firmwareCandidate();
    }catch(e){status('Güncelleme kontrol edilemedi. '+(e.message||'Daha sonra tekrar dene.'));if(manual)toast('Güncelleme kontrolü başarısız.');}
    finally{checking=false;buttons();}
  }
  function updateEvent(m){
    if(m.id!==transferId)return;
    if(m.s==='progress'&&downloading){const n=Number.isFinite(m.percent)?Math.max(0,Math.min(100,m.percent)):null;progress(n);status(n===null?'Mino heyecanla indiriyor…':'Mino heyecanla indiriyor… %'+Math.floor(n));}
    else if(m.s==='ready'){
      clearTimeout(transferTimer);downloading=false;readyToInstall=true;progress(100,false);status('APK doğrulandı! Mino seviniyor. Kurulumu açmak için düğmeye dokun.');motion('cheer',true);buttons();
    }else if(m.s==='install'){
      clearTimeout(transferTimer);status('Android kurulum ekranı açıldı. Kurulumu orada onayla.');buttons();
    }else if(m.s==='permission'){
      clearTimeout(transferTimer);status('Android ayarlarında bu kaynaktan uygulama yüklemeye izin ver; sonra Kurulumu aç düğmesine tekrar dokun.');buttons();
    }else if(m.s==='error'){
      clearTimeout(transferTimer);downloading=false;readyToInstall=false;progress(0,false);motion('');status(m.msg||'Güncelleme tamamlanamadı. Tekrar dene.');buttons();
    }
  }
  $('update-alert-open').onclick=()=>{show('ayar');$(fwCandidate?'firmware-card':'update-card').scrollIntoView({block:'start'});};
  $('update-check').onclick=()=>checkUpdate(true);
  $('update-release').onclick=()=>{if(native&&release)native.post({op:'updateRelease',tag:release.tag});};
  $('update-install').onclick=()=>{
    if(!native||!release||!release.asset||downloading||checking||fwBusy)return;
    if(readyToInstall){native.post({op:'updateInstall',id:transferId});return;}
    downloading=true;const id=++transferId;progress(0);buttons();status('Mino heyecanla güncellemeyi indiriyor…');motion('shake',true);
    prefs.pendingUpdate=release.version;save();
    native.post({op:'buzz',ms:40});native.post({op:'updateDownload',id,url:release.asset.url,size:release.asset.size,digest:release.asset.digest});
    transferTimer=setTimeout(()=>{if(downloading&&id===transferId)updateEvent({id,s:'error',msg:'İndirme zaman aşımına uğradı. Tekrar dene.'});},190000);
  };
  function fwClearAlert(){if(release)notifyRelease(release);else $('update-alert').hidden=true;}
  function fwStatus(t){$('firmware-status').textContent=t;}
  function fwPendingHere(){return !!(kind==='ble'&&prefs.pendingFirmware&&prefs.pendingFirmwareRobot&&prefs.pendingFirmwareRobot===pairedId());}
  function clearFwPending(){prefs.pendingFirmware=prefs.pendingFirmwareRobot=prefs.pendingFirmwareProfile='';fwReconnectRemaining=0;fwVerifyChecks=0;fwVerificationRequested=false;clearTimeout(fwVerifyTimer);save();}
  function rememberFwTarget(m){if(!Number.isInteger(m.version)||m.version<=0||! /^[0-9a-f]{8}$/.test(m.profile||'')||! /^[0-9a-f]{12}$/.test(m.robotId||'')||m.robotId!==pairedId())return; if(!fwPendingHere()||prefs.pendingFirmware!==String(m.version)){fwVerifyChecks=0;fwReconnectRemaining=5;}prefs.pendingFirmware=String(m.version);prefs.pendingFirmwareRobot=m.robotId;prefs.pendingFirmwareProfile=m.profile;save();}
  function fwVerifySoon(){clearTimeout(fwVerifyTimer);if(fwVerifyChecks>=12)return;const my=epoch;++fwVerifyChecks;fwVerifyTimer=setTimeout(()=>{if(my===epoch&&fwPendingHere()&&!fwBusy)native.post({op:'firmwareCheck'});},2500);}
  function fwVerifyStatus(){
    if(prefs.pendingFirmware&&!fwPendingHere()){fwStatus('Başka robot için bekleyen kurulum doğrulaması var. O robota bağlan ya da doğrulama kaydını kapat.');return true;}
    if(!fwPendingHere()||!fwRobot)return false;
    if(fwRobot.profile!==prefs.pendingFirmwareProfile||fwRobot.robotId!==prefs.pendingFirmwareRobot){fwStatus('Güncelleme kaydı başka robota ait; kurulum doğrulanmadı.');return true;}
    if(fwRobot.phase==='I'&&fwRobot.error==='-'&&String(fwRobot.version)===prefs.pendingFirmware){if(!fwVerificationRequested){fwVerificationRequested=true;native.post({op:'firmwareVerificationComplete'});}fwStatus('Robot açılış denetimi sağlıklı; doğrulama kaydı tamamlanıyor…');return true;}
    if(fwRobot.error==='boot-failed'){fwStatus('Yeni yazılımın açılış denetimi başarısız. Robotun güvenli sürümüne dönmesi veya bakım gerekebilir.');return true;}
    if(fwRobot.phase==='I'&&fwRobot.error==='-'&&String(fwRobot.version)!==prefs.pendingFirmware){fwStatus('Beklenen sürüm çalışmıyor. Kurulum doğrulanmadı; eski sürüm korunmuş olabilir. Kontrol et düğmesiyle tekrar dene.');return true;}
    fwStatus('Kurulum henüz doğrulanmadı. Açılış denetimi ve güvenli durum bekleniyor.');fwVerifySoon();return true;
  }
  function fwButtons(){
    $('firmware-check').disabled=fwBusy||downloading||checking;
    $('firmware-install').hidden=!fwCandidate;
    $('firmware-install').disabled=fwBusy||!!prefs.pendingFirmware||downloading||checking||kind!=='ble'||stage!=='on'||['pending','choose','transfer'].includes(syncPhase);
    $('firmware-install').textContent=fwReady?'Kurulumu onayla':'İndir';
    $('firmware-cancel').hidden=fwPendingHere()||(!fwBusy&&!fwReady);
    $('firmware-dismiss').hidden=!prefs.pendingFirmware||fwBusy;
    buttons();
  }
  function firmwareCandidate(){
    if(fwBusy||fwReady)return;
    if(fwVerifyStatus()){fwCandidate=null;fwClearAlert();fwButtons();return;}
    fwCandidate=U.chooseFirmware(releases,fwRobot);
    if(fwRobot){
      const v=fwRobot.version;const readable=Math.floor(v/1000000)+'.'+Math.floor(v/1000)%1000+'.'+v%1000;
      $('firmware-current').textContent='Robot v'+readable+' · Donanım '+fwRobot.profile;
      fwStatus(fwRobot.error==='boot-check'?'Robot yeni yazılımının açılış denetimini yapıyor; kurulum beklemede.':fwRobot.error==='boot-failed'?'Robot açılış denetimi başarısız; OTA kullanılamıyor.':fwRobot.phase==='D'?'Robot HAYIR seçti. Yeniden başlatılana kadar tekrar sorulmayacak.':fwRobot.capacity===0?'OTA henüz etkin değil. İlk USB kurulumunda iki OTA bölümü ve kalıcı yayın anahtarı gerekli.':fwCandidate?'Uyumlu yeni robot sürümü: '+fwCandidate.tag+(fwCandidate.prerelease?' (test)':''):'Bu robot için yeni uyumlu imzalı güncelleme bulunamadı.');
      if(fwCandidate){$('update-alert').hidden=false;$('update-alert-text').textContent=(release&&release.asset?'Uygulama ve robot güncellemesi: ':'Robot güncellemesi: ')+fwCandidate.tag;}else fwClearAlert();
    }
    fwButtons();
  }
  function resetFwDecision(){fwAwait=false;fwFirst=0;clearTimeout(fwTapTimer);$('firmware-decision').hidden=true;}
  function fwDecide(yes){if(!fwAwait||!native||kind!=='ble')return;resetFwDecision();native.post({op:'firmwareDecision',yes:!!yes});fwStatus(yes?'EVET — robot onayı doğrulanıyor…':'HAYIR — eski yazılım devam edecek.');}
  function fwHeadTap(){if(!fwAwait)return;if(fwFirst){fwDecide(now()-fwFirst<=3000);return;}fwFirst=now()||1;$('firmware-decision-note').textContent='İlk dokunuş: ikinci dokunuş için 3 saniye bekleniyor…';fwTapTimer=setTimeout(()=>fwDecide(false),3000);}
  $('firmware-no').onclick=()=>fwDecide(false);$('firmware-yes').onclick=()=>fwDecide(true);
  function firmwareEvent(m){
    if(m.s!=='physical')resetFwDecision();
    if(m.s==='info'){
      fwRobot={version:m.version,profile:m.profile,capacity:m.capacity,phase:m.phase,error:m.error,robotId:m.robotId};fwReady=false;
      firmwareCandidate();
    }else if(m.s==='unsupported'){fwRobot=fwCandidate=null;fwReady=false;fwClearAlert();fwStatus(fwPendingHere()?'Kurulum henüz doğrulanamadı. Robot bağlanınca Kontrol et ile tekrar dene.':m.msg||'Robot OTA desteklemiyor.');if(fwPendingHere())fwVerifySoon();}
    else if(['download','preparing','physical','flash'].includes(m.s)){fwBusy=true;fwFlashing=m.s!=='download';fwReady=false;if(m.s==='preparing'){session.clear();cancelProfile();}if(m.s==='physical'){fwAwait=true;fwFirst=0;$('firmware-decision').hidden=false;$('firmware-decision-note').textContent='(1) HAYIR veya (2) EVET. Mino’nun başına da dokunabilirsin.';}const p=$('firmware-progress');p.hidden=false;p.value=m.percent||0;fwStatus((m.msg||'Güncelleniyor…')+(m.s==='flash'?' %'+p.value:''));motion(m.s==='physical'?'':'shake',true);}
    else if(m.s==='committing'||m.s==='installing'){if(m.s==='committing')rememberFwTarget(m);fwBusy=fwFlashing=true;const p=$('firmware-progress');p.value=100;p.hidden=false;fwStatus(m.msg);motion('');}
    else if(m.s==='declined'){fwBusy=fwFlashing=fwReady=false;fwRobot={version:m.version,profile:m.profile,capacity:m.capacity,phase:'D'};fwCandidate=null;fwClearAlert();$('firmware-progress').hidden=true;fwStatus(m.msg);motion('');}
    else if(m.s==='ready'){fwBusy=fwFlashing=false;fwReady=true;$('firmware-progress').hidden=true;fwStatus(m.msg);motion('');}
    else if(m.s==='verified'){if(fwVerificationRequested){clearFwPending();motion('cheer',true);toast('Robot güncellemesi ve açılış denetimi doğrulandı!');firmwareCandidate();}}
    else if(m.s==='verificationFailed'){fwVerificationRequested=false;fwStatus('Doğrulama kaydı tamamlanamadı. Robot bağlantısı ve depolamayı kontrol edip tekrar dene.');}
    else if(m.s==='reboot'||m.s==='verify'){fwBusy=fwFlashing=fwReady=false;fwCandidate=null;rememberFwTarget(m);$('firmware-progress').hidden=true;fwStatus(m.msg);motion('');fwVerifySoon();}
    else if(m.s==='rejected'||m.s==='error'){if(m.s==='rejected'&&fwPendingHere())clearFwPending();fwBusy=fwFlashing=fwReady=false;$('firmware-progress').hidden=true;fwStatus(m.msg||'Güncelleme başarısız.');motion('');}
    fwButtons();
  }
  $('firmware-check').onclick=()=>{
    if(!native||kind!=='ble'||stage!=='on'){fwStatus('Gerçek robota şifreli Bluetooth ile bağlanıp kontrol et.');return;}
    fwVerifyChecks=0;fwVerificationRequested=false;native.post({op:'firmwareCheck'});checkUpdate(true);
  };
  $('firmware-install').onclick=()=>{
    if(!native||!fwCandidate||fwBusy||!!prefs.pendingFirmware||downloading||checking||kind!=='ble'||stage!=='on'||['pending','choose','transfer'].includes(syncPhase))return;
    if(fwReady)native.post({op:'firmwareInstall'});else native.post(Object.assign({op:'firmwareDownload'},fwCandidate.asset));
  };
  $('firmware-cancel').onclick=()=>{if(native&&!fwPendingHere())native.post({op:'firmwareCancel'});};
  $('firmware-dismiss').onclick=()=>{if(native&&prefs.pendingFirmware&&!fwBusy)native.post({op:'firmwareDismiss'});};
  buttons();fwButtons();
  function installedCelebration(){
    if(U.compare(VERSION,prefs.pendingUpdate)!==null&&U.compare(VERSION,prefs.pendingUpdate)>=0){
      prefs.pendingUpdate='';save();motion('cheer');toast('Mino güncellendi! v'+VERSION+' 🎉');
    }
  }

  // --- Encrypted portable local profile. Never writes to a connected real robot. ---
  let backupBusy=false,backupWire='',backupExpected='',backupVerifyTimer=0,lastBackupCheck='';
  const backupStatus=t=>{$('backup-status').textContent=t;};
  function backupAllowed(){return !!(native&&kind==='demo'&&stage==='on'&&!switching&&!fwBusy&&!downloading&&!checking);}
  function backupButtons(){
    $('backup-export').disabled=!backupAllowed()||backupBusy||!!backupExpected;
    $('backup-import').disabled=!backupAllowed()||backupBusy||!!backupExpected;
    $('backup-confirm').hidden=!backupWire;$('backup-confirm').disabled=!backupAllowed()||backupBusy||!!backupExpected;
    $('backup-abandon').hidden=!backupWire;
  }
  function backupEvent(m){
    backupBusy=false;backupStatus(m.msg||'Yedek işlemi tamamlanamadı.');
    if(m.s==='read'){
      const p=M.parseProfileWire(m.wire), local=M.parseProfileWire(prefs.virtualProfile);backupWire='';
      if(!p||!M.restoreProfileWire(m.wire,prefs.virtualProfile)){backupStatus('Profil geçersiz veya eski. Mevcut yaşam kaydı değiştirilmedi.');}
      else{backupWire=m.wire;const age=p.version===2?Math.floor(p.activeSeconds/3600)+' saat aktif deneyim':'eski profil biçimi';
        backupStatus('Yedek: '+p.name+' · '+age+'. '+(local?'Mevcut profilin adı/ayarları değişebilir; yaşam süresi, temel sayaçlar ve hatıra işaretleri geriye gitmez. ':'')+'Robot ve ses modeli değiştirilmez. Yüklemek için aşağıdan onayla.');}
    }
    backupButtons();
  }
  $('backup-export').onclick=async()=>{
    if(!backupAllowed()||backupBusy)return;backupBusy=true;backupWire='';backupButtons();
    const my=epoch;try{const v=await demo.snapshot();if(my!==epoch||!backupAllowed()||!validWire(v))throw Error();remember(v);if(!validWire(prefs.virtualProfile))throw Error();
      native.post({op:'backupExport',wire:prefs.virtualProfile});backupStatus('Şifreli yedek için Android belge seçicisini kullan.');
    }catch(_){backupBusy=false;backupStatus('Güncel profil okunamadı; tekrar dene.');backupButtons();}
  };
  $('backup-import').onclick=()=>{if(backupAllowed()&&!backupBusy){backupWire='';backupBusy=true;backupButtons();native.post({op:'backupImport'});backupStatus('Şifreli profil dosyasını seç.');}};
  $('backup-abandon').onclick=()=>{backupWire='';backupStatus('Yedek yükleme iptal edildi. Mevcut profil değişmedi.');backupButtons();};
  $('backup-confirm').onclick=async()=>{
    if(!backupAllowed()||backupBusy||!backupWire)return;
    const wire=backupWire;backupWire='';backupBusy=true;backupExpected=wire;backupButtons();
    try{await connect('demo',true,undefined,wire);backupStatus('Profil açılıyor. Okuma sonucu doğrulanacak…');clearTimeout(backupVerifyTimer);backupVerifyTimer=setTimeout(()=>{if(backupExpected){backupExpected='';backupStatus('Profilin açılışı doğrulanamadı. Mevcut kayıt ve yedeği sakla; tekrar deneyebilirsin.');backupButtons();}},15000);}
    catch(_){backupExpected='';backupStatus('Profil açılamadı; uygulamayı yeniden başlatıp kontrol et.');}
    backupBusy=false;backupButtons();
  };
  function diagnostics(){
    const p=M.parseProfileWire(prefs.virtualProfile), label=kind==='demo'?'Sanal Mino':kind==='ble'?'Şifreli Bluetooth':'Bağlantı yok';
    $('diag-link').textContent=label+' · '+(stage==='on'?'bağlı':stage==='wait'?'bekleniyor':'çevrimdışı')+(kind==='ble'?' · Bluetooth MTU '+nativeMtu:'');
    $('diag-profile').textContent=p?(p.version===2?'Yerel profil v2 · '+Math.floor(p.activeSeconds/3600)+' saat aktif deneyim':'Yerel profil v1 · eski biçim'):'Yerel profil henüz doğrulanmadı.';
    $('diag-firmware').textContent=fwRobot?'Robot OTA: '+fwRobot.phase+' / '+(fwRobot.error||'bilinmiyor')+(fwPendingHere()?' · kurulum sonucu bekleniyor':''):'Robot OTA bilgisi yok.';
    $('diag-check').textContent=lastBackupCheck||'GitHub kontrol zamanı henüz yok.';
    if(backupExpected&&stage==='on'&&kind==='demo'&&validWire(activeProfileWire)){
      const got=M.parseProfileWire(activeProfileWire),want=M.parseProfileWire(backupExpected);
      if(got.name===want.name&&got.version>=want.version&&got.activeSeconds>=want.activeSeconds&&got.interactions>=want.interactions&&got.touches>=want.touches&&got.feeds>=want.feeds&&got.pets>=want.pets&&got.lessons>=want.lessons&&got.confirmed>=want.confirmed&&got.wins>=want.wins&&got.rounds>=want.rounds&&got.peakBond>=want.peakBond&&(got.memoryFlags&want.memoryFlags)===want.memoryFlags&&got.dayOrdinal>=want.dayOrdinal&&(got.dayOrdinal!==want.dayOrdinal||got.dailySeconds>=want.dailySeconds)){backupExpected='';clearTimeout(backupVerifyTimer);backupStatus('Sanal Mino yedekten açıldı; yaşam kaydı doğrulandı.');}
    }
    backupButtons();fwButtons();
  }
  // --- Dongu ---
  setInterval(() => {
    const t = now(); if(!fwFlashing){gesture.tick(t); session.tick(t);} if (kind === 'wifi') wifi.tick(t, now);
  }, 30);
  setInterval(() => {
    if (session.live && stage !== 'on') { trouble(''); if (headAtOpen === null) headAtOpen = mirror.state.head; setStage('on'); if(kind==='ble')offerSync(); }
    else if (stage === 'on' && session.on && session.weak) setStage('wait', 'Sinyal zayıf…');
    if (kind === 'wifi' && session.on && wifi.trouble && stage !== 'on') { const p = { pin: 'PIN hatalı.', kilit: 'Çok fazla hatalı PIN; biraz bekle.', eski: 'Robotun yazılımı eski. v0.8 veya sonrası gerekir.', yok: 'Adrese ulaşılamadı. Telefon ve robot aynı ağda mı?' }[wifi.trouble]; trouble(p); if (wifi.trouble !== 'yok') lost(p || 'Wi-Fi bağlantısı kurulamadı'); }
    if(kind==='ble'&&stage==='on'&&syncPhase==='pending'&&!fwBusy&&!fwPendingHere())offerSync();
    if(native&&kind==='ble'&&stage==='on'&&fwQueryEpoch!==epoch&&!fwBusy){fwQueryEpoch=epoch;native.post({op:'firmwareCheck'});}
    else if(kind!=='ble'&&fwRobot&&!fwBusy){fwRobot=fwCandidate=null;fwReady=false;fwClearAlert();$('firmware-current').textContent='Robot sürümü için şifreli Bluetooth ile bağlan.';fwButtons();}
    refresh();
  }, 150);
  updatePairLabel(); $('lat').value = prefs.lat; $('lon').value = prefs.lon; $('ai-url').value = prefs.url; ranges();
  $('about').textContent = 'Mino Apk Android ' + VERSION + ' · Sanal Mino çevrimdışı devam eder; gerçek robot bağlanınca aktarım yönünü seçersin.';
  setStage('off'); refresh();
  window.MinoTest = { session, mirror, connect, send, get stage() { return stage; }, get kind() { return kind; }, get life() { return M.lifeView(stage==='on'?mirror.state:null,currentProfile()); }, get profile(){return currentProfile();} };
  if (native) {native.post({ op: 'hello' });save();}
  connect(native&&pairedId()&&prefs.last==='ble'?'ble':'demo');
  installedCelebration();checkUpdate(false);
})();

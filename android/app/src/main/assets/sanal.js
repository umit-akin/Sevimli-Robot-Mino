/* Sanal Mino: robotun gercek yazilimi (testler/sanal_mino.cpp, WebAssembly) ile uygulama arasindaki sahte Bluetooth.
   MainActivity.java ile ayni mesajlari konusur; uygulamanin geri kalani farki bilmez. Donanim yoktur: ses ve motor calismaz. */
(function (root) {
  'use strict';
  class SanalPort {
    /* exec(satir) -> metin (veya Promise). WebAssembly yoksa gelistirme sunucusunun /komut adresi kullanilir. */
    constructor(exec, deliver) { this.exec = exec; this.deliver = deliver; this.queue = Promise.resolve(); this.linked = false; this.ready = false; this.timer = 0; this.store = {}; this.restore = ""; this.restoreModels = ""; this.generation = 0; this.leaving = Promise.resolve(); this.booting = null; }
    ask(line) { const p = this.queue.then(() => this.exec(line)); this.queue = p.catch(() => {}); return p; }
    boot() {
      if (this.ready) return Promise.resolve();
      if (!this.booting) this.booting = (async () => {
        await this.ask('seed ' + (Date.now() >>> 0)); this.demoPin=(await this.ask('demo-pin')).trim(); if(!/^\d{6}$/.test(this.demoPin))throw Error('Simulator authentication'); if(this.restoreModels)await this.ask('models-set '+this.restoreModels);
        // Newborn starts with the firmware's default unknown word models, never pre-trained vocabulary.
        this.restoreModels = ''; await this.ask('serial mode play'); this.ready = true;
      })().finally(() => { this.booting = null; });
      return this.booting;
    }
    async beat() {                                            // robotun saati gercek saatle ilerler
      if (this.beating || !this.linked) return; const gen = this.generation; this.beating = true; const t = performance.now(), ms = Math.min(250, Math.round(t - this.at)); this.at = t;
      try {
        const r = await this.ask('run ' + ms), d = [];
        for (const l of r.split('\n')) if (l[0] === 'N') d.push(l.split(' ')[2]);
        if (d.length && this.linked && gen === this.generation) this.deliver({ t: 'n', d: d });
      } catch (e) { if(gen===this.generation){clearInterval(this.timer); this.timer=0; this.deliver({ t: 'ble', s: 'error', msg: 'Sanal Mino durdu' });} } finally { this.beating = false; }
    }
    post(m) {
      const op = m.op; let gen = this.generation;
      const event = data => { if (gen === this.generation) this.deliver(data); };
      if (op === 'connect') {
        gen = ++this.generation; event({ t: 'ble', s: 'connect' });
        (async () => {
          await this.leaving; if(gen!==this.generation)return;
          await this.boot(); if(gen!==this.generation)return;
          if(this.restore) await this.ask('profile-set ' + this.restore);
          if(gen!==this.generation)return;
          this.restore=''; await this.ask('conn 160'); if(gen!==this.generation)return;
          this.linked=true; this.at=performance.now(); if(!this.timer)this.timer=setInterval(()=>this.beat(),40);
          event({t:'ble',s:'ready',mtu:160});
        })().catch(()=>event({t:'ble',s:'error',msg:'Sanal Mino açılamadı'}));
      }
      else if (op === 'write') this.ask('write ' + this.demoPin + '|' + m.text.replace(/%/g, '%25').replace(/\n/g, '%0A').replace(/\+/g, '%2B')).then(r => event({ t: 'ack', id: m.id, ok: /ok/.test(r) })).catch(()=>event({t:'ack',id:m.id,ok:false}));
      else if (op === 'profile') this.snapshot().then(text => event({ t: 'profile', id:m.id, ok: !!text, text })).catch(()=>event({t:'profile',id:m.id,ok:false}));
      else if (op === 'read') this.ask('read cfg').then(r => event({ t: 'read', ok: /^R /.test(r), text: r.replace(/^R /, '').split('\n')[0] })).catch(()=>event({t:'read',ok:false}));
      else if (op === 'close') this.leave();
      else if (op === 'side') this.ask(m.line).catch(()=>{});
      else if (op === 'save') this.store = m.data;
    }
    async snapshot() { return (await this.ask('profile')).trim(); }
    async models() { return (await this.ask('models')).trim(); }
    leave() {
      const was = this.linked; ++this.generation; this.linked = false; clearInterval(this.timer); this.timer = 0;
      this.leaving = this.leaving.then(async()=>{ if(was){await this.ask('write '+this.demoPin+'|unlink'); await this.ask('run 150');} await this.ask('drop'); }).catch(()=>{});
      return this.leaving;
    }
    load() { return '{}'; }
  }
  root.SanalPort = SanalPort;
  /* Nerede calisiyorsak ona uygun sanal robot; yoksa null */
  root.sanalExec = async function () {
    if (typeof root.SanalMinoWasm === 'undefined' && root.SANAL_WASM_URL !== '') await new Promise(r => { const s = document.createElement('script'); s.src = root.SANAL_WASM_URL || 'sanal_mino.js'; s.onload = r; s.onerror = r; document.head.appendChild(s); });
    if (typeof root.SanalMinoWasm !== 'undefined') { const m = await root.SanalMinoWasm(); const f = m.cwrap('mino_komut', 'string', ['string']); return l => f(l); }
    if (/^http/.test(location.protocol)) { const t = await fetch('komut', { method: 'POST', body: 'log' }).catch(() => null); if (t && t.ok) return l => fetch('komut', { method: 'POST', body: l }).then(r => r.text()); }
    return null;
  };
})(typeof self !== 'undefined' ? self : this);

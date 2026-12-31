/* Mino'nun basi: robotun ekranindaki goruntunun aynisi, govdesiz bir kafanin icinde. Bas, robotun servo acisiyla doner.
   Kafa bicimi cad/mino.scad tasarimindan: yumusak koseli kabuk, one bakan cam, derinlik icin ust uste katmanlar. */
(function (root, make) {
  if (typeof module === 'object' && module.exports) module.exports = make(); else root.Bas = make();
})(typeof self !== 'undefined' ? self : this, function () {
  'use strict';
  const rad = Math.PI / 180;
  function blob(c, x, y, w, h, r) {                           // yumusak koseli dikdortgen
    const a = w / 2, b = h / 2, k = Math.min(r, a, b); c.beginPath();
    c.moveTo(x - a + k, y - b); c.bezierCurveTo(x - a * .3, y - b - h * .018, x + a * .3, y - b - h * .018, x + a - k, y - b); c.quadraticCurveTo(x + a, y - b, x + a, y - b + k);
    c.lineTo(x + a, y + b - k); c.quadraticCurveTo(x + a, y + b, x + a - k, y + b);
    c.bezierCurveTo(x + a * .3, y + b + h * .012, x - a * .3, y + b + h * .012, x - a + k, y + b); c.quadraticCurveTo(x - a, y + b, x - a, y + b - k);
    c.lineTo(x - a, y - b + k); c.quadraticCurveTo(x - a, y - b, x - a + k, y - b); c.closePath();
  }
  const mix = (a, b, t) => Math.round(a + (b - a) * t);
  class Head {
    constructor(canvas) {
      this.canvas = canvas; this.ctx = canvas.getContext('2d'); this.pan = this.tilt = 0; this.glow = 0; this.bounce = 0; this.sleep = 0; this.dim = 1;
      this.panel = document.createElement('canvas'); this.panel.width = 128; this.panel.height = 64; this.big = document.createElement('canvas'); this.big.width = 512; this.big.height = 256;
      this.accessories = {}; this.bits = null; this.setScreen(new Uint8Array(1024)); this.resize();
    }
    resize() {
      const d = Math.min(3, window.devicePixelRatio || 1), w = this.canvas.clientWidth || 320, h = this.canvas.clientHeight || 240;
      if (this.canvas.width !== Math.round(w * d) || this.canvas.height !== Math.round(h * d)) { this.canvas.width = Math.round(w * d); this.canvas.height = Math.round(h * d); }
      this.d = d; this.w = w; this.h = h;
    }
    setScreen(s) {                                            // robotun ekran bellegi: 8 satirlik seritler
      if (this.bits === s) return; this.bits = s;
      const g = this.panel.getContext('2d'), img = g.createImageData(128, 64); let n = 0;
      for (let y = 0; y < 64; y++) for (let x = 0; x < 128; x++) if ((s[(y >> 3) * 128 + x] >> (y & 7)) & 1) { const i = (y * 128 + x) * 4; img.data[i] = 118; img.data[i + 1] = 236; img.data[i + 2] = 217; img.data[i + 3] = 255; n++; }
      g.putImageData(img, 0, 0); const b = this.big.getContext('2d'); b.clearRect(0, 0, 512, 256); b.imageSmoothingEnabled = false; b.drawImage(this.panel, 0, 0, 512, 256); this.lit = n / 8192;
    }
    tap() { this.bounce = 1; }
    /* pose: robotun bildirdigi aci. Aradaki kareler yumusatilir; 100 ms'de bir gelen aci kesik gorunmez. */
    draw(dt, pose) {
      // Fiziksel robotun limitleri daha dar (pan <30°, tilt <13°). Eski veya
      // bozuk bir paket gelse bile perspektifin ters/negatif hale gelmesi engellenir.
      const safe=(v,limit)=>Number.isFinite(v)?Math.max(-limit,Math.min(limit,v)):0;
      dt=Number.isFinite(dt)?Math.max(0,Math.min(100,dt)):0;
      const e = 1 - Math.exp(-dt / 70), c = this.ctx, W = this.w, H = this.h; this.pan += (safe(pose.pan,45) - this.pan) * e; this.tilt += (safe(pose.tilt,25) - this.tilt) * e; this.bounce *= Math.exp(-dt / 130); this.sleep += ((pose.asleep ? 1 : 0) - this.sleep) * (1 - Math.exp(-dt / 400)); this.dim += ((pose.live ? 1 : .55) - this.dim) * e;
      c.setTransform(this.d, 0, 0, this.d, 0, 0); c.clearRect(0, 0, W, H);
      const acc = typeof Aksesuar !== 'undefined' ? Aksesuar.normalize(this.accessories) : {};
      const decorated = acc.top && (acc.top !== 'none' || acc.bow || acc.back !== 'none');
      const s = Math.min(W / (decorated ? 354 : 330), H / (decorated ? 330 : 262)) * (1 - this.bounce * .045), cx = W / 2, cy = H * (decorated ? .57 : .5) + this.bounce * 7 * s + this.sleep * 5 * s;
      const pan = this.pan * rad * 1.25, tilt = this.tilt * rad * 1.5, sx = Math.sin(pan), cxp = Math.cos(pan), sy = Math.sin(tilt), cyp = Math.cos(tilt);
      // golge
      c.save(); c.globalAlpha = .34; c.fillStyle = '#04100f'; c.beginPath(); c.ellipse(cx - sx * 20 * s, H * .5 + 121 * s, 96 * s, 9 * s, 0, 0, 7); c.fill(); c.restore();
      // kabuk: arkadan one katmanlar. z: -1 arka, +1 on. Yonler mekanik/kaynak/montaj.scad ile ayni: pan + bakana gore saga, tilt + one egilme.
      const at = z => [cx + sx * z * 74 * s, cy + sy * z * 74 * s], N = 26;
      const [ax,ay]=at(-.12); if(decorated) Aksesuar.draw(c,acc,'back',ax,ay,s,cxp,cyp);
      for (let i = 0; i <= N; i++) {
        const t = i / N, z = -1 + 1.72 * t, r = Math.pow(Math.sin(Math.min(1, .16 + t * 1.02) * Math.PI / 2), .62), [x, y] = at(z), shade = .60 + .40 * t;
        c.fillStyle = 'rgb(' + mix(28, 236, shade * this.dim) + ',' + mix(38, 233, shade * this.dim) + ',' + mix(40, 224, shade * this.dim) + ')'; blob(c, x, y, 268 * s * r * cxp, 206 * s * r * cyp, 78 * s * r); c.fill();
      }
      const [fx, fy] = at(.72), kx = cxp * s, ky = cyp * s;
      // isik: ustten gelen yumusak parlaklik
      c.save(); blob(c, fx, fy, 268 * kx, 206 * ky, 78 * s); c.clip(); const g = c.createLinearGradient(0, fy - 103 * s, 0, fy + 103 * s); g.addColorStop(0, 'rgba(255,255,255,' + .30 * this.dim + ')'); g.addColorStop(.34, 'rgba(255,255,255,0)'); g.addColorStop(1, 'rgba(20,40,44,.26)'); c.fillStyle = g; c.fillRect(0, 0, W, H); c.restore();
      // cam ve cercevesi — on the back half of the celebratory turn the screen is not visible.
      const [gx, gy] = at(.86);
      if(!pose.rear){ c.fillStyle = 'rgba(12,28,32,.30)'; blob(c, fx + (gx - fx) * .4, fy + (gy - fy) * .4 + 1.5 * s, 230 * kx, 163 * ky, 58 * s); c.fill();
      c.fillStyle = '#0c1c22'; blob(c, gx, gy, 222 * kx, 155 * ky, 54 * s); c.fill();
      c.save(); blob(c, gx, gy, 222 * kx, 155 * ky, 54 * s); c.clip();
      // robotun ekrani, piksel piksel ayni
      const pw = 196 * kx, ph = 98 * ky; c.globalAlpha = this.dim < .8 ? .5 : 1; if (this.lit > .002) { c.shadowColor = 'rgba(90,230,208,.55)'; c.shadowBlur = 9 * s * this.d; } c.imageSmoothingEnabled = false; c.drawImage(this.big, gx - pw / 2, gy - ph / 2, pw, ph); c.shadowBlur = 0; c.globalAlpha = 1;
      const q = c.createLinearGradient(gx - 111 * kx, gy - 78 * ky, gx + 40 * kx, gy + 60 * ky); q.addColorStop(0, 'rgba(255,255,255,.13)'); q.addColorStop(.42, 'rgba(255,255,255,.03)'); q.addColorStop(.43, 'rgba(255,255,255,0)'); c.fillStyle = q; c.fillRect(gx - 111 * kx, gy - 78 * ky, 222 * kx, 156 * ky); c.restore();
      }else{ c.strokeStyle='rgba(65,83,87,.3)';c.lineWidth=2*s;blob(c,fx,fy,248*kx,186*ky,72*s);c.stroke(); }
      // dokunmatik noktasi: gercek robotta dokunulan yer
      const [tx, ty] = at(.05); c.fillStyle = 'rgba(30,54,58,' + (.35 + this.bounce * .5) + ')'; c.beginPath(); c.ellipse(tx, ty - 101 * s * cyp + sy * 6 * s, 9 * s, 2.6 * s, 0, 0, 7); c.fill();
      if(decorated) Aksesuar.draw(c,acc,'front',fx,fy,s,cxp,cyp);
      this.box = { x: gx, y: gy, w: 268 * s, h: 206 * s };
      if (pose.hold > 0) { c.strokeStyle = '#ff9d7a'; c.lineWidth = 4 * s; c.lineCap = 'round'; c.beginPath(); c.arc(cx, cy, 124 * s, -Math.PI / 2, -Math.PI / 2 + Math.PI * 2 * pose.hold); c.stroke(); }
    }
  }
  return { Head };
});

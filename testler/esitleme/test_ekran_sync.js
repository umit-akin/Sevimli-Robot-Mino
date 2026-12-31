'use strict';
const assert=require('node:assert/strict'), M=require('../../android/app/src/main/assets/mino.js');
// Repeat-only PackBits for a known 1024-byte OLED frame, small enough for BLE chunks.
const bitmap = fill => new Uint8Array(1024).fill(fill);
const packed = fill => new Uint8Array(Array.from({length:8},()=>[254,fill]).flat());
const frame=(id,fill,cut=5)=>{
 const data=packed(fill),n=Math.ceil(data.length/cut),sum=M.check(bitmap(fill),1024);
 return Array.from({length:n},(_,i)=>Uint8Array.from([80,id,i,n,sum,...data.slice(i*cut,(i+1)*cut)]));
};
const m=new M.Mirror();let draws=0;m.onPicture=()=>draws++;
for(const b of frame(1,0x11))m.feed(b,10);
assert.equal(m.picId,1);assert.deepEqual(m.screen,bitmap(0x11));assert.equal(draws,1);
const next=frame(2,0x22);
m.feed(next[0],20);m.feed(next[2],30); // missing fragment
assert.equal(m.picId,1);assert(m.torn);assert.deepEqual(m.screen,bitmap(0x11));
for(const b of next)m.feed(b,50);assert.equal(m.picId,2);assert.equal(draws,2);
for(const b of next)m.feed(b,60);assert.equal(draws,2); // retransmission without repaint
const malformed=frame(3,0x33);malformed[1][4]^=1;
for(const b of malformed)m.feed(b,70);
assert.equal(m.picId,2);assert.deepEqual(m.screen,bitmap(0x22));assert(m.torn);
for(const b of [Uint8Array.of(80,0,0,1,0,255,0),Uint8Array.of(80,3,0,0,0,255,0),Uint8Array.of(80,3,1,1,0,255,0),Uint8Array.of(80,3,0,255,0,255,0)]){m.feed(b,80);assert.equal(m.picId,2);assert.equal(m.picTry,null);}
const huge=Uint8Array.from([80,3,0,1,0,...new Uint8Array(1041)]);m.feed(huge,90);assert.equal(m.picId,2);
assert.equal(M.fromHex('a0f').length,0);assert.equal(M.fromHex('0g').length,0);assert.deepEqual([...M.fromHex('01fF')],[1,255]);
const duplicate=frame(255,0x55);m.feed(duplicate[0],100);m.feed(duplicate[1],110);m.feed(duplicate[1],120);
for(const b of duplicate.slice(2))m.feed(b,140);assert.equal(m.picId,255);assert.deepEqual(m.screen,bitmap(0x55));
for(const b of frame(1,0x66))m.feed(b,160);assert.equal(m.picId,1);assert.deepEqual(m.screen,bitmap(0x66));
// Progressing BLE fragments are never restarted just because the last state packet
// announces a picture; a stuck first fragment is repaired even with nonstop events.
const sent=[],session=new M.Session({send:c=>sent.push(c)});session.open(1,true);session.acked(true,2);
function state(pic,t,head=0){const b=new Uint8Array(20);b[0]=83;b[5]=M.F.LINK;b[16]=pic;b[17]=head;b[19]=M.check(b,19);session.mirror.feed(b,t);}
state(0,10);
const split=frame(4,0x44,2);session.mirror.feed(split[0],10);
for(let i=1;i<split.length;i++){const t=10+i*150;state(4,t);session.mirror.feed(split[i],t);session.tick(t);if(session.busy)session.acked(true,t+1);}
assert.equal(session.mirror.picId,4);assert(!sent.includes('pic'),'progressing image interrupted');
const stalled=frame(5,0x30);session.mirror.feed(stalled[0],1250);state(4,1250);
for(let i=1;i<=12;i++){
 const t=1250+i*100,b=Uint8Array.from([69,i,8,1,0,0,0]);b[6]=M.check(b,6);
 state(4,t,i-1);session.mirror.feed(b,t);session.tick(t);if(session.busy)session.acked(true,t+1);
}
assert(sent.includes('pic'),'event stream concealed stalled picture');assert.equal(session.mirror.picId,4);
console.log('GECTI ekran: parca sinirlari, tekrar/eksik/bozuk paket, kimlik tasmasi, durmus kare ve olay sirasinda kurtarma');

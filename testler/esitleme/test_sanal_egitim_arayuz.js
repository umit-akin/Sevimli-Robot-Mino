/* Explicit virtual microphone: DOM and bridge contract, no simulator acceleration. */
'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm'),path=require('node:path');
const assets=path.resolve(__dirname,'../../android/app/src/main/assets');
const M=require(assets+'/mino.js'),A=require(assets+'/aksesuar.js'),U=require(assets+'/guncelleme.js');
const html=fs.readFileSync(assets+'/index.html','utf8');
class Node{
  constructor(id=''){this.id=id;this.dataset={};this.value='';this.textContent='';this.hidden=false;this.disabled=false;this.checked=false;this.children=[];this.style={setProperty(){}};const s=new Set();this.classList={add:(...a)=>a.forEach(x=>s.add(x)),remove:(...a)=>a.forEach(x=>s.delete(x)),contains:x=>s.has(x),toggle:(x,v)=>v?s.add(x):s.delete(x)};}
  set innerHTML(_){this.children=[new Node(),new Node()];}get firstChild(){return this.children[0]||(this.children[0]=new Node());}get lastChild(){return this.children.at(-1)||this.firstChild;}get lastElementChild(){return this.lastChild;}
  appendChild(n){this.children.push(n);}append(...n){n.forEach(x=>this.appendChild(x));}setAttribute(){}removeAttribute(){}addEventListener(){}querySelector(){return null;}focus(){}get offsetWidth(){return 300;}
}
const nodes=new Map([...html.matchAll(/\bid="([^"]+)"/g)].map(m=>[m[1],new Node(m[1])]));
const get=id=>{assert(nodes.has(id),'HTML element '+id);return nodes.get(id);};
const single=new Node(),posted=[],spoken=[],intervals=new Map();let fakePort,painted,pose,raf;
class Port{
  constructor(exec,deliver){this.deliver=deliver;fakePort=this;}
  post(m){posted.push(m);if(m.op==='connect')this.deliver({t:'ble',s:'ready',mtu:160});else if(m.op==='write')this.deliver({t:'ack',id:m.id,ok:true});else if(m.op==='side')spoken.push(m.line);}
  async snapshot(){return '';}async models(){return '';}async leave(){}
  state(level,activity=0,detail=0,label=0){const b=Buffer.alloc(20);b[0]=83;b[5]=M.F.LINK;b[6]=activity;b[7]=detail;b[8]=label;b[9]=b[10]=b[11]=80;b[15]=level;b[18]=2;b[19]=M.check(b,19);this.deliver({t:'n',d:[b.toString('hex')]});}
}
class Head{setScreen(bits){painted=bits;}draw(dt,p){pose=p;}resize(){}}
const document={getElementById:get,querySelector:()=>single,querySelectorAll:()=>[],createElement:()=>new Node(),documentElement:new Node(),addEventListener(){}};
const context={document,Mino:M,Bas:{Head},Aksesuar:A,Guncelleme:U,SanalPort:Port,performance:{now:()=>1000},console,
  Date,Uint8Array,Map,Set,Promise,Math,JSON,Number,Array,Object,Error,RegExp,setTimeout:(fn,ms)=>setTimeout(fn,ms).unref(),clearTimeout,setInterval:(fn,ms)=>{intervals.set(ms,fn);return 0;},clearInterval(){},requestAnimationFrame(cb){raf=cb;},addEventListener(){},sanalExec:async()=>()=>'',
  MinoNative:{version:()=> '0.9.5',load:()=> '{}',pairedId:()=> '123456789abc',post(m){posted.push(JSON.parse(m));}}};
context.window=context;vm.createContext(context);vm.runInContext(fs.readFileSync(assets+'/app.js','utf8'),context);
const refresh=()=>intervals.get(150)(),flush=()=>new Promise(r=>setImmediate(r));
let passed=0;function check(name,fn){fn();passed++;console.log('GECTI '+name);}
(async()=>{
  await flush();assert(fakePort);const t=context.MinoTest;assert.equal(t.kind,'demo');
  fakePort.state(1);refresh();assert.equal(t.stage,'on');
  check('Saat komutu yerel HHMMSS biçiminde, tek gönderim',()=>{assert.equal(posted.filter(m=>m.op==='write'&&/^clock [0-9]{6}$/.test(m.text)).length,1);refresh();assert.equal(posted.filter(m=>m.op==='write'&&/^clock [0-9]{6}$/.test(m.text)).length,1);});
  check('Sanal mikrofon sadece sanal bağlantıda ve Bebek kilidi',()=>{
    assert.equal(get('demo-training').hidden,false);assert.equal(get('demo-word').disabled,true);assert.equal(get('demo-say').disabled,true);assert.equal(get('demo-prompt').disabled,true);
    get('demo-word').value='8';get('demo-say').onclick();get('demo-prompt').onclick();assert.deepEqual(spoken,[]);
  });
  fakePort.state(2);refresh();
  check('Çocuk evresinde 16 gerçek örnek etiketi (otomatik örnek yok)',()=>{
    assert.equal(get('demo-word').disabled,false);assert.equal(get('demo-word').children.length,16);
    assert.deepEqual(get('demo-word').children.map(n=>n.value),Array.from({length:16},(_,i)=>String(i)));
    assert.deepEqual(spoken,[]);for(let l=0;l<16;l++){get('demo-word').value=String(l);get('demo-say').onclick();}
    assert.deepEqual(spoken,Array.from({length:16},(_,i)=>'say '+i));
  });
  check('Bir tıklama bir örnek; geçersiz / komut enjekte eden değer reddedilir',()=>{
    const n=spoken.length;for(const bad of ['','16','-1','5 1.1','know 1','NaN']){get('demo-word').value=bad;get('demo-say').onclick();}
    assert.equal(spoken.length,n);get('demo-word').value='12';get('demo-say').onclick();assert.equal(spoken.length,n+1);assert.equal(spoken.at(-1),'say 12');
  });
  check('Dersin dinleme evresinde gösterilen etiketi elle söyle',()=>{
    fakePort.state(2,M.A.LESSON,1,7);refresh();assert.equal(get('demo-prompt').disabled,true);
    const before=spoken.length;get('demo-prompt').onclick();assert.equal(spoken.length,before);
    let sent=0;for(const [activity,phase,label] of [[M.A.LESSON,2,5],[M.A.LESSON,5,0],[M.A.TEACH,0,14]]){
      fakePort.state(2,activity,phase,label);refresh();assert.equal(get('demo-prompt').disabled,false);assert.equal(spoken.length,before+sent);
      get('demo-prompt').onclick();sent++;assert.equal(spoken.at(-1),'say '+label);
    }
    fakePort.state(2,M.A.LESSON,2,255);refresh();assert.equal(get('demo-prompt').disabled,true);get('demo-prompt').onclick();assert.equal(spoken.length,before+3);
  });
  await t.connect('wifi');assert.equal(t.kind,'demo');
  get('robot-id2').value='MINO-123456789abc';get('pin2').value='012345';get('pair2').onclick();await flush();await flush();
  assert(posted.some(m=>m.op==='connect'&&m.robotId==='123456789abc'&&m.code==='012345'));assert.equal(get('pin2').value,'');
  context.fromNative({t:'ble',s:'ready',mtu:160});
  check('Fiziksel bağlantıya geçerken sanal mikrofon gizli ve eski tıklama etkisiz',()=>{
    assert.equal(t.kind,'ble');assert.equal(get('demo-training').hidden,true);const before=spoken.length;
    get('demo-word').value='4';get('demo-say').onclick();get('demo-prompt').onclick();assert.equal(spoken.length,before);
  });
  check('Gerçek robotta ilk ekran gelene kadar sahte yüz yok',()=>{
    const b=new Uint8Array(20);b[0]=83;b[3]=20;b[5]=M.F.LINK;b[15]=2;b[19]=M.check(b,19);
    t.mirror.feed(b,1000);refresh();raf();assert.equal(t.stage,'on');assert.match(get('caption').textContent,/ekranı bekleniyor/);assert(painted.every(v=>v===0));assert.equal(pose.pan,10);
  });
  check('Gerçek OLED yerel kutlamadan önce gelir, zayıf hatta son kare korunur',()=>{
    const oled=new Uint8Array(1024).fill(0x5a),packed=Array.from({length:8},()=>[254,0x5a]).flat();
    t.mirror.feed(Uint8Array.from([80,1,0,1,M.check(oled,1024),...packed]),1010);
    get('stage').classList.add('update-cheer');raf();assert.deepEqual([...painted],[...oled]);assert.equal(pose.rear,false);
    t.session.weak=true;refresh();raf();assert.equal(t.stage,'wait');assert.deepEqual([...painted],[...oled]);assert.equal(pose.pan,10);assert.equal(pose.live,false);assert.match(get('caption').textContent,/Son alınan ekran/);
  });
  context.fromNative({t:'life',s:'stop'});assert.equal(t.kind,'');
  context.fromNative({t:'life',s:'start'});await flush();await flush();
  check('Ön plana dönünce önceki kayıtlı Bluetooth bağlantısı denenir',()=>assert.equal(t.kind,'ble'));
  console.log('GECTI '+passed+'/'+passed+' sanal mikrofon ve gerçek OLED arayüz grubu');
})().catch(e=>{console.error(e);process.exitCode=1;});

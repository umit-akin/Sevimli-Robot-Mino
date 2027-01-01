/* Independent DOM/bridge contract and deterministic clock test.
 * No real phone, BLE connection, HTTP download or physical installation. */
'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm'),path=require('node:path');
const assets=path.resolve(__dirname,'../../android/app/src/main/assets');
const M=require(assets+'/mino.js'),A=require(assets+'/aksesuar.js'),U=require(assets+'/guncelleme.js');
const html=fs.readFileSync(assets+'/index.html','utf8');
class Node {
  constructor(id=''){
    this.id=id;this.dataset={};this.value='';this.textContent='';this.hidden=false;this.disabled=false;this.checked=false;
    this.children=[];this.style={setProperty(){}};this.attrs={};this.events={};const s=new Set();
    this.classList={add:(...a)=>a.forEach(x=>s.add(x)),remove:(...a)=>a.forEach(x=>s.delete(x)),contains:x=>s.has(x),toggle:(x,v)=>v?s.add(x):s.delete(x)};
  }
  set innerHTML(_){this.children=[new Node(),new Node()];}
  get firstChild(){return this.children[0]||(this.children[0]=new Node());}
  get lastChild(){return this.children.at(-1)||this.firstChild;}
  get lastElementChild(){return this.lastChild;}
  appendChild(n){this.children.push(n);} append(...n){n.forEach(x=>this.appendChild(x));}
  setAttribute(k,v){this.attrs[k]=String(v);}removeAttribute(k){delete this.attrs[k];if(k==='value')this.value=undefined;}
  addEventListener(k,f){this.events[k]=f;} querySelector(){return null;}scrollIntoView(){}focus(){}
  getBoundingClientRect(){return {left:0,top:0};} get offsetWidth(){return 300;}
}
function make(){
  const nodes=new Map([...html.matchAll(/\bid="([^"]+)"/g)].map(m=>[m[1],new Node(m[1])]));
  const get=id=>{assert(nodes.has(id),id+' missing');return nodes.get(id);};
  const tops=['none','ears','antenna','hat'].map(v=>Object.assign(new Node(),{dataset:{accTop:v}}));
  const backs=['none','spikes','dino'].map(v=>Object.assign(new Node(),{dataset:{accBack:v}}));
  const single=new Node(),posted=[];let prefs=JSON.stringify({last:'ble'}),clock=1000,id=0;const timers=new Map();
  function advance(delta){
    const end=clock+delta;
    for(;;){
      const next=[...timers].filter(([,t])=>t.at<=end).sort((a,b)=>a[1].at-b[1].at||a[0]-b[0])[0];
      if(!next)break;timers.delete(next[0]);clock=next[1].at;next[1].fn();
    }
    clock=end;
  }
  const document={getElementById:get,querySelector:()=>single,querySelectorAll:s=>s==='[data-acc-top]'?tops:s==='[data-acc-back]'?backs:[],createElement:()=>new Node(),documentElement:new Node(),addEventListener(){}};
  class Head{constructor(){this.accessories={};}setScreen(){}draw(){}resize(){}}
  const context={document,Mino:M,Bas:{Head},Aksesuar:A,Guncelleme:U,performance:{now:()=>clock},console,Date,Uint8Array,Map,Set,Promise,Math,JSON,Number,Array,Object,Error,RegExp,
    setTimeout:(fn,delay)=>{timers.set(++id,{at:clock+delay,fn});return id;},clearTimeout:k=>timers.delete(k),setInterval:()=>0,clearInterval(){},requestAnimationFrame(){},addEventListener(){},
    sanalExec:()=>new Promise(()=>{}),MinoNative:{pairedId:()=> '123456abcdef',version:()=> '0.9.7',load:()=>prefs,post(s){const m=JSON.parse(s);posted.push(m);if(m.op==='save')prefs=m.data;}}};
  context.window=context;vm.createContext(context);vm.runInContext(fs.readFileSync(assets+'/app.js','utf8'),context);
  return {get,posted,advance,native:m=>context.fromNative(m),prefs:()=>JSON.parse(prefs)};
}
const tag='v0.9.7',profile='1234abcd',capacity=0x1e0000,name='Mino-C3-'+tag+'-ota-'+profile+'.mino';
const packet=(s,props={})=>Object.assign({t:'firmware',s,version:9006,profile,phase:'I',error:'-',robotId:'123456abcdef',capacity},props);
async function candidate(x){
  const req=x.posted.find(y=>y.op==='http');
  assert(req);assert.equal(req.url,U.API);
  x.native({t:'http',id:req.id,code:200,body:JSON.stringify([{tag_name:tag,draft:false,assets:[{name,browser_download_url:U.RELEASES+'/download/'+tag+'/'+name,size:70000,digest:'sha256:'+'2'.repeat(64)}]}])});
  await new Promise(r=>setImmediate(r));
  x.native(packet('info'));
  assert.equal(x.get('firmware-install').hidden,false);
  assert.equal(x.get('update-alert').hidden,false);
  assert(!x.posted.some(m=>m.op==='firmwareDownload'||m.op==='firmwareInstall'),'no automatic download/installation');
}
(async()=>{
  const x=make(),g=x.get;await candidate(x);
  const dec=()=>x.posted.filter(m=>m.op==='firmwareDecision');
  const tap=()=>g('head').events.pointerdown({isPrimary:true,clientX:90,clientY:90,preventDefault(){}});
  const key=(repeat=false)=>g('head').events.keydown({key:'Enter',repeat,preventDefault(){}});
  const ask=()=>{x.native(packet('physical',{percent:0,msg:'Onay'}));assert.equal(g('firmware-decision').hidden,false);};
  ask();tap();assert.equal(dec().length,0);x.advance(2999);assert.equal(dec().length,0);x.advance(1);
  assert.equal(dec().at(-1).yes,false);assert.equal(g('firmware-decision').hidden,true);
  ask();tap();x.advance(2999);tap();assert.equal(dec().at(-1).yes,true);assert.equal(dec().length,2);x.advance(10);assert.equal(dec().length,2);
  ask();key();key(true);assert.equal(dec().length,2);x.advance(2999);key();assert.equal(dec().at(-1).yes,true);assert.equal(dec().length,3);
  ask();tap();x.native(packet('flash',{percent:1,msg:'Aktarım'}));x.advance(3000);
  assert.equal(dec().length,3,'robot approval from physical touch cancels pending app timer');
  assert.equal(g('firmware-decision').hidden,true);assert.equal(g('firmware-progress').value,1);assert(g('stage').classList.contains('update-excited'));
  ask();g('firmware-no').onclick();assert.equal(dec().at(-1).yes,false);
  x.native(packet('declined',{phase:'D',msg:'Robot reddetti'}));
  assert.equal(g('firmware-install').hidden,true);assert.equal(g('update-alert').hidden,true);
  assert.equal(g('firmware-progress').hidden,true);
  x.native(packet('info',{phase:'D'}));assert.equal(g('firmware-install').hidden,true);
  /* Separate successful transfer: only after receiving the native reboot event
     queue the bounded, delayed reconnect and keep the pending target across it. */
  const y=make();await candidate(y);y.native(packet('physical',{percent:0}));
  y.get('firmware-yes').onclick();assert.equal(y.posted.filter(m=>m.op==='firmwareDecision').at(-1).yes,true);
  y.native(packet('flash',{percent:34}));y.native(packet('installing',{percent:100,msg:'Lütfen bekleyiniz'}));
  assert.equal(y.get('firmware-progress').value,100);assert(!y.get('stage').classList.contains('update-excited'));
  y.native(packet('committing',{version:9007,phase:'C',percent:100,msg:'İmza denetleniyor'}));
  assert.equal(y.prefs().pendingFirmware,'9007','target recorded before unknown commit outcome');
  assert.equal(y.get('firmware-cancel').hidden,true,'cannot abort final verification');
  y.native(packet('verify',{version:9007,phase:'C',msg:'Kurulum sonucu bilinmiyor'}));
  assert.equal(y.prefs().pendingFirmware,'9007');
  const connects=()=>y.posted.filter(m=>m.op==='connect').length,num=connects();
  y.native({t:'ble',s:'closed',msg:'Beklenen yeniden başlatma'});
  y.advance(2499);assert.equal(connects(),num);y.advance(1);assert.equal(connects(),num+1);
  y.native(packet('info',{version:9006}));assert.equal(y.prefs().pendingFirmware,'9007','old firmware must not report success');
  y.native(packet('info',{version:9007,phase:'E',error:'boot-check',capacity:0}));
  assert.equal(y.prefs().pendingFirmware,'9007');assert(!y.get('stage').classList.contains('update-cheer'));
  y.native(packet('info',{version:9007,phase:'E',error:'boot-failed',capacity:0}));assert.equal(y.prefs().pendingFirmware,'9007');
  y.native(packet('info',{version:9007,robotId:'abc123abcdef'}));assert.equal(y.prefs().pendingFirmware,'9007','other robot cannot verify target');
  y.native(packet('info',{version:9007,profile:'abcdef12'}));assert.equal(y.prefs().pendingFirmware,'9007','wrong hardware cannot verify');
  y.native(packet('info',{version:9007}));assert.equal(y.prefs().pendingFirmware,'9007');
  assert(y.posted.some(m=>m.op==='firmwareVerificationComplete'));assert(!y.get('stage').classList.contains('update-cheer'));
  y.native(packet('verificationFailed'));assert.equal(y.prefs().pendingFirmware,'9007','native storage failure preserves pending');
  y.native(packet('info',{version:9007}));y.native(packet('verified'));
  assert.equal(y.prefs().pendingFirmware,'');assert(y.get('stage').classList.contains('update-cheer'));
  console.log('GECTI OTA uygulama arayüzü: otomatik indirme yok, tek dokunuş 3000 ms HAYIR, ikinci dokunuş EVET, klavye tekrarı, fiziksel kararın eski zamanlayıcıyı iptali, açık menü, ret kilidi, kurulum, beklenen yeniden bağlanma, yeni sürüm doğrulaması.');
})().catch(e=>{console.error(e);process.exitCode=1;});

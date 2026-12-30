/* DOM/bridge contract test, no real Android network or installer. */
const assert=require('node:assert/strict'), fs=require('node:fs'), vm=require('node:vm'), path=require('node:path');
const assets=path.resolve(__dirname,'../../android/app/src/main/assets');
const A=require(assets+'/aksesuar.js'),U=require(assets+'/guncelleme.js'),M=require(assets+'/mino.js');
const html=fs.readFileSync(assets+'/index.html','utf8');
class Node {
 constructor(id=''){this.id=id;this.dataset={};this.value='';this.textContent='';this.hidden=false;this.disabled=false;this.checked=false;this.children=[];this.style={setProperty(){}};this.attrs={};const s=new Set();this.classList={add:(...a)=>a.forEach(x=>s.add(x)),remove:(...a)=>a.forEach(x=>s.delete(x)),contains:x=>s.has(x),toggle:(x,v)=>v?s.add(x):s.delete(x)};}
 set innerHTML(_){this.children=[new Node(),new Node()];} get firstChild(){return this.children[0]||(this.children[0]=new Node());}get lastChild(){return this.children.at(-1)||this.firstChild;}get lastElementChild(){return this.lastChild;}
 appendChild(n){this.children.push(n);} append(...n){n.forEach(x=>this.appendChild(x));}
 setAttribute(k,v){this.attrs[k]=String(v);}removeAttribute(k){delete this.attrs[k];if(k==='value')this.value=undefined;}
 addEventListener(){} querySelector(){return null;} scrollIntoView(){} focus(){} get offsetWidth(){return 300;}
}
function make(saved={},nativeVersion='0.9.2'){
 const nodes=new Map([...html.matchAll(/\bid="([^"]+)"/g)].map(m=>[m[1],new Node(m[1])]));
 const get=id=>{if(!nodes.has(id))throw Error('Missing HTML element '+id);return nodes.get(id)};
 const tops=['none','ears','antenna','hat'].map(v=>Object.assign(new Node(),{dataset:{accTop:v}}));
 const backs=['none','spikes','dino'].map(v=>Object.assign(new Node(),{dataset:{accBack:v}}));
 const single=new Node(),posted=[];let prefs=JSON.stringify(saved);
 const document={getElementById:get,querySelector:()=>single,querySelectorAll:s=>s==='[data-acc-top]'?tops:s==='[data-acc-back]'?backs:[],createElement:()=>new Node(),documentElement:new Node(),addEventListener(){}};
 class Head{constructor(){this.accessories={};}setScreen(){}draw(){}resize(){}}
 const context={document,Mino:M,Bas:{Head},Aksesuar:A,Guncelleme:U,performance:{now:()=>1000},console,Date,Uint8Array,Map,Set,Promise,Math,JSON,Number,Array,Object,Error,RegExp,
 setTimeout:(fn,ms)=>setTimeout(fn,ms).unref(),clearTimeout,setInterval:()=>0,clearInterval(){},requestAnimationFrame(){},addEventListener(){},sanalExec:()=>new Promise(()=>{}),
 MinoNative:{version:()=>nativeVersion,load:()=>prefs,post(s){const m=JSON.parse(s);posted.push(m);if(m.op==='save')prefs=m.data;}}};
 context.window=context;vm.createContext(context);vm.runInContext(fs.readFileSync(assets+'/app.js','utf8'),context);
 return {get,tops,backs,posted,native:m=>context.fromNative(m),prefs:()=>JSON.parse(prefs)};
}
const flush=()=>new Promise(r=>setImmediate(r));
function release(tag){const name='Mino-Apk-Android-'+tag+'.apk';return {tag_name:tag,draft:false,prerelease:true,body:'Test update',assets:[{name,size:375000,browser_download_url:U.RELEASES+'/download/'+tag+'/'+name}]};}
(async()=>{
 const x=make();const http=()=>x.posted.filter(y=>y.op==='http');const g=x.get;
 assert.equal(http().length,1);assert.equal(http()[0].url,U.API);
 g('update-check').onclick();assert.equal(http().length,1); // no duplicate pending request
 x.native({t:'http',id:http()[0].id,code:200,body:JSON.stringify([release('v0.9.3')])});await flush();
 assert.equal(g('update-alert').hidden,false);assert.match(g('update-alert-text').textContent,/v0.9.3/);
 assert.equal(g('update-install').hidden,false);assert(g('stage').classList.contains('update-cheer'));
 assert.equal(x.posted.filter(y=>y.op==='updateDownload').length,0);
 x.tops.find(b=>b.dataset.accTop==='ears').onclick();assert.equal(JSON.parse(x.prefs().accessories).top,'ears');
 g('acc-bow').onclick();assert.equal(JSON.parse(x.prefs().accessories).bow,true);assert.equal(JSON.parse(x.prefs().accessories).top,'none');
 const y=make(x.prefs());assert.equal(y.get('acc-bow').attrs['aria-pressed'],'true');
 g('update-install').onclick();const download=x.posted.find(y=>y.op==='updateDownload');assert(download);assert(g('stage').classList.contains('update-excited'));assert.equal(g('update-check').disabled,true);
 x.native({t:'update',id:download.id+1,s:'ready'});assert.equal(g('update-install').disabled,true);
 x.native({t:'update',id:download.id,s:'progress',percent:46});assert.equal(g('update-progress').value,46);
 x.native({t:'update',id:download.id,s:'ready'});assert(g('stage').classList.contains('update-cheer'));assert.equal(g('update-install').textContent,'Kurulumu aç');
 g('update-install').onclick();assert(x.posted.some(y=>y.op==='updateInstall'));x.native({t:'update',id:download.id,s:'permission'});assert.match(g('update-status').textContent,/izin ver/);
 x.native({t:'update',id:download.id,s:'error',msg:'İmza uyuşmuyor'});assert.equal(g('update-status').textContent,'İmza uyuşmuyor');assert.equal(g('stage').classList.contains('update-excited'),false);
 g('update-check').onclick();assert.equal(http().length,2);x.native({t:'http',id:http()[1].id,code:0});await flush();assert.match(g('update-status').textContent,/kontrol edilemedi/);
 g('update-check').onclick();x.native({t:'http',id:http()[2].id,code:200,body:'[]'});await flush();assert.equal(g('update-alert').hidden,true);assert.match(g('update-status').textContent,/güncel/);
 x.native({t:'life',s:'start'});assert.equal(http().length,4);
 const future=make({},'0.10.0');assert.match(future.get('update-current').textContent,/0.10.0/);const req=future.posted.find(y=>y.op==='http');future.native({t:'http',id:req.id,code:200,body:JSON.stringify([release('v0.9.3')])});await flush();assert.match(future.get('update-status').textContent,/güncel/);
 const installed=make({pendingUpdate:'0.9.2'});assert(installed.get('stage').classList.contains('update-cheer'));assert.equal(installed.prefs().pendingUpdate,'');
 console.log('GECTI startup/manual/resume, no auto-download, accessory persistence, stale events, progress/cheer, permission/error, offline/current, installed celebration');
})().catch(e=>{console.error(e);process.exitCode=1;});

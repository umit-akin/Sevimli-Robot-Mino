const { chromium }=require('playwright'), path=require('path'), fs=require('fs'), { pathToFileURL }=require('url');
const ROOT=path.resolve(__dirname,'../..'), OUT=path.resolve(process.env.MINO_OUT||path.join(ROOT,'gecici/denetim-v091')), URL=pathToFileURL(path.join(ROOT,'android/app/src/main/assets/index.html')).href;
const checks=[]; const check=(name,ok,detail='')=>{checks.push({name,ok:!!ok,detail});console.log((ok?'GECTI ':'KALDI ')+name+(detail?' — '+detail:''));if(!ok)throw Error(name)};
(async()=>{
 fs.mkdirSync(path.join(OUT,'raporlar'),{recursive:true});fs.mkdirSync(path.join(OUT,'gorseller'),{recursive:true});
 const b=await chromium.launch({executablePath:process.env.MINO_CHROME||undefined,args:['--no-sandbox','--disable-dev-shm-usage','--disable-background-networking']});
 const context=await b.newContext({viewport:{width:390,height:844},deviceScaleFactor:2,isMobile:true,hasTouch:true});
 // Native bridge replaced ONLY in this test harness; independent WASM instances represent phone and remote robot.
 await context.addInitScript(()=>{
   let remote=null, commandHistory=[], failWrites=false, noProfile=false, corrupt=false, stale=false, mtu=128, saveCount=0;
   const send=m=>window.fromNative?.(m);
   window.mockRobot={history:commandHistory,get saveCount(){return saveCount},set failWrites(v){failWrites=v},set noProfile(v){noProfile=v},set corrupt(v){corrupt=v},set stale(v){stale=v},set mtu(v){mtu=v},snapshot:()=>remote?.snapshot(),disconnect:()=>{remote?.leave();send({t:'ble',s:'closed',msg:'Test bağlantı kesildi'});},
     change:async(line)=>{await remote.ask('serial phone '+line);await remote.ask('run 650');}};
   window.MinoNative={load:()=>localStorage.getItem('mock-prefs')||'{}',post(json){const m=JSON.parse(json);
     if(m.op==='save'){localStorage.setItem('mock-prefs',m.data);saveCount++;return;}
     if(m.op==='connect'){
       (async()=>{if(!remote){const ex=await window.sanalExec();remote=new window.SanalPort(ex,x=>{if(x.t==='ble'&&x.s==='ready')x.mtu=mtu;send(x)});await remote.ask('profile');await remote.ask('serial phone name ROBOT');await remote.ask('serial phone volume 73');await remote.ask('run 650');}
       remote.post({op:'connect'});})();return;
     }
     if(!remote)return;
     if(m.op==='profile'){if(noProfile){send({t:'profile',id:m.id,ok:false,text:''});return;}remote.ask('read profile').then(r=>{const w=r.replace(/^R /,'').trim();let bad=w;if(w.length===104){const a=atob(w.replace(/-/g,'+').replace(/_/g,'/'));bad=btoa(a.slice(0,21)+String.fromCharCode(255)+a.slice(22)).replace(/\+/g,'-').replace(/\//g,'_');}if(stale)send({t:'profile',id:m.id-1,ok:true,text:bad});send({t:'profile',id:m.id,ok:/^R /.test(r),text:corrupt?bad:w});});return;}
     if(m.op==='write'){commandHistory.push(m.text);if(failWrites&&/^sync /.test(m.text)){send({t:'ack',id:m.id,ok:false});return;}remote.post(m);return;}
     if(m.op==='read')remote.post(m);
     if(m.op==='close'||m.op==='drop')remote.leave();
   }};
 });
 const p=await context.newPage();const errs=[];p.on('pageerror',e=>errs.push(e.message));const requests=[];p.on('request',r=>{if(/^https?:/.test(r.url()))requests.push(r.url())});
 const wait=async(f,ms=14000)=>{try{await p.waitForFunction(f,{},{timeout:ms});return true}catch{return false}};
 const shot=n=>p.screenshot({path:path.join(OUT,'gorseller',n+'.png')});const tap=s=>p.locator(s).tap();
 const profile=()=>p.evaluate(()=>JSON.parse(localStorage.getItem('mock-prefs')||'{}').virtualProfile||'');
 const connect=async()=>{await tap('nav [data-page="ayar"]');await p.locator('#pin2').fill(String(100000+Math.floor(Math.random()*900000)));await tap('#again');return wait(()=>document.getElementById('sync-dialog').open,22000)};
 try{
  await p.goto(URL);check('Robot olmadan otomatik sanal yaşam',await wait(()=>MinoTest.kind==='demo'&&MinoTest.stage==='on',25000));
  check('İlk profil otomatik kaydedildi',await wait(()=>JSON.parse(localStorage.getItem('mock-prefs')||'{}').virtualProfile?.length===104));await shot('01_sanal_mino');
  await wait(()=>MinoTest.mirror.state?.activity===Mino.A.FREE&&!MinoTest.mirror.has(Mino.F.SPEAK|Mino.F.SLEEP));
  let food=await p.evaluate(()=>MinoTest.mirror.state.food);await tap('[data-cmd="feed"]');check('Sanal besleme',await p.waitForFunction(v=>MinoTest.mirror.state.food>v,food,{timeout:12000}).then(()=>true,()=>false));
  await p.waitForTimeout(1400);food=await p.evaluate(()=>MinoTest.mirror.state.food);const before=await profile();
  await tap('nav [data-page="ayar"]');await p.locator('#s-name').fill('CEBİMDE');await p.locator('#s-volume').fill('58');await tap('#s-save');check('Sanal ayar kaydı',await wait(()=>document.querySelector('#name').textContent==='CEBİMDE'));await p.waitForTimeout(1400);check('Profil değişti',before!==await profile());
  const savedModels=await p.evaluate(()=>JSON.parse(localStorage.getItem('mock-prefs')||'{}').virtualModels);check('Sanal ses örnekleri yerel kaydedildi',savedModels?.length===16416);await p.reload();check('Yeniden açılışta sanal Mino canlandı',await wait(()=>MinoTest.kind==='demo'&&MinoTest.stage==='on',25000));check('Ad, ses ayarı ve tokluk soğuk başlangıçta korundu',await wait(()=>document.querySelector('#name').textContent==='CEBİMDE'&&+document.querySelector('#s-volume').value===58)&&await p.evaluate(()=>MinoTest.mirror.state.food)>=food);
  await p.waitForTimeout(1300);check('Sanal ses örnekleri soğuk açılışta aynı',savedModels===await p.evaluate(()=>JSON.parse(localStorage.getItem('mock-prefs')||'{}').virtualModels));await tap('nav [data-page="ayar"]');await shot('02_ayarlar');await tap('nav [data-page="ders"]');await shot('03_egitim');await tap('nav [data-page="ses"]');await shot('04_konusma');
  check('İlk fiziksel bağlantı taklidinde yön seçimi soruldu',await connect());await shot('05_esitleme_secimi');
  check('Onaydan önce profil yazımı yok',await p.evaluate(()=>!mockRobot.history.some(v=>/^sync /.test(v))));
  const desired=await profile();await tap('#sync-push');check('Yükleme animasyonu görünür',await wait(()=>!document.getElementById('sync-loading').hidden));await shot('06_yukleme');
  check('Telefon → robot doğrulandı',await wait(()=>!document.getElementById('sync-dialog').open&&document.querySelector('#sync-note').textContent.startsWith('Profil eşitlendi'),24000));
  check('Uzaktaki bağımsız yazılım profili birebir',desired===await p.evaluate(()=>mockRobot.snapshot()));
  check('Başarı animasyonu uyanışı tetikledi',await p.evaluate(()=>document.querySelector('#head').classList.contains('wake-shake')&&mockRobot.history.includes('syncdone')));await shot('07_tamamlandi');
  await p.evaluate(()=>mockRobot.change('name GERCEK'));await p.evaluate(()=>mockRobot.change('volume 77'));await p.waitForTimeout(1500);
  check('Gerçek robot deneyimi sonradan da telefona yazılıyor',(await profile())===await p.evaluate(()=>mockRobot.snapshot()));
  await tap('#bye');check('Bağlantıyı bırakınca sanal varlık devam ediyor',await wait(()=>MinoTest.kind==='demo'&&MinoTest.stage==='on',22000));check('Fiziksel profilden gelen ad sanalda korundu',await wait(()=>document.querySelector('#name').textContent==='GERCEK'));
  check('Yeniden bağlanınca yön tekrar soruldu',await connect());const n=await p.evaluate(()=>mockRobot.history.filter(v=>/^sync /.test(v)).length);
  await p.evaluate(()=>mockRobot.change('name ROBOTTAN'));await tap('#sync-pull');check('Hayır: robot → telefon doğrulandı',await wait(()=>!document.getElementById('sync-dialog').open&&document.querySelector('#sync-note').textContent.startsWith('Profil eşitlendi'),24000));
  check('Hayır seçimi robot profilini yazmadı',await p.evaluate(n=>mockRobot.history.filter(v=>/^sync /.test(v)).length===n,n));
  await tap('#bye');check('Robottan alınan kayıt sanala uygulandı',await wait(()=>MinoTest.kind==='demo'&&MinoTest.stage==='on'&&document.querySelector('#name').textContent==='ROBOTTAN',23000));
  await tap('nav [data-page="ayar"]');await p.locator('#s-name').fill('SADECE-TELEFON');await tap('#s-save');await wait(()=>document.querySelector('#name').textContent==='SADECE-TELEFON');await p.waitForTimeout(1500);check('Başarısız yazma senaryosu',await connect());await p.evaluate(()=>{mockRobot.failWrites=true});await tap('#sync-push');check('Doğrulanamayan aktarım başarı sayılmadı',await wait(()=>document.getElementById('sync-dialog').open&&document.getElementById('sync-title').textContent==='Eşitleme doğrulanamadı',25000));
  await p.evaluate(()=>{mockRobot.failWrites=false});await tap('#sync-cancel');check('İptalde sanala geri dönüş',await wait(()=>MinoTest.kind==='demo'&&MinoTest.stage==='on',23000));
  // Failure test assumes desired differs from remote; setting local first is performed in the next version if needed.
  check('Bağlantı kopması senaryosu',await connect());await p.evaluate(()=>mockRobot.disconnect());check('Kopunca otomatik sanala döndü',await wait(()=>MinoTest.kind==='demo'&&MinoTest.stage==='on',23000));
  await p.evaluate(()=>{mockRobot.stale=true;mockRobot.mtu=23});check('Gecikmiş yanlış kimlikli profil yanıtı yok sayıldı',await connect());
  check('Düşük MTU ile telefondan yazma kapalı',await p.locator('#sync-push').isDisabled());await tap('#sync-cancel');check('Düşük MTU iptalinden sonra sanal erişim',await wait(()=>MinoTest.kind==='demo'&&MinoTest.stage==='on',23000));
  const previous=await profile();await p.evaluate(()=>{mockRobot.stale=false;mockRobot.mtu=128;mockRobot.corrupt=true});await tap('nav [data-page="ayar"]');await p.locator('#pin2').fill(String(100000+Math.floor(Math.random()*900000)));await tap('#again');
  check('Bozuk profil aktarım için sunulmadı',await wait(()=>MinoTest.kind==='ble'&&MinoTest.stage==='on'&&document.querySelector('#sync-note').textContent.startsWith('Profil eşitlemesi kullanılamıyor'),23000));
  check('Bozuk profil sağlam telefon kaydını değiştirmedi',!await p.locator('#sync-dialog').evaluate(e=>e.open)&&previous===await profile());
  await tap('#bye');await wait(()=>MinoTest.kind==='demo'&&MinoTest.stage==='on',23000);
  await p.evaluate(()=>{mockRobot.corrupt=false;fromNative({t:'life',s:'stop'});fromNative({t:'life',s:'start'});});
  check('Hızlı arka plan/ön plan geçişi sanal Mino’yu geri açtı',await wait(()=>MinoTest.kind==='demo'&&MinoTest.stage==='on',23000));
  check('JS hatası yok',errs.length===0,errs.join(';'));check('Harici internet isteği yok',requests.length===0,String(requests.length));
 }catch(e){console.log(e.stack);await shot('hata').catch(()=>{});if(!checks.length||checks.at(-1).ok)checks.push({name:'Senaryo tamamlandı',ok:false,detail:e.message});}
 finally{await b.close();}
 fs.writeFileSync(path.join(OUT,'raporlar/tarayici-profil.json'),JSON.stringify({environment:'Chromium mobil görünüm; gerçek WebAssembly iki bağımsız örnek; Android BLE köprü taklidi (fiziksel donanım değil)',checks},null,2));
 console.log('TOPLAM '+checks.filter(x=>x.ok).length+'/'+checks.length);process.exitCode=checks.every(x=>x.ok)?0:1;
})().catch(e=>{console.error(e);process.exit(1)});

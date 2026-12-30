const {chromium}=require('playwright'), path=require('path'), fs=require('fs'), {pathToFileURL}=require('url');
const ROOT=path.resolve(__dirname,'../..'), URL=pathToFileURL(path.join(ROOT,'android/app/src/main/assets/index.html')).href;
const OUT=path.resolve(process.env.MINO_OUT||path.join(ROOT,'gecici/denetim-v091'));
const out=[], log=(n,ok,d='')=>{out.push({name:n,ok:!!ok,detail:d});console.log((ok?'GECTI ':'KALDI ')+n+(d?' — '+d:''))};
(async()=>{
 fs.mkdirSync(path.join(OUT,'raporlar'),{recursive:true});fs.mkdirSync(path.join(OUT,'gorseller'),{recursive:true});
 const b=await chromium.launch({executablePath:process.env.MINO_CHROME||undefined,args:['--no-sandbox','--disable-dev-shm-usage','--disable-background-networking']});
 const p=await b.newPage({viewport:{width:390,height:844},hasTouch:true,isMobile:true});
 let errors=[];p.on('pageerror',e=>errors.push(e.message));
 const wait=async(f,ms=9000)=>{try{await p.waitForFunction(f,{},{timeout:ms});return true}catch{return false}};
 const tap=s=>p.locator(s).tap();
 try{
  await p.goto(URL);
  for (const [w,h] of [[320,640],[360,800],[412,915],[768,1024],[844,390]]){
   await p.setViewportSize({width:w,height:h});await p.waitForTimeout(100);
   const a=await p.evaluate(()=>({width:innerWidth,scroll:document.documentElement.scrollWidth,nav:[...document.querySelectorAll('nav button')].every(e=>{let r=e.getBoundingClientRect();return r.left>=0&&r.right<=innerWidth+1&&r.top>=0&&r.bottom<=innerHeight+1})}));
   log('ekran düzeni '+w+'×'+h,a.scroll<=a.width+1&&a.nav,JSON.stringify(a));
  }
  await p.setViewportSize({width:390,height:844});log('demo bağlandı',await wait(()=>MinoTest.stage==='on',25000));
  await wait(()=>MinoTest.mirror.state?.activity===Mino.A.FREE&&!MinoTest.mirror.has(Mino.F.SPEAK|Mino.F.NECK|Mino.F.SLEEP));
  const food=await p.evaluate(()=>MinoTest.mirror.state.food);await tap('[data-cmd="feed"]');log('besleme gerçek robot durumunda tokluğu artırdı',await p.waitForFunction(old=>MinoTest.mirror.state.food>old, food, {timeout:9000}).then(()=>true,()=>false),String(food)+' → '+await p.evaluate(()=>MinoTest.mirror.state.food));
  await p.waitForTimeout(3500);
  const bond=await p.evaluate(()=>MinoTest.mirror.state.bond);await tap('[data-cmd="stroke"]');log('sevme gerçek robot durumunda bağı artırdı',await p.waitForFunction(old=>MinoTest.mirror.state.bond>old, bond, {timeout:9000}).then(()=>true,()=>false),String(bond)+' → '+await p.evaluate(()=>MinoTest.mirror.state.bond));
  await p.waitForTimeout(3500);await tap('[data-cmd="game"]');log('tahmin oyunu başladı',await wait(()=>MinoTest.mirror.state.game===3));log('erken tahmin engellendi',await p.locator('[data-cmd="g1"]').isDisabled());await tap('[data-cmd="g1"]');log('bekleme sonunda tahmin sonucu üretildi',await wait(()=>[1,2].includes(MinoTest.mirror.state.game)));
  await p.waitForTimeout(4000);await tap('nav button[data-page="ders"]');await tap('[data-cmd="lesson"]');log('ders başladı',await wait(()=>MinoTest.mirror.state.activity===Mino.A.LESSON));
  await tap('[data-cmd="t3"]');await wait(()=>MinoTest.mirror.state.activity!==Mino.A.LESSON);log('ders sonlandırıldı',await p.evaluate(()=>MinoTest.mirror.state.activity!==Mino.A.LESSON));
  await p.waitForTimeout(1000);await tap('nav button[data-page="ayar"]');await p.locator('#s-name').fill('MINOTEST');await tap('#s-save');await p.waitForTimeout(2000);await tap('#s-read');log('ayar adı yazma/okuma',await wait(()=>document.getElementById('name').textContent==='MINOTEST'));
  log('JS hata yok',errors.length===0,errors.join(';'));
 }catch(e){log('senaryo tamamlandı',false,e.message)}
 finally{await b.close()}
 fs.writeFileSync(path.join(OUT,'raporlar/tarayici-ek.json'),JSON.stringify({environment:'Chromium mobil görünüm ve gömülü WebAssembly',results:out},null,2));
 console.log('Toplam: '+out.filter(x=>x.ok).length+'/'+out.length);process.exitCode=out.every(x=>x.ok)?0:1;
})().catch(e=>{console.error(e);process.exit(1)});

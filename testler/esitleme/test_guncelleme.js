'use strict';
const assert=require('node:assert/strict'), U=require('../../android/app/src/main/assets/guncelleme.js'), A=require('../../android/app/src/main/assets/aksesuar.js');
let n=0;const test=(label,f)=>{f();console.log('GECTI '+label);n++;};
function release(tag,opts={}){
 const name='Mino-Apk-Android-'+tag+'.apk';
 return {tag_name:tag,draft:false,prerelease:false,assets:[{name,size:375000,browser_download_url:U.RELEASES+'/download/'+tag+'/'+name,digest:'sha256:'+'a'.repeat(64)}],...opts};
}
test('numeric versions including 0.10.0',()=>{assert.equal(U.compare('v0.10.0','0.9.9'),1);assert.equal(U.compare('v0.9.2','0.9.2'),0);assert.equal(U.compare('0.8.9','v0.9.2'),-1);});
test('invalid and malformed tags rejected',()=>{for(const t of ['v0.09.2','v0.9.2 evil','latest','v0.9.2-beta','v0.9','../../x','v9999999.0.0'])assert.equal(U.version(t),null);});
test('same and older releases do not warn',()=>assert.equal(U.choose([release('v0.9.2'),release('v0.9.1')],'0.9.2'),null));
test('newest published release; drafts skipped',()=>assert.equal(U.choose([release('v1.0.0',{draft:true}),release('v0.9.3'),release('v0.10.0')],'0.9.2').version,'0.10.0'));
test('published prerelease indicated',()=>assert.equal(U.choose([release('v0.9.3',{prerelease:true})],'0.9.2').prerelease,true));
test('firmware-only release warns without install button',()=>assert.equal(U.choose([release('v0.9.3',{assets:[{name:'firmware.bin'}]})],'0.9.2').asset,null));
test('APK exact trusted origin',()=>{const valid=release('v0.9.3').assets[0];assert(U.assetURL(valid.browser_download_url,'v0.9.3'));for(const url of [valid.browser_download_url.replace('github.com','github.com.evil.org'),valid.browser_download_url.replace('umit-akin','someone'),valid.browser_download_url+'?x=1',valid.browser_download_url.replace('v0.9.3','v1.0.0'),valid.browser_download_url.replace('https:','http:')])assert.equal(U.assetURL(url,'v0.9.3'),false);});
test('unknown APK names and excessive file sizes rejected',()=>{let r=release('v0.9.3');r.assets[0].size=101*1024*1024;assert.equal(U.choose([r],'0.9.2').asset,null);r=release('v0.9.3');r.assets[0].name='deneme.apk';assert.equal(U.choose([r],'0.9.2').asset,null);});
test('untrusted APK path or mismatch rejected',()=>{let r=release('v0.9.3');r.assets[0].browser_download_url=U.RELEASES+'/download/v0.9.3/not-same.apk';assert.equal(U.choose([r],'0.9.2').asset,null);});
test('known digest retained',()=>assert.equal(U.choose([release('v0.9.3')],'0.9.2').asset.digest,'sha256:'+'a'.repeat(64)));
test('invalid API response not mistaken for up-to-date',()=>assert.throws(()=>U.choose({message:'rate limited'},'0.9.2')));
test('selection normalization permits no prototype access',()=>assert.deepEqual(A.normalize({top:'bad',back:'bad',bow:'true',color:'__proto__'}),{top:'none',back:'none',bow:false,color:'pink'}));
test('ears and antenna conflict with bow',()=>{let x=A.select({},'bow',true);assert(x.bow);x=A.select(x,'top','ears');assert.equal(x.bow,false);x=A.select(x,'top','antenna');x=A.select(x,'bow',true);assert.equal(x.top,'none');assert(x.bow);});
test('hat, bow and rear accessory coexist; colour retained',()=>{let x=A.select({},'top','hat');x=A.select(x,'bow',true);x=A.select(x,'back','dino');x=A.select(x,'color','mint');assert.deepEqual(A.normalize(JSON.parse(JSON.stringify(x))),{top:'hat',bow:true,back:'dino',color:'mint'});assert.deepEqual(A.normalize({}),{top:'none',bow:false,back:'none',color:'pink'});});
console.log(n+'/'+n+' tests passed');

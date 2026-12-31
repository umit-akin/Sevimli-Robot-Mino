const assert=require('node:assert/strict'),U=require('../../android/app/src/main/assets/guncelleme.js');
let robot={version:9004,capacity:0x1e0000,profile:'fe12ab34'};
function rel(tag,profile=robot.profile){let name='Mino-C3-'+tag+'-ota-'+profile+'.mino';return {tag_name:tag,draft:false,prerelease:false,assets:[{name,browser_download_url:U.RELEASES+'/download/'+tag+'/'+name,size:1700000,digest:'sha256:'+'a'.repeat(64)}]};}
let r=rel('v0.9.5');assert.equal(U.chooseFirmware([r],robot).tag,'v0.9.5');
for(const x of [rel('v0.9.4'),rel('v0.9.3'),rel('v0.10.0','12345678'),{...r,draft:true}])assert.equal(U.chooseFirmware([x],robot),null);
for(const bad of [{digest:''},{digest:'sha256:bad'},{size:9999999},{browser_download_url:'https://other.example/a.mino'},{name:'wrong.mino'}])assert.equal(U.chooseFirmware([{...r,assets:[{...r.assets[0],...bad}]}],robot),null);
assert.equal(U.chooseFirmware([r],{...robot,capacity:0}),null);assert.equal(U.chooseFirmware([r],{...robot,phase:'D'}),null);assert.equal(U.chooseFirmware([rel('v0.10.0','11111111'),r],robot).tag,'v0.9.5');
assert.equal(U.chooseFirmware([r,rel('v0.10.0')],robot).tag,'v0.10.0');console.log('GECTI 14 OTA GitHub metadata/version/profile/path/digest gates');

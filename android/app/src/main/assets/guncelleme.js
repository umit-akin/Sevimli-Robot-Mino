/* GitHub release selection is independent from the BLE/virtual robot protocol. */
(function(root,make){
  if(typeof module==='object'&&module.exports)module.exports=make();else root.Guncelleme=make();
})(typeof self!=='undefined'?self:this,function(){
  'use strict';
  const REPO='umit-akin/Sevimli-Robot-Mino';
  const API='https://api.github.com/repos/'+REPO+'/releases?per_page=10';
  const RELEASES='https://github.com/'+REPO+'/releases';
  function version(v){
    const m=/^v?(0|[1-9]\d{0,5})\.(0|[1-9]\d{0,5})\.(0|[1-9]\d{0,5})$/i.exec(typeof v==='string'?v:'');
    return m?m.slice(1).map(Number):null;
  }
  function compare(a,b){const x=version(a),y=version(b);if(!x||!y)return null;for(let i=0;i<3;i++)if(x[i]!==y[i])return Math.sign(x[i]-y[i]);return 0;}
  function assetURL(url,tag){
    if(typeof url!=='string'||typeof tag!=='string'||!version(tag))return false;
    const prefix=RELEASES+'/download/'+tag+'/';
    return url.startsWith(prefix)&&/^[A-Za-z0-9][A-Za-z0-9._-]{0,180}\.apk$/i.test(url.slice(prefix.length));
  }
  function choose(list,current){
    if(!Array.isArray(list)||!version(current))throw Error('Sürüm listesi geçersiz.');
    const candidates=list.filter(r=>r&&r.draft===false&&version(r.tag_name)&&compare(r.tag_name,current)>0)
      .sort((a,b)=>compare(b.tag_name,a.tag_name));
    if(!candidates.length)return null;
    // Firmware-only releases still show an alert, but only a named Mino Android APK can be offered for app installation.
    const r=candidates[0],tag=r.tag_name;
    const assets=Array.isArray(r.assets)?r.assets.filter(a=>a&&typeof a.name==='string'&&/^Mino[-_].*\.apk$/i.test(a.name)&&a.name.toLowerCase().includes('android')&&assetURL(a.browser_download_url,tag)&&a.browser_download_url.endsWith('/'+a.name)&&Number.isSafeInteger(a.size)&&a.size>0&&a.size<=100*1024*1024):[];
    assets.sort((a,b)=>Number(/test|debug|deneme/i.test(a.name))-Number(/test|debug|deneme/i.test(b.name)));
    const a=assets[0];
    return {tag,version:version(tag).join('.'),prerelease:r.prerelease===true,notes:typeof r.body==='string'?r.body.slice(0,900):'',url:RELEASES+'/tag/'+tag,asset:a?{url:a.browser_download_url,size:a.size,digest:typeof a.digest==='string'&&/^sha256:[0-9a-f]{64}$/i.test(a.digest)?a.digest.toLowerCase():''}:null};
  }
  function code(t){const p=version(t);return p&&p.every(x=>x<=999)?p[0]*1000000+p[1]*1000+p[2]:null;}
  function chooseFirmware(list,robot){
    if(!Array.isArray(list)||!robot||!Number.isInteger(robot.version)||!Number.isInteger(robot.capacity)||robot.capacity<=0||robot.phase==='D'||!(/^[0-9a-f]{8}$/).test(robot.profile))return null;
    const releases=list.filter(r=>r&&r.draft===false&&code(r.tag_name)!==null&&code(r.tag_name)>robot.version).sort((a,b)=>code(b.tag_name)-code(a.tag_name));
    for(const r of releases){
      const tag=r.tag_name,name='Mino-C3-'+tag+'-ota-'+robot.profile+'.mino',url=RELEASES+'/download/'+tag+'/'+name;
      const asset=Array.isArray(r.assets)&&r.assets.find(a=>a&&a.name===name&&a.browser_download_url===url&&Number.isSafeInteger(a.size)&&a.size>=65536&&a.size<=Math.min(0x1e0000,robot.capacity)+160&&typeof a.digest==='string'&&/^sha256:[0-9a-f]{64}$/.test(a.digest));
      if(asset)return {tag,version:code(tag),prerelease:r.prerelease===true,asset:{url,size:asset.size,digest:asset.digest}};
    }
    return null;
  }
  return {REPO,API,RELEASES,version,compare,assetURL,choose,code,chooseFirmware};
});

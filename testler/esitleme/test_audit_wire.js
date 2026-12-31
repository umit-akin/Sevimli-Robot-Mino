const assert=require('assert'), {spawnSync}=require('child_process'), M=require('../../android/app/src/main/assets/mino.js');
const cases=[], b=Buffer.alloc(78); b[0]=1;b.write('MİNO',1);b.fill(70,21,25);b[25]=7;b.writeUInt16LE(5,26);b.writeUInt16LE(8,28);b.fill(50,50,58);
const add=x=>cases.push(x.toString('base64url'));
add(b); assert(M.validProfileWire(cases[0]));
const v2=Buffer.alloc(90);b.copy(v2);v2[0]=2;v2.writeUInt32LE(21600,78);v2[82]=0x3f;v2[83]=100;v2.writeUInt32LE(20821,84);v2.writeUInt16LE(21600,88);
add(v2);assert(M.validProfileWire(cases[1]));
const invalidV2 = (mutate) => {const c=Buffer.from(v2);mutate(c);add(c);assert(!M.validProfileWire(cases.at(-1)));};
invalidV2(c=>c[0]=1);invalidV2(c=>c.writeUInt32LE(7776001,78));invalidV2(c=>c[82]=64);invalidV2(c=>c[83]=101);
invalidV2(c=>c.writeUInt32LE(19999,84));invalidV2(c=>c.writeUInt32LE(60001,84));invalidV2(c=>c.writeUInt16LE(21601,88));
invalidV2(c=>c.writeUInt32LE(0,78));invalidV2(c=>c.writeUInt32LE(0,84));
for(const [pos,val] of [[0,2],[1,0],[1,255],[20,1],[21,255],[24,101],[25,8],[26,9],[29,255],[50,9],[57,101],[58,31]]){const c=Buffer.from(b);c[pos]=val;add(c);assert(!M.validProfileWire(cases.at(-1))); }
for(const s of ['',cases[0]+'A',cases[0].slice(1),cases[0].slice(0,103)+'=']){cases.push(s);assert(!M.validProfileWire(s));}
let seed=0x8e12e1b2;const rand=()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed;};
for(let i=0;i<50000;i++){const c=Buffer.from(i%2?v2:b);const n=1+rand()%8;for(let j=0;j<n;j++){const at=rand()%c.length;c[at]=(rand()>>>16)&255;}add(c);}
const r=spawnSync(process.argv[2],[],{input:cases.join('\n')+'\n',encoding:'utf8',maxBuffer:8e6});
assert.strictEqual(r.status,0,r.stderr);const out=r.stdout.trimEnd().split('\n');assert.strictEqual(out.length,cases.length);
let yes=0;for(let i=0;i<cases.length;i++){const js=M.validProfileWire(cases[i]);assert.strictEqual(js,out[i]==='1','case '+i+' '+cases[i]);if(js)yes++;}
assert(M.parseSettings('MİNO|55|60|1|0|-|off|32|0'));
for(const s of ['Mino|999|60|1|0|-|off|2|0','Mino|50|NaN|1|0|-|off|2|0','Mino|50|60|2|9|-|off|2|0','Mino|50|60|1|0|-|off|33|0','Mino|50|60|1|0|192.168.1.999|off|2|0','Mino|50|60|1|0|-|bad|2|0'])assert(!M.parseSettings(s));
for(const v of ['192.168.1.2:99999','192.168.01.2','192.168.1.2:00','172.15.1.2','172.32.0.1','8.8.8.8'])assert(!M.localAddress(v));
for(const v of ['192.168.4.1','10.1.2.3:65535','172.16.0.1','172.31.0.1'])assert(M.localAddress(v));
assert(M.settingsCommand({name:'Mino',bond:'101',volume:'50',playful:true,online:false}).error);
console.log('GECTI JavaScript/C++ profil v1/v2 paritesi '+cases.length+' ('+yes+' geçerli, '+(cases.length-yes)+' geçersiz); 6 bozuk ayar, 6 adres reddi, 4 yerel adres, sınır dışı ayar reddi');

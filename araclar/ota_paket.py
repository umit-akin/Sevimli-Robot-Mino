#!/usr/bin/env python3
"""Build/verify one signed OTA file. Private keys are supplied locally or via CI; never packaged."""
import argparse, hashlib, pathlib, re, struct, subprocess, tempfile
def header(public, output):
    pem=pathlib.Path(public).read_text(encoding='ascii')
    if not re.fullmatch(r'-----BEGIN PUBLIC KEY-----\n[A-Za-z0-9+/=\n]+-----END PUBLIC KEY-----\n?',pem):raise ValueError("Invalid PEM")
    pathlib.Path(output).write_text('#pragma once\n#define MINO_OTA_PUBLIC_KEY '+ '"'+pem.replace('\n','\\n')+'"\n',encoding='ascii')
def code(tag):
    if not re.fullmatch(r'v(?:0|[1-9]\d{0,2})\.(?:0|[1-9]\d{0,2})\.(?:0|[1-9]\d{0,2})',tag):raise ValueError("Invalid tag")
    a,b,c=map(int,tag[1:].split('.'));return a*1000000+b*1000+c
def canonical(v,p,n,d):return f'MINO-C3 OTA 1\n{v}\n{p:08x}\n{n}\n{d.hex()}\n'.encode('ascii')
def run(*args,**kw):return subprocess.run(args,check=True,**kw)
def pack(raw,output,tag,profile,private,public):
    image=pathlib.Path(raw).read_bytes();n=len(image);v=code(tag);p=int(profile,16)
    if not 65536<=n<=0x1e0000 or image[0]!=0xe9 or not re.fullmatch('[0-9a-f]{8}',profile):raise ValueError("Invalid ESP app or profile")
    h=hashlib.sha256(image).digest();meta=canonical(v,p,n,h)
    with tempfile.TemporaryDirectory() as tmp:
        t=pathlib.Path(tmp);(t/'meta').write_bytes(meta)
        run('openssl','dgst','-sha256','-sign',str(private),'-out',str(t/'sig'),str(t/'meta'))
        run('openssl','dgst','-sha256','-verify',str(public),'-signature',str(t/'sig'),str(t/'meta'))
        sig=(t/'sig').read_bytes()
    if not 8<=len(sig)<=80:raise ValueError("P-256 signature expected")
    pathlib.Path(output).write_bytes(b'MINOOTA1'+struct.pack('<III',v,p,n)+h+bytes([len(sig)])+sig+image)
    verify(output,public)
def verify(path,public):
    b=pathlib.Path(path).read_bytes()
    if len(b)<54 or b[:8]!=b'MINOOTA1':raise ValueError("Invalid file")
    v,p,n=struct.unpack_from('<III',b,8);h=b[20:52];length=b[52];start=53+length
    if not 8<=length<=80 or not 65536<=n<=0x1e0000 or len(b)!=start+n or b[start]!=0xe9 or hashlib.sha256(b[start:]).digest()!=h:raise ValueError("Invalid image digest/size")
    with tempfile.TemporaryDirectory() as tmp:
        t=pathlib.Path(tmp);(t/'meta').write_bytes(canonical(v,p,n,h));(t/'sig').write_bytes(b[53:start])
        run('openssl','dgst','-sha256','-verify',str(public),'-signature',str(t/'sig'),str(t/'meta'))
    print(f'OK: {path}, version={v}, profile={p:08x}, image={n}, sha256={hashlib.sha256(b).hexdigest()}')
if __name__=='__main__':
    ap=argparse.ArgumentParser();s=ap.add_subparsers(dest='cmd',required=True)
    h=s.add_parser('header');h.add_argument('public');h.add_argument('output')
    p=s.add_parser('pack');[p.add_argument(k) for k in ('raw','output','tag','profile','private','public')]
    v=s.add_parser('verify');v.add_argument('file');v.add_argument('public')
    a=ap.parse_args();{'header':lambda:header(a.public,a.output),'pack':lambda:pack(a.raw,a.output,a.tag,a.profile,a.private,a.public),'verify':lambda:verify(a.file,a.public)}[a.cmd]()


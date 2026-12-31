#!/usr/bin/env python3
"""Optional local, opt-in Ollama adapter. No hosted model/key bundled.
Loopback HTTP by default, intended for a TLS reverse proxy or local testing.
On a trusted LAN supply --tls-cert and --tls-key, or use a trusted HTTPS reverse proxy.
Configure the Android app with the HTTPS URL and the token printed by this tool.
Do not expose this stand-alone server directly to the public Internet.
"""
import argparse, json, os, secrets, hmac, ssl, urllib.request, urllib.error
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
ALLOWED={"happy","sad","surprise","heart","wink","dance","sleep","wake","none"}
def validate_message(obj):
 if not isinstance(obj,dict):raise ValueError("JSON object required")
 q=obj.get("message")
 if not isinstance(q,str) or not 1<=len(q)<=500 or not q.strip():raise ValueError("invalid input")
 stage=obj.get("life_stage",6) # legacy requests used no stage; authenticated clients only
 if type(stage) is not int or not 6<=stage<=8:raise ValueError("invalid life stage")
 return q
def sanitize_reply(obj):
 if not isinstance(obj,dict):raise ValueError("invalid model JSON")
 reply=obj.get("reply","");action=obj.get("action","none")
 if not isinstance(reply,str):reply="Yanıt alınamadı"
 if not isinstance(action,str) or action not in ALLOWED:action="none"
 return {"reply":reply[:300],"action":action}
def main():
 p=argparse.ArgumentParser()
 p.add_argument("--model",required=True,help="Existing installed Ollama model name")
 p.add_argument("--host",default="127.0.0.1",help="Trusted PC LAN address; requires TLS")
 p.add_argument("--port",type=int,default=8787)
 p.add_argument("--tls-cert",help="PEM certificate chain that the phone trusts")
 p.add_argument("--tls-key",help="PEM private key (never commit)")
 args=p.parse_args()
 if bool(args.tls_cert)!=bool(args.tls_key):p.error("Supply both TLS certificate and key")
 if args.host not in ("127.0.0.1","localhost") and not args.tls_cert:p.error("Network listeners require TLS. Use loopback behind an HTTPS reverse proxy instead.")
 token=os.environ.get("MINO_BRIDGE_TOKEN") or secrets.token_urlsafe(18)
 class Handler(BaseHTTPRequestHandler):
  def log_message(self,*a): pass # don't log prompts/tokens
  def respond(self,code,obj):
   data=json.dumps(obj,ensure_ascii=False).encode()
   self.send_response(code);self.send_header("Content-Type","application/json; charset=utf-8")
   self.send_header("Content-Length",str(len(data)));self.end_headers();self.wfile.write(data)
  def do_POST(self):
   self.connection.settimeout(10)
   if self.path!="/ask":return self.respond(404,{"error":"not found"})
   if not hmac.compare_digest(self.headers.get("Authorization",""),"Bearer "+token):return self.respond(403,{"error":"invalid token"})
   try:
    n=int(self.headers.get("Content-Length","0"))
    if not 1<=n<=4096:raise ValueError()
    obj=json.loads(self.rfile.read(n))
    q=validate_message(obj)
    stage=obj.get("life_stage",6)
   except Exception:return self.respond(400,{"error":"invalid input"})
   persona={6:"Usta: eğitimli, meraklı ve yardımsever",7:"Yaşlı: sabırlı, anılara değer veren ve nazik",8:"Ölümsüz Arkadaş: istikrarlı, dostça ve deneyime açık"}[stage]
   system="Sen MINO adlı küçük robot için "+persona+" kişilik simülasyonunun metin yanıt hizmetisin. Gerçek bir bilinç, hatıra erişimi veya web araştırması varmış gibi davranma. Türkçe kısa yanıt ver, emin olmadığında belirt. Sadece JSON nesnesi: reply (en fazla 300 karakter), action (happy, sad, surprise, heart, wink, dance, sleep, wake, none). Eylem önerisi zararsız ve kısa olsun."
   payload=json.dumps({"model":args.model,"stream":False,"format":"json","messages":[{"role":"system","content":system},{"role":"user","content":q}],"options":{"num_predict":150}}).encode()
   try:
    r=urllib.request.Request("http://127.0.0.1:11434/api/chat",data=payload,headers={"Content-Type":"application/json"})
    with urllib.request.urlopen(r,timeout=17) as f:
     raw=f.read(65537)
    if len(raw)>65536:raise ValueError()
    result=json.loads(json.loads(raw)["message"]["content"])
    self.respond(200,sanitize_reply(result))
   except Exception:self.respond(502,{"error":"local model unavailable or invalid JSON"})
 server=ThreadingHTTPServer((args.host,args.port),Handler)
 if args.tls_cert:
  ctx=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER);ctx.minimum_version=ssl.TLSVersion.TLSv1_2
  ctx.load_cert_chain(args.tls_cert,args.tls_key)
  server.socket=ctx.wrap_socket(server.socket,server_side=True)
 print("MINO bridge; trusted local network only. Token:",token,flush=True)
 scheme="https" if args.tls_cert else "http"
 print(f"Endpoint: {scheme}://{args.host}:{args.port}/ask",flush=True)
 server.serve_forever()
if __name__=="__main__":main()

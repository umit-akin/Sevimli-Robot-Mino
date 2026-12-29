#!/usr/bin/env python3
"""Optional local, opt-in Ollama adapter. No hosted model/key bundled.
Use on a trusted LAN only; loopback by default. Do not expose to the Internet.
On phone use http://PC_PRIVATE_IP:8787/ask and the token printed by this tool.
"""
import argparse, json, os, secrets, hmac, urllib.request, urllib.error
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
ALLOWED={"happy","sad","surprise","heart","wink","dance","sleep","wake","none"}
def validate_message(obj):
 if not isinstance(obj,dict):raise ValueError("JSON object required")
 q=obj.get("message")
 if not isinstance(q,str) or not 1<=len(q)<=500 or not q.strip():raise ValueError("invalid input")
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
 p.add_argument("--host",default="127.0.0.1",help="Set to your PC LAN address only if you approve LAN access")
 p.add_argument("--port",type=int,default=8787)
 args=p.parse_args()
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
    q=validate_message(json.loads(self.rfile.read(n)))
   except Exception:return self.respond(400,{"error":"invalid input"})
   system="Sen MINO adlı küçük robotun metin yanıt hizmetisin. Türkçe kısa yanıt ver. Sadece JSON nesnesi: reply (en fazla 300 karakter), action (happy, sad, surprise, heart, wink, dance, sleep, wake, none). Eylem önerisi zararsız ve kısa olsun."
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
 print("MINO bridge; trusted local network only. Token:",token,flush=True)
 print(f"Endpoint: http://{args.host}:{args.port}/ask",flush=True)
 server.serve_forever()
if __name__=="__main__":main()

#!/usr/bin/env python3
"""Robot olmadan deneme: sanal Mino'yu (testler/sanal_mino.cpp) gercek zamanda calistirir ve robotun Wi-Fi arayuzu gibi yanit verir.

  python araclar/sanal_sunucu.py SANAL_MINO [--port 8080] [--adres 127.0.0.1]

  /cmd ve /live   robottaki ile ayni yazilimin yaniti: telefondaki uygulama "Yerel Wi-Fi" ile bu bilgisayara baglanabilir
  /app/?sanal     uygulamanin ekrani, tarayicida (Bluetooth taklidiyle)
  /komut          sanal robotun yaninda yapilanlar: press 110, say 1, truth ...
Yalniz kendi aginda ve deneme icin kullan; Deneme PIN’i her sunucu oturumunda üretilir ve terminalde gösterilir. Ag disina acma.
"""
import argparse, secrets, http.server, pathlib, subprocess, threading, time, urllib.parse
ASSETS = pathlib.Path(__file__).resolve().parents[1] / "android/app/src/main/assets"
TYPES = {".html": "text/html; charset=utf-8", ".js": "text/javascript; charset=utf-8"}

class Robot:
    def __init__(self, exe):
        self.p = subprocess.Popen([exe], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, encoding="utf-8")
        self.lock, self.replies, self.radio, self.next = threading.Lock(), {}, [], 1
        self.app_drives = 0.0
        self.ask(f"seed {secrets.randbits(32)}")
        self.demo_pin = self.ask("demo-pin")[0]
        print(f"Yalnızca bu sanal test oturumunun PIN’i: {self.demo_pin}", flush=True)
        for w in range(16):
            if w not in (13, 14): self.ask(f"know {w}")
        self.ask("wifi"); self.at = time.monotonic(); threading.Thread(target=self.clock, daemon=True).start()
    def ask(self, line):
        with self.lock:
            self.p.stdin.write(line + "\n"); self.p.stdin.flush(); out = []
            while True:
                r = self.p.stdout.readline()
                if not r: raise RuntimeError("sanal robot durdu")
                r = r.rstrip("\r\n")
                if r == ".": break
                out.append(r)
        for r in out:
            if r.startswith("H "):
                _, _, i, code, *body = r.split(" ", 4); self.replies[int(i)] = (int(code), body[0] if body else "")
        return out
    def clock(self):                                          # tarayicidaki uygulama saati kendi ilerletiyorsa karisma
        while True:
            time.sleep(.03); t = time.monotonic()
            if t - self.app_drives > 1: self.ask(f"run {min(400, int((t - self.at) * 1000))}")
            self.at = t
    def http(self, path, query):
        with self.lock: i, self.next = self.next, self.next + 1
        if self.ask(f"http {i} {path} {query}")[:1] != ["ok"]: return 503, "kapali"
        end = time.monotonic() + 3
        while time.monotonic() < end:
            if i in self.replies: return self.replies.pop(i)
            time.sleep(.005)
        return 504, "zaman asimi"

class Handler(http.server.BaseHTTPRequestHandler):
    robot = None
    protocol_version = "HTTP/1.1"
    def log_message(self, *a): pass
    def answer(self, code, body, kind="text/plain; charset=utf-8"):
        data = body if isinstance(body, bytes) else body.encode()
        self.send_response(code); self.send_header("Content-Type", kind); self.send_header("Content-Length", str(len(data))); self.send_header("Cache-Control", "no-store"); self.end_headers(); self.wfile.write(data)
    def do_GET(self):
        p = urllib.parse.urlparse(self.path).path
        if p == "/app/": p = "/app/index.html"
        f = ASSETS / p[5:]
        if p.startswith("/app/") and "/" not in p[5:] and f.is_file(): self.answer(200, f.read_bytes(), TYPES.get(f.suffix, "application/octet-stream"))
        else: self.answer(404, "yok")
    def do_POST(self):
        n = int(self.headers.get("Content-Length") or 0)
        if n > 2000: return self.answer(413, "uzun")
        body, p = self.rfile.read(n).decode("utf-8", "replace"), urllib.parse.urlparse(self.path).path
        if p in ("/cmd", "/live"): code, text = self.robot.http(p, body); self.answer(code, text.replace("~", "\n"))
        elif p in ("/komut", "/app/komut") and "\n" not in body:
            if p.startswith("/app"): self.robot.app_drives = time.monotonic()
            self.answer(200, "\n".join(self.robot.ask(body)))
        else: self.answer(404, "yok")

def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); a.add_argument("robot"); a.add_argument("--port", type=int, default=8080); a.add_argument("--adres", default="127.0.0.1")
    o = a.parse_args(); Handler.robot = Robot(o.robot); s = http.server.ThreadingHTTPServer((o.adres, o.port), Handler); print(f"Sanal Mino hazir: http://{o.adres}:{o.port}/app/?sanal", flush=True); s.serve_forever()

if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""IntelaOS Launcher: a search-and-launch app grid. Python 3.8+, no dependencies.

Run:  python3 launcher.py            (opens the launcher in an app window)
      python3 launcher.py --no-open  (just start the server, print the address)

Edit apps.json to add your own apps. Installed apps are discovered automatically
(Linux .desktop files, macOS /Applications, Windows Start Menu shortcuts).
"""
import argparse, glob, json, os, platform, secrets, shlex, shutil, subprocess, sys, threading, webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

HERE = Path(__file__).resolve().parent
SYSTEM = {"Linux": "linux", "Darwin": "mac", "Windows": "windows"}.get(platform.system(), "linux")
TOKEN = secrets.token_urlsafe(16)      # only our own page can launch things
STATE = HERE / "state.json"            # remembers recent apps

def load_state():
    try: return json.loads(STATE.read_text())
    except Exception: return {"recent": []}

def save_state(s):
    try: STATE.write_text(json.dumps(s))
    except Exception: pass

# ----------------------------------------------------------------- app discovery
def from_config():
    apps = json.loads((HERE / "apps.json").read_text())
    out = []
    for a in apps:
        cmd = a.get("run", {}).get(SYSTEM)
        if cmd: out.append({"id": "cfg:" + a["name"], "name": a["name"], "icon": a.get("icon", "grid"), "color": a.get("color", "#2F6BFF"), "cmd": cmd, "kind": "cmd"})
    return out

def discover_linux():
    out, seen = [], set()
    dirs = ["/usr/share/applications", "/usr/local/share/applications", os.path.expanduser("~/.local/share/applications")]
    for d in dirs:
        for f in glob.glob(d + "/*.desktop"):
            name = exec_ = None; hidden = False
            try:
                section = False
                for line in open(f, encoding="utf-8", errors="ignore"):
                    line = line.strip()
                    if line.startswith("["): section = line == "[Desktop Entry]"
                    if not section: continue
                    if line.startswith("Name=") and not name: name = line[5:]
                    elif line.startswith("Exec=") and not exec_: exec_ = line[5:]
                    elif line in ("NoDisplay=true", "Hidden=true"): hidden = True
            except OSError: continue
            if name and exec_ and not hidden and name not in seen:
                seen.add(name)
                for code in ("%f", "%F", "%u", "%U", "%i", "%c", "%k"): exec_ = exec_.replace(code, "")
                out.append({"id": "sys:" + name, "name": name, "icon": "grid", "color": "#4B82FF", "cmd": exec_.strip(), "kind": "cmd"})
    return out

def discover_mac():
    out = []
    for d in ("/Applications", "/System/Applications", os.path.expanduser("~/Applications")):
        for f in sorted(glob.glob(d + "/*.app")):
            n = Path(f).stem
            out.append({"id": "sys:" + n, "name": n, "icon": "grid", "color": "#4B82FF", "cmd": f, "kind": "open"})
    return out

def discover_windows():
    out = []
    roots = [os.path.expandvars(r"%ProgramData%\Microsoft\Windows\Start Menu\Programs"), os.path.expandvars(r"%AppData%\Microsoft\Windows\Start Menu\Programs")]
    for r in roots:
        for f in glob.glob(r + "/**/*.lnk", recursive=True):
            out.append({"id": "sys:" + Path(f).stem, "name": Path(f).stem, "icon": "grid", "color": "#4B82FF", "cmd": f, "kind": "open"})
    return out

def all_apps():
    apps = from_config()
    names = {a["name"].lower() for a in apps}
    found = {"linux": discover_linux, "mac": discover_mac, "windows": discover_windows}[SYSTEM]()
    apps += [a for a in found if a["name"].lower() not in names]
    return apps

APPS = {}

def launch(app):
    cmd, kind = app["cmd"], app["kind"]
    kw = dict(stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if SYSTEM == "windows":
        if kind == "open": os.startfile(cmd); return                      # noqa
        subprocess.Popen(cmd, shell=True, creationflags=0x00000008, **kw)
    elif SYSTEM == "mac":
        subprocess.Popen(["open", cmd] if kind == "open" else shlex.split(cmd), start_new_session=True, **kw)
    else:
        subprocess.Popen(shlex.split(cmd), start_new_session=True, **kw)

# ----------------------------------------------------------------- server
class H(BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def send(self, code, body, ctype="application/json"):
        b = body if isinstance(body, bytes) else body.encode()
        self.send_response(code); self.send_header("Content-Type", ctype); self.send_header("Content-Length", str(len(b)))
        self.send_header("Cache-Control", "no-store"); self.end_headers(); self.wfile.write(b)
    def do_GET(self):
        route = self.path.split("?")[0]
        if route in ("/", "/grid"):
            page = "ui.html" if route == "/grid" or not (HERE / "phone.html").exists() else "phone.html"
            html = (HERE / page).read_text(encoding="utf-8").replace("__TOKEN__", TOKEN)
            self.send(200, html, "text/html; charset=utf-8")
        elif self.path == "/apps":
            st = load_state()
            self.send(200, json.dumps({"apps": [{k: a[k] for k in ("id", "name", "icon", "color")} for a in APPS.values()], "recent": st["recent"], "system": SYSTEM}))
        else: self.send(404, "{}")
    def do_POST(self):
        n = int(self.headers.get("Content-Length", 0))
        try: data = json.loads(self.rfile.read(n) or b"{}")
        except Exception: return self.send(400, "{}")
        if self.path == "/launch" and data.get("token") == TOKEN and data.get("id") in APPS:
            try: launch(APPS[data["id"]])
            except Exception as e: return self.send(500, json.dumps({"error": str(e)}))
            st = load_state(); st["recent"] = ([data["id"]] + [r for r in st["recent"] if r != data["id"]])[:8]; save_state(st)
            self.send(200, '{"ok":true}')
        elif self.path == "/quit" and data.get("token") == TOKEN:
            self.send(200, '{"ok":true}'); threading.Thread(target=self.server.shutdown, daemon=True).start()
        else: self.send(403, "{}")

def open_window(url):
    """Open as a clean app window if a Chromium-based browser exists, else the default browser."""
    for exe in ("google-chrome", "chromium", "chromium-browser", "microsoft-edge", "brave-browser", "chrome", "msedge"):
        p = shutil.which(exe)
        if p:
            subprocess.Popen([p, f"--app={url}", "--window-size=900,920"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL); return
    webbrowser.open(url)

def main():
    ap = argparse.ArgumentParser(); ap.add_argument("--no-open", action="store_true"); ap.add_argument("--port", type=int, default=0)
    a = ap.parse_args()
    for x in all_apps(): APPS[x["id"]] = x
    srv = ThreadingHTTPServer(("127.0.0.1", a.port), H)
    url = f"http://127.0.0.1:{srv.server_address[1]}/"
    print(f"IntelaOS Launcher running at {url}  ({len(APPS)} apps)")
    if not a.no_open: open_window(url)
    try: srv.serve_forever()
    except KeyboardInterrupt: pass

if __name__ == "__main__": main()

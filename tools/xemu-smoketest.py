"""xemu smoke test: launch each tester from the launcher, screenshot it, return with LT+RT+BACK.

Run from the workspace root with xemu already showing the launcher and the virtual pad up:
  pwsh -File tools/rxdk-run.ps1 -Project ports/xbox-inputtesters-rxdk -Until "INPUTTEST SCREEN launcher" -Keep
  python tools/xemu-control.py pad up
  python ports/xbox-inputtesters-rxdk/tools/xemu-smoketest.py
xemu only reads the pad while its window has focus, so this script focuses xemu while it presses
(then gives focus back). The launcher must be on the Gamepad card (as after boot).
"""
import ctypes, subprocess, sys, time, glob, os
u = ctypes.windll.user32
X = [sys.executable, "tools/xemu-control.py"]
log = max(glob.glob("logs/xbox-inputtesters-rxdk-*-serial.log"), key=os.path.getmtime)
def lines(): return [l for l in open(log, errors="ignore").read().splitlines() if "INPUTTEST" in l]
prev = u.GetForegroundWindow()
found = []
@ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, ctypes.c_void_p)
def cb(h, _):
    n = ctypes.create_unicode_buffer(256); u.GetWindowTextW(h, n, 256)
    if n.value.startswith("xemu") and u.IsWindowVisible(h): found.append(h)
    return True
u.EnumWindows(cb, 0); h = found[0]
def focus(w): u.keybd_event(0x12,0,0,0); u.SetForegroundWindow(w); u.keybd_event(0x12,0,2,0); time.sleep(0.3)
def run(*a): subprocess.run(X + list(a), stdout=subprocess.DEVNULL)
def wait_for(text, n0, secs=20):
    t = time.time()
    while time.time() - t < secs:
        if any(text in l for l in lines()[n0:]): return True
        time.sleep(0.2)
    return False
def combo():
    ps = [subprocess.Popen(X + a, stdout=subprocess.DEVNULL) for a in
          (["trigger","L","1","1800"], ["trigger","R","1","1800"], ["hold","BACK","1800"])]
    for p in ps: p.wait()
ok = True
try:
    focus(h)
    for rights, name in ((0,"gamepad"), (1,"keyboard"), (2,"mouse")):
        n0 = len(lines())
        for _ in range(rights): run("press","RIGHT"); time.sleep(0.3)
        run("press","A")
        r = wait_for(f"SCREEN {name}", n0); print(f"launch {name}:", r); ok &= r
        time.sleep(3); run("shot", f"logs/inputtesters-{name}.png"); focus(h)
        n1 = len(lines()); combo()
        r = wait_for("SCREEN launcher", n1); print(f"back from {name}:", r); ok &= r
        time.sleep(2)
    run("shot", "logs/inputtesters-final.png")
finally:
    focus(prev)
print("\n".join(lines())); print("ALL OK" if ok else "FAILED")

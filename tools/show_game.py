#!/usr/bin/env python3
"""The program of its own (docs/own_program.md) on the screen, played by hand, as a player would start it: no recording, real time, real mouse. Steam has to run.

  python tools/show_game.py <folder for pictures> [step ...]      steps, one after the other:
      wait:<seconds>   click:<x>,<y>   right:<x>,<y>   move:<x>,<y>   key:<number>   type:<letters>   shot:<name>   close
  x and y count in the game's picture of 800 by 600. Without `close` at the end the program is ended by force. PVZRE_OWN_BUILD chooses the build.

It plays in a folder of its own (`aside` in pvz.txt): your own saves, settings and Steam's cloud stay as they are, and that is looked at afterwards.
The pictures show the game: they belong in analysis/ or outside of the repository."""
import ctypes, pathlib, shutil, struct, subprocess, sys, tempfile, time, zlib
from ctypes import wintypes
import own_dll
from session import changed, saves
U, K = ctypes.windll.user32, ctypes.windll.kernel32; WIDTH, HEIGHT = 800, 600

def window_of(process):
    found = []
    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def look(window, _):
        owner = wintypes.DWORD(); U.GetWindowThreadProcessId(window, ctypes.byref(owner))
        if owner.value == process.pid and U.IsWindowVisible(window): found.append(window)
        return True
    U.EnumWindows(look, 0); return found
def title(window): room = ctypes.create_unicode_buffer(200); U.GetWindowTextW(window, room, 200); return room.value
def inside(window): r, p = wintypes.RECT(), wintypes.POINT(); U.GetClientRect(window, ctypes.byref(r)); U.ClientToScreen(window, ctypes.byref(p)); return p.x, p.y, r.right, r.bottom
class Mouse:
    def __init__(self, window): self.window = window
    def front(self):
        """Nothing is clicked unless the game's window is in front: another program might lie there."""
        if U.GetForegroundWindow() != self.window: U.keybd_event(0x12, 0, 0, 0); U.SetForegroundWindow(self.window); U.keybd_event(0x12, 0, 2, 0); time.sleep(.3)
        if U.GetForegroundWindow() != self.window: raise SystemExit("the game's window does not come to the front: nothing clicked")
    def move(self, x, y): self.front(); a, b, w, h = inside(self.window); U.SetCursorPos(a + x * w // WIDTH, b + y * h // HEIGHT); time.sleep(.15)
    def click(self, x, y, down=2, up=4): self.move(x, y); U.mouse_event(down, 0, 0, 0, 0); time.sleep(.08); U.mouse_event(up, 0, 0, 0, 0); time.sleep(.2)
    def key(self, number): self.front(); U.keybd_event(number, U.MapVirtualKeyW(number, 0), 0, 0); time.sleep(.05); U.keybd_event(number, U.MapVirtualKeyW(number, 0), 2, 0); time.sleep(.1)
def shot(window, path):
    """What the screen shows there, as a png."""
    x, y, w, h = inside(window); G = ctypes.windll.gdi32; pointer = ctypes.c_void_p
    U.GetDC.restype = G.CreateCompatibleDC.restype = G.CreateCompatibleBitmap.restype = G.SelectObject.restype = pointer
    screen = pointer(U.GetDC(None)); paper = pointer(G.CreateCompatibleDC(screen)); picture = pointer(G.CreateCompatibleBitmap(screen, w, h)); G.SelectObject(paper, picture); G.BitBlt(paper, 0, 0, w, h, screen, x, y, 0xCC0020)
    head = struct.pack("<IiiHHIIiiII", 40, w, -h, 1, 32, 0, 0, 0, 0, 0, 0); dots = ctypes.create_string_buffer(w * h * 4); G.GetDIBits(paper, picture, 0, h, dots, ctypes.create_string_buffer(head, 1024), 0)
    G.DeleteObject(picture); G.DeleteDC(paper); U.ReleaseDC(None, screen); dots = bytearray(dots.raw); dots[0::4], dots[2::4] = dots[2::4], dots[0::4]; dots[3::4] = b"\xff" * (w * h)
    part = lambda kind, data: struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data)); rows = b"".join(b"\0" + dots[i:i + w * 4] for i in range(0, len(dots), w * 4))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)) + part(b"IDAT", zlib.compress(rows)) + part(b"IEND", b""))
def main():
    if len(sys.argv) < 2 or sys.argv[1].startswith("--"): print(__doc__); return 2
    U.SetProcessDPIAware(); pictures = pathlib.Path(sys.argv[1]); pictures.mkdir(parents=True, exist_ok=True); before = saves(); program = own_dll.OWN.with_name("pvz.exe"); closed = None
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as place:
        folder = pathlib.Path(place); [shutil.copy(program.with_name(n), folder) for n in ("pvz.exe", "pvz_game.dll")]; (folder / "pvz.txt").write_text("aside")
        game = subprocess.Popen([str(folder / "pvz.exe")], cwd=folder)
        try:
            for _ in range(60):
                if game.poll() is not None or window_of(game): break
                time.sleep(.5)
            for step in sys.argv[2:]:
                what, _, more = step.partition(":"); windows = window_of(game)
                if game.poll() is not None or not windows: print(f"{step}: the program is gone ({game.poll()})"); break
                mouse = Mouse(windows[0]); numbers = [int(n) for n in more.split(",")] if what in ("click", "right", "move", "key") else []
                if what == "wait": time.sleep(float(more))
                elif what == "click": mouse.click(*numbers)
                elif what == "right": mouse.click(*numbers, 8, 16)
                elif what == "move": mouse.move(*numbers)
                elif what == "key": mouse.key(*numbers)
                elif what == "type": [mouse.key(U.VkKeyScanW(ord(c)) & 0xFF) for c in more]
                elif what == "shot": shot(windows[0], pictures / f"{more}.png"); print(f"{more}: {len(windows)} windows, {title(windows[0])!r}")
                elif what == "close": U.PostMessageW(windows[0], 0x10, 0, 0); closed = game.wait(30)
                else: print(f"{step}: no such step"); break
        except subprocess.TimeoutExpired: print("asked to close, but it did not end within 30 seconds")
        finally:
            if game.poll() is None: game.kill(); game.wait(10)
        log = folder / "pvz.log"; print(f"ended with {closed if closed is not None else game.returncode}"); print(log.read_text(errors="replace")[-3000:] if log.exists() else "no log")
    print(f"YOUR OWN SAVES CHANGED: {changed(before)}" if changed(before) else "your own saves are as they were"); return int(closed is None)  # the number is whatever the last call left, as in the original
if __name__ == "__main__": sys.exit(main())

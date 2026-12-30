"""Bench for the program of the framework (framework/app/program_*): properties, dialogs, shared pictures and a recording made by hand; its virtual functions, windows, drawing and Windows itself are stand-ins that note what they are asked."""
import struct

SLOTS = {0x20: "", 0x50: "", 0x5C: "", 0x16C: "", 0x28: "n", 0x1C: "n", 0x154: "n", 0x2C: "", 0x30: "", 0x34: "", 0x38: "", 0x40: "", 0x58: "", 0x64: "nbtttn", 0x6C: "", 0x70: "", 0x80: "t", 0x84: "t", 0x88: "n", 0x8C: "t", 0x90: "t", 0xA8: "", 0xB0: "t", 0xB4: "tt", 0xC8: "", 0xCC: "", 0xF0: "nn", 0xF4: "nn", 0xF8: "b", 0xFC: "b", 0x110: "bbb", 0x114: "b",
         0x12C: "nn", 0x134: "n", 0x138: "nbb", 0x140: "", 0x144: "", 0x148: "", 0x14C: "", 0x168: "nt", 0xB8: "nn", 0x150: "n", 0x158: "nbb", 0x15C: "", 0x184: "", 0x78: "ttn", 0x178: "", 0x54: "",
         0x48: "n", 0x4C: "", 0x60: "", 0x68: "", 0x174: "", 0xAC: "", 0xBC: "", 0xD0: "c", 0x94: "tb"}  # arguments: n number, b yes or no, t text
WINDOWS = {"EnterCriticalSection": "n", "LeaveCriticalSection": "n", "Sleep": "n", "EnumWindows": "nn", "ChangeDisplaySettingsA": "nn", "ShellExecuteA": "nccnnn", "RegCloseKey": "n", "RegDeleteValueA": "nc", "GetCurrentThread": "", "SetThreadPriority": "nn", "MessageBoxA": "nccn", "MessageBoxW": "nwwn",
           "ReleaseCapture": "", "IsWindowEnabled": "n", "ShowWindow": "nn", "SetForegroundWindow": "n", "SetActiveWindow": "n", "SetCapture": "n", "SetWindowLongA": "nnn", "DestroyWindow": "n", "OutputDebugStringA": "c", "InvalidateRect": "nnn", "SetFocus": "n", "DestroyCursor": "n", "CloseHandle": "n", "timeBeginPeriod": "n", "timeEndPeriod": "n", "DefWindowProcA": "nnnn", "DefWindowProcW": "nnnn", "BeginPaint": "nn", "EndPaint": "nn", "MoveWindow": "nnnnnn", "SetTimer": "nnnn", "PlaySoundA": "cnn", "PostMessageA": "nnnn", "OpenClipboard": "n", "EmptyClipboard": "", "GlobalUnlock": "n", "SetClipboardData": "nn", "CloseClipboard": ""}
COMMANDS = {"FileExists": 0xE, "RegistryWrite": 0xC, "RegistryRead": 0xB, "DemoSync": 0x12, "GetClipboard": 0x12, "WriteB": 0x10, "ReadBuffer": 0xF}

class Bits:
    """Bits as the recording holds them, the lowest first."""
    def __init__(self): self.value, self.count = 0, 0
    def put(self, value, count): self.value |= (value & (1 << count) - 1) << self.count; self.count += count; return self
    def bytes(self, data):
        for c in data: self.put(c, 8)
        return self
    def data(self): return self.value.to_bytes((self.count + 7) // 8, "little")

class ProgramParts:
    """Part of the bench Misc."""
    def sleeps(self, x):
        n = x.u32(self.loops); x.put(self.loops, max(0, n - 1)); x.put(self.clock, x.u32(self.clock) + 10)
        if n < 2: x.write(self.host + 0x56A, b"\1"); "Thread" in self.name and x.write(self.host + 0x365, b"\1"); ("ShutDown" in self.name or "Destruct" in self.name) and x.write(self.host + 0x56E, b"\0")
    def seen(self, x, kinds): return [{"n": lambda v: self.shown(v), "b": lambda v: v & 255, "p": lambda v: x.u32(v), "t": lambda v: self.told(x, v), "c": lambda v: self.letters(x, v), "w": lambda v: x.read(v, 200).decode("utf-16-le", "replace").split("\0")[0]}[k](x.arg(i)) for i, k in enumerate(kinds)]
    def programs(self):
        m, b, host, say = self.m, self.b, self.host, self.note; table = m.u32(host); device = self.device; self.choice = m.alloc(4); self.loops = m.alloc(4); self.clock = m.alloc(4); self.volume = m.alloc(8); self.fake_number = 0x77
        def method(at, table, name, kinds, act=None): m.put(table + at, self.stub(lambda x: (say(f"{name} {at:#x} {self.seen(x, kinds)}"), x.ret(act(x) & 0xFFFFFFFF if act else self.bit(), 4 * len(kinds)))))
        def real(at, table, name):
            code = m.alloc(16); m.write(code, b"\xDD\x05" + struct.pack("<I", self.volume) + b"\xC3"); m.put(table + at, self.stub(lambda x: (say(f"{name} {at:#x}"), x.set(eip=code))))
        for at, kinds in SLOTS.items(): method(at, table, "program", kinds, (lambda x: self.dialogs[1]) if at == 0x64 else None)
        for at in (0xE0, 0xE4): real(at, table, "program")
        def loop(x): n = x.u32(self.loops); x.put(self.loops, n - 1); say("loop"); x.write(host + 0x365, bytes([n <= 1])); x.write(host + 0x366, bytes([n & 1])); return 1
        def step(x): n = x.u32(self.loops); x.put(self.loops, n - 1); say("step"); x.write(x.arg(0), bytes([n <= 1])); return x.u32(self.gives) >> n & 1
        def once(x): n = x.u32(self.loops); x.put(self.loops, max(0, n - 1)); say(f"update {n}"); x.put(host + 0x4E4, x.u32(host + 0x4E4) + (n > 1)); return int(n > 1 or not n and self.bit())
        m.put(table + 0x24, self.stub(lambda x: x.ret(once(x)))); m.put(table + 0x1C, self.stub(lambda x: x.ret(once(x), 4)))
        method(0x170, table, "program", "n")
        m.put(table + 0x180, self.stub(lambda x: x.ret(loop(x)))); m.put(table + 0x17C, self.stub(lambda x: x.ret(step(x), 4)))
        m.put(table + 0x188, self.stub(lambda x: (say(f"message {self.seen(x, 'nnnn')}"), x.put(x.arg(4), 0x99), x.ret(int(x.u32(self.gives) & 15 == 0), 20))))
        self.check = self.stub(lambda x: (say(f"password? {x.arg(0):#x}"), x.ret(self.bit(), 4)))
        # sounds, music, one sound
        voice = m.alloc(4); voices = m.alloc(0x40); m.put(voice, voices); method(0x18, voices, "voice", "n"); method(0x1C, voices, "voice", "bb"); sounds = m.u32(self.sounds); method(0x14, sounds, "sounds", "nn"); method(0x3C, sounds, "sounds", ""); method(0x20, sounds, "sounds", "n", lambda x: voice if self.bit() else 0); method(0x30, sounds, "sounds", "nn"); method(0x38, sounds, "sounds", "nb"); real(0x2C, sounds, "sounds")
        self.music = m.alloc(4); music = m.alloc(0x80); m.put(self.music, music); method(0x44, music, "music", "nn"); method(0x4C, music, "music", ""); method(0x18, music, "music", "")
        # windows and dialogs
        self.window = m.alloc(0x240); windows = m.alloc(0x80); m.put(self.window, windows)
        for at, kinds in ((0, "n"), (0xC, "n"), (0x10, "n"), (0x28, ""), (0x70, "")): method(at, windows, "windows", kinds)
        self.dialogs = []; dialog = m.alloc(0x180)
        for at, kinds in ((0, "n"), (0xA0, "nnnn"), (0x124, "n"), (0x128, "")): method(at, dialog, "dialog", kinds, (lambda x: 90) if at == 0x124 else None)
        for i in range(5): d = m.alloc(0x16C); m.put(d, dialog); m.put(d + 0x158, 10 + i); self.dialogs.append(d)
        put_number = lambda at, v: m.put(at, v); q = self.quiet
        def tree(at, *arguments, **more): m.write(host + at, m.read(self.tree(*arguments, **more), 0x20)); m.put(host + at, host + at)
        tree(0x324, {n: self.dialogs[i] for i, n in enumerate((3, 7, 20))}, put_number, 4, put_key=put_number, keyed=0x10)
        names = (b"NAME", b"other", b"a name longer than fifteen", b"Zz")
        wide = lambda at, v: (m.put(at, 0, 0, 0, 0, 0, len(v), 7), m.write(at + 4, v.decode().encode("utf-16-le") + b"\0\0"))
        self.seller = []  # what the seller's file may say
        def switch(at, v): m.write(at, bytes([v & 1, 0])); v == 2 and self.seller.append(at)
        def said(at, v): wide(at, v); v == b"A title" and self.seller.append(at)
        tree(0x694, {n: v for n, v in zip((*names, b"Title"), (b"one", b"", b"seven l", b"q", b"A title"))}, said, 0x1C); tree(0x6B4, {**{n: i & 1 for i, n in enumerate(names)}, b"NoReg": 2}, switch, 4, marks=0x2C); tree(0x6D4, {n: 5 * i for i, n in enumerate(names)}, put_number, 4)
        tree(0x6F4, {n: 1.5 * i for i, n in enumerate(names)}, lambda at, v: m.write(at, struct.pack("<d", v)), 8, key=0x10)
        self.known = [self.fake_known() for _ in range(6)]
        tree(0x46C, {p: 0 for p in self.known[:4]}, lambda at, v: None, 0, put_key=put_number, keyed=0x10)
        self.entries_shared = []
        def put_names(at, v): self.put_text(at, v[0]); self.put_text(at + 0x1C, v[1])
        def put_shared(at, v): m.put(at, self.known[v], 1); self.entries_shared.append(at)
        tree(0x48C, {(b"ONE", b""): 0, (b"ONE", b"V"): 1, (b"TWO", b""): 2, (b"A LONGER NAME OF A PICTURE", b"X"): 3}, put_shared, 8, put_key=put_names, keyed=0x44)
        def ring(at, values):
            nodes = [m.alloc(8 + 4 * max(2, len(values[0]))) for _ in range(len(values) + 1)]; m.put(host + at, host + at); m.put(host + at + 0x14, nodes[0], len(values))
            for i, n in enumerate(nodes): m.put(n, nodes[(i + 1) % len(nodes)], nodes[i - 1], *(values[i - 1] if i else ()))
            return nodes[1:]
        ring(0x344, [(d,) for d in self.dialogs[:2]]); self.messages = ring(0x380, [(0,) * 7] * 3); self.marks = ring(0x62C, [(0,) * 8] * 2); self.late = ring(0x520, [(i, self.dialogs[i]) for i in (0, 1, 2)])
        # the device and the windows' own functions
        m.put(host + 0x320, self.window); self.card = m.alloc(0x100); m.put(device + 0x34, self.card); surface = m.alloc(4); surfaces = m.alloc(0x40); m.put(surface, surfaces); method(0x28, surfaces, "surface", "n"); method(0x4C, surfaces, "surface", "n"); self.surface = surface
        for at, name, kinds, act in ((0x562B40, "device starts", "nb", lambda x: x.u32(self.choice)), (0x5625E0, "screen picture", "", lambda x: 0x5150), (0x564C90, "video only", "b", None), (0x5650A0, "forgets 3D", "n", None), (0x565400, "device shows", "n", None),
                                     (0x54F640, "windows update", "", None), (0x54F690, "windows update part", "n", None), (0x54F090, "windows got focus", "", None), (0x54F0E0, "windows lost focus", "", None), (0x54E730, "windows let go", "", None), (0x54EE30, "windows modal", "n", None), (0x54EE60, "windows no modal", "n", None), (0x54EF60, "windows size", "nn", None),
                                     (0x54F1E0, "windows draw", "", None), (0x564A00, "drawing room", "nn", None), (0x561EA0, "new device", "n", lambda x: (x.write(x.ecx, x.read(self.device, 0xD64)), x.ecx)[-1]), (0x54EAD0, "into picture", "pp", lambda x: (x.put(x.arg(0), x.u32(x.arg(0)) + 3 & 0xFFFFFFFF), 1)[-1]), (0x54F9D0, "mouse down", "nnn", None), (0x54F8C0, "mouse up", "nnn", None), (0x54FB90, "mouse to", "nn", None), (0x54FD70, "mouse away", "nn", None), (0x54FDD0, "wheel", "n", None), (0x54FEB0, "key down", "n", None), (0x54FF20, "key up", "n", None), (0x54FE20, "letter", "b", None),
                                     (0x567B40, "pointer", "n", None), (0x567BB0, "pointer to", "nn", None), (0x5D9E70, "messages", "n", None), (0x612780, "shared read", "n", None), (0x612BF0, "tells of", "n", None), (0x612AC0, "shared written", "n", None), (0x6128B0, "asks others", "ttt", None), (0x612940, "shares", "ttn", lambda x: self.content + 0x5000 if self.bit() else 0),
                                     (0x5A1800, "attributes", "n", None), (0x59F180, "draws", "nnn", None), (0x59E8C0, "drawing ends", "", None)):
            q(at, lambda x, name=name, kinds=kinds, act=act: (say(f"{name} {self.shown(x.ecx)} {self.seen(x, kinds)}"), x.ret(act(x) if act else self.bit(), 4 * len(kinds))))
        def shared(x):
            say(f"shared? {self.seen(x, 'tt')}")
            if not self.bit(): return x.ret(0, 16)
            x.put(x.arg(2), self.content + 0x5000); x.put(x.arg(3), 20); x.ret(1, 16)
        q(0x605350, lambda x: (say("which windows?"), x.ret(self.bit()))); q(0x5D5000, lambda x: (say(f"mouse {x.arg(0)} {x.arg(1)}"), x.ret(0)))
        for at, name in ((0x5D6800, "marks"), (0x5D71B0, "mute"), (0x5D6DE0, "to time"), (0x5D52C0, "recording picture"), (0x5D4B60, "speed")): q(at, lambda x, name=name: (say(name), x.ret()))
        for at, name in ((0x5D8FE0, "display"), (0x5CEF00, "program info"), (0x5CEAF0, "screen picture kept")): q(at, lambda x, name=name: (say(f"{name} {x.ecx:#x}"), x.ret()))
        for at, name in ((0x62E390, "fmod"), (0x62C640, "bass")): q(at, lambda x, name=name: (say(f"{name} {x.ecx:#x} {x.arg(0):#x}"), x.ret(x.ecx, 4)))
        q(0x5FD130, lambda x: (say("measures"), x.ret())); q(0x5FD190, lambda x: (say("measured"), x.ret())); q(0x5FD2A0, lambda x: (say("results"), self.put_text(x.arg(0), b"so many"), x.ret(x.arg(0))))
        q(0x5BAF20, lambda x: (say(f"font {self.shown(x.ecx)} {self.seen(x, 'ntnnnnn')}"), x.put(x.ecx, 0x55), x.ret(x.ecx, 28))); q(0x6A2083, lambda x: (say(f"at the end {x.arg(0):#x}"), x.ret(0)))
        for at, name, count in ((0x59EA50, "font used", 1), (0x59EA70, "colour", 1), (0x59EB80, "fills", 4), (0x59F130, "writes", 3)): q(at, lambda x, name=name, count=count: (say(f"{name} {[x.u32(x.arg(0) + i) for i in (0, 4, 8, 12)] if name == 'colour' else self.seen(x, 'tnn') if count == 3 else self.seen(x, 'n' * count)}"), x.ret(0, 4 * count)))
        q(0x5CC3F0, lambda x: (say(f"all ends {x.ecx:#x}"), x.ret())); q(0x6A60A1, lambda x: (x.write(x.arg(0), b"10:20:30\0"), x.ret(x.arg(0)))); q(0x6A2696, lambda x: (say(f"line {self.seen(x, 'ncccn')}"), x.ret(1)))
        method(0, music, "music", "n"); method(0, sounds, "sounds", "n"); self.gone = m.alloc(4); ending = m.alloc(0x40); m.put(self.gone, ending); method(0, ending, "device", "n"); method(0x2C, ending, "resources", "n"); method(4, ending, "adverts", "n"); m.put(device, ending)
        for at, name in ((0x54E2C0, "windows made"), (0x60A2E0, "resources made")): q(at, lambda x, name=name: (say(f"{name} {x.ecx:#x} {x.arg(0):#x}"), x.ret(x.ecx, 4)))
        q(0x636B50, lambda x: (say("reader of JPEG 2000"), x.ret(0))); spare = m.alloc(8); m.call(0x5E7A50, spare, spare + 4, ecx=host + 0x714); m.call(0x4465C0, esi=host + 0x608)
        q(0x5DE610, lambda x: (say(f"old recordings {self.seen(x, 'tnb')}"), x.ret(x.u32(self.gives) & 7)))
        q(0x5E2AC0, lambda x: (say(f"keeps {self.shown(x.ecx)} {[x.u32(x.arg(0) + i) for i in (0, 4, 8, 12)]}"), x.ret(0, 4)))
        q(0x612550, shared); q(0x6A14CA, lambda x: (say(f"writes {x.read(x.arg(0), min(200, x.arg(1) * x.arg(2)))} {x.arg(3):#x}"), x.ret(x.arg(2))))
        q(0x59E760, lambda x: (say(f"drawing on {self.shown(x.arg(0))}"), x.ret(x.ecx, 4)))
        q(0x5623E0, lambda x: (say(f"names {x.arg(1)}"), x.write(x.arg(0), struct.pack("<I12sIII", 0, b"answer", 0, 6, 15)), x.ret(x.arg(0))))
        def drawn(x): say(f"new picture {x.arg(0):#x}"); x.write(x.ecx, x.read(self.known[0], 4)); x.write(x.ecx + 8, struct.pack("<7I", 0, 0, 0, 0, 0, 0, 15)); x.ret(x.ecx, 4)
        q(0x571BD0, drawn); q(0x55AC00, lambda x: (say(f"new dialog {self.seen(x, 'nnnbtttn')}"), x.ret(x.ecx, 32)))
        q(0x6A5B27, lambda x: (say(f"thread {self.seen(x, 'nnn')}"), x.ret(9))); q(0x6A1EC4, lambda x: (say(f"exit {x.arg(0)}"), x.ret()))
        call = self.windows_call
        for name, kinds in WINDOWS.items(): call(name, len(kinds), lambda x, name=name, kinds=kinds: (name == "Sleep" and self.sleeps(x), say(f"{name} {self.seen(x, kinds)}"), 33 if name == "ShellExecuteA" and self.bit() else self.bit())[-1])
        def place(x): x.put(x.arg(0), *((x.u32(self.gives) >> i & 15) * 100 - 100 & 0xFFFFFFFF for i in (0, 4))); return 1
        def moved(x, by): x.put(x.arg(1), *(x.u32(x.arg(1) + i) + by & 0xFFFFFFFF for i in (0, 4))); return 1
        call("WindowFromPoint", 2, lambda x: (say(f"window at {x.arg(0)} {x.arg(1)}"), 0x33 if x.u32(self.gives) >> 8 & 3 else 0x34)[-1]); call("GetCursorPos", 1, place); call("ScreenToClient", 2, lambda x: moved(x, -7)); call("ClientToScreen", 2, lambda x: moved(x, 7)); call("LoadCursorA", 2, lambda x: x.arg(1) + 1); call("SetCursor", 1, lambda x: (say(f"cursor {x.arg(0):#x}"), 1)[-1]); call("CoInitialize", 1, lambda x: (say("objects"), 0)[-1]); call("GetCurrentThreadId", 0, lambda x: 5)
        def desktop(x): x.put(x.arg(2), 0, 5, 1024, 768); return 1
        def around(x): say(f"around {x.arg(1):#x} {x.arg(2)}"); x.put(x.arg(0), 0xFFFFFFFC, 0xFFFFFFE2, x.u32(x.arg(0) + 8) + 4, x.u32(x.arg(0) + 12) + 4); return 1
        call("SystemParametersInfoA", 4, desktop); call("AdjustWindowRect", 3, around); call("GetActiveWindow", 0, lambda x: 0x33 + (x.u32(self.gives) >> 8 & 1)); call("CreateWindowExA", 12, lambda x: (say(f"window {self.seen(x, 'nccnnnnnnnnn')}"), 0x33)[-1])
        call("GetSystemMetrics", 1, lambda x: x.u32(self.gives) >> 11 & 1 if x.arg(0) == 86 else ((1024, 768), (300, 200))[x.u32(self.gives) >> 9 & 1][x.arg(0) & 1]); call("GetClientRect", 2, lambda x: (x.put(x.arg(1), 0, 0, 640 + (x.u32(self.gives) >> 10 & 255), 480), 1)[-1]); call("GetWindowRect", 2, lambda x: (x.put(x.arg(1), 10, 20, 700, 550), 1)[-1]); call("GetWindowLongA", 2, lambda x: (say(f"program of {x.arg(0):#x} {x.arg(1)}"), x.u32(self.owner))[-1])
        call("MessageBoxA", 4, lambda x: (say(f"box {self.seen(x, 'nccn')}"), 6 + self.bit())[-1])
        call("GetModuleFileNameA", 3, lambda x: (x.write(x.arg(1), b"C:\\a folder of games\\game.exe\0"), 30)[-1])
        call("RegOpenKeyA", 3, lambda x: (say(f"key {self.seen(x, 'nc')}"), x.put(x.arg(2), 0x46), answer(x, 12))[-1]); self.owner = m.alloc(4)
        call("PeekMessageA", 5, lambda x: (say(f"message? {[x.arg(i) for i in range(1, 5)]}"), x.u32(self.loops) and (x.put(self.loops, x.u32(self.loops) - 1), 1)[-1])[-1]); call("TranslateMessage", 1, lambda x: (say("translates"), 1)[-1]); call("DispatchMessageA", 1, lambda x: (say("message"), x.write(host + 0x365, bytes([not self.bit()])) if x.u32(self.loops) & 1 else 0, 1)[-1])
        self.passes = m.alloc(4); call("timeGetTime", 0, lambda x: (x.put(self.clock, x.u32(self.clock) + x.u32(self.passes)), x.u32(self.clock))[-1] if x.u32(self.passes) else x.u32(self.clock)); call("GetTickCount", 0, lambda x: x.u32(self.clock)); call("GetCommandLineA", 0, lambda x: self.content)
        answer = lambda x, i: 2 * (x.u32(self.gives) >> i & 1)
        call("RegOpenKeyExA", 5, lambda x: (say(f"registry {self.seen(x, 'ncnn')}"), x.put(x.arg(4), 0x44), answer(x, 0))[-1]); call("RegCreateKeyExA", 9, lambda x: (say(f"new key {self.seen(x, 'ncncnnn')}"), x.put(x.arg(7), 0x45), x.put(x.arg(8), 1), answer(x, 1))[-1])
        call("RegSetValueExA", 6, lambda x: (say(f"value {self.seen(x, 'ncnn')} {x.read(x.arg(4), min(x.arg(5), 200))}"), 0)[-1])
        def query(x):
            say(f"asks {self.seen(x, 'ncn')} {x.u32(x.arg(5))}")
            if answer(x, 2): return 2
            kind = 1 + 3 * (x.u32(self.gives) >> 3 & 1); data = b"some words" if kind == 1 else struct.pack("<I", x.u32(self.gives) >> 4 & 3); x.put(x.arg(3), kind); x.write(x.arg(4), data[:x.u32(x.arg(5))]); x.put(x.arg(5), min(len(data), x.u32(x.arg(5)))); return 0
        call("RegQueryValueExA", 6, query); call("GetWindowPlacement", 2, lambda x: (say(f"placement {x.arg(0):#x} {x.u32(x.arg(1))}"), x.put(x.arg(1) + 8, x.u32(self.gives) >> 5 & 7), x.put(x.arg(1) + 28, 21, 22, 23, 24), 1)[-1])
        room = m.alloc(0x800); call("GlobalAlloc", 2, lambda x: (say(f"shared room {x.arg(0):#x} {x.arg(1)}"), room)[-1]); call("GlobalLock", 1, lambda x: (say(f"locks {x.arg(0):#x}"), 0 if x.arg(0) == 0x66 else x.arg(0))[-1])
        call("GetClipboardData", 1, lambda x: (say(f"from clipboard {x.arg(0)}"), (0, 0x66, self.content, self.content)[x.u32(self.gives) >> 7 & 3])[-1])
        def widen(x): n = x.arg(3); t = x.read(x.arg(2), n) if n < 1 << 31 else self.letters(x, x.arg(2)) + b"\0"; n = len(t); say(f"wide {t} {x.arg(5)}"); x.arg(4) and x.write(x.arg(4), b"".join(struct.pack("<H", c) for c in t)); return n
        call("MultiByteToWideChar", 6, widen)
        self.begins(call); self.owns()
        self.tape = m.alloc(0x400); m.call(0x63C200, ecx=host + 0x5BC); m.put(host + 0x5BC + 0x10, self.tape, self.tape, self.tape + 0x400)
        for at in [host + i for i in (0xC, 0x28, 0x7C, 0x424, 0x60, 0x98, 0x584, 0x5A0, 0x3CC)] + [n + 8 for n in self.marks]: m.put(at + 0x18, 15); self.rooms[at] = m.alloc(0x400)
        for at in (device + 0xD48, self.card + 0x78): m.put(at + 0x18, 15); self.rooms[at] = m.alloc(0x400)
        self.listener = m.alloc(0x40); listening = m.alloc(0x40); m.put(self.listener, listening, listening); method(4, listening, "listener", "n"); method(8, listening, "listener", "n"); self.area = m.alloc(0x10); m.put(self.area, 3, 4, 20, 10); self.clean = m.alloc(0x40)
        b.places |= {"Program*": [host], "FrameworkDialog*": self.dialogs, "PictureName*": [self.pair(b"a", b"a name of many letters")], "TextPair*": [self.pair(b"a", b"")], "Area*": [self.area], "bool*": [self.clean]}; b.places.setdefault("void*", [self.clean]); b.fixed |= {host + i for i in (0x320, 0x3A0, 0x514)} | {t + i for t in (table, windows, dialog, surfaces, self.window, device, listening) for i in range(0, 0x20, 4)}
        b.outside.clear()
    def begins(self, call):
        """What the program asks for at its start: names for messages, locks and windows, the size of the screen."""
        say, q = self.note, self.quiet; self.screen = self.m.alloc(12)
        call("RegisterWindowMessageA", 1, lambda x: (say(f"message named {self.seen(x, 'c')}"), 0xC001)[-1]); call("CreateMutexA", 3, lambda x: (say(f"lock {self.seen(x, 'nnc')}"), 0x70)[-1]); call("GetLastError", 0, lambda x: (0, 0xB7)[self.bit()])
        call("LoadIconA", 2, lambda x: (say(f"icon {self.seen(x, 'nc')}"), 0x71)[-1]); call("CreateCursor", 7, lambda x: (say(f"new cursor {self.seen(x, 'nnnnnnn')}"), 0x72 + x.arg(1))[-1])
        call("RegisterClassA", 1, lambda x: (say(f"windows {struct.unpack('<9I', x.read(x.arg(0), 36))} {self.letters(x, x.u32(x.arg(0) + 36))}"), self.bit())[-1])
        call("EnumDisplaySettingsA", 3, lambda x: (say(f"screen? {self.seen(x, 'nn')}"), x.write(x.arg(2) + 0x68, x.read(self.screen, 12)), 1)[-1]); call("ChangeDisplaySettingsA", 2, lambda x: (say(f"screen {x.u32(x.arg(0) + 0x28):#x} {struct.unpack('<3I', x.read(x.arg(0) + 0x68, 12))} {x.arg(1)}"), self.bit())[-1])
        for at, name, kinds, pops in ((0x63FA40, "archive", "t", 4), (0x628140, "sound", "nb", 8), (0x606290, "language", "t", 0), (0x6A20EB, "random from", "n", 0), (0x6C03DA, "into folder", "c", 0), (0x6066A0, "for everyone", "t", 0)): q(at, lambda x, name=name, kinds=kinds, pops=pops: (say(f"{name} {self.shown(x.ecx) if pops else ''} {self.seen(x, kinds)}"), x.ret(x.ecx, pops)))
        # the picture of the screen as a file
        for at, name, pops in ((0x571F60, "takes surface", 4), (0x5733B0, "lets surface go", 0), (0x571D00, "picture ends", 0)): q(at, lambda x, name=name, pops=pops: (say(f"{name} {self.seen(x, 'n' * (pops // 4))}"), x.ret(0, pops)))
        def pixels(x): say(f"pixels {x.u32(self.device + 0x68)}"); x.put(x.ecx + 0x24, 640, 480); x.put(x.ecx + 0x38, self.bit() * self.content); x.ret(x.u32(x.ecx + 0x38))
        q(0x57B190, pixels); q(0x636360, lambda x: (say(f"png {self.told(x, x.arg(0))} {struct.unpack('<3I', x.read(x.arg(1) + 4, 12))} {x.arg(2)}"), x.ret(1)))
        q(0x5CD540, lambda x: (say("reads the recording"), self.put_text(x.arg(0), b"what is wrong"), x.ret(self.bit(), 4)))
    def owns(self):
        """What the maker's own kind of program adds: adverts and licence only note that they were asked; the library's streams of files give lines by a count."""
        say, q, m = self.note, self.quiet, self.m; parts = m.alloc(8); m.put(parts, 0, 0x5C)
        for at, name, pops in ((0x5FDA20, "adverts made", 0), (0x5FDC20, "adverts read", 0), (0x5FF3E0, "adverts updated", 0), (0x607E40, "test login made", 4)): q(at, lambda x, name=name, pops=pops: (say(f"{name} {self.shown(x.ecx)}"), x.ret(x.ecx, pops)))
        q(0x638460, lambda x: (say(f"licence kept {self.told(x, x.esp + 4)} {self.told(x, x.esp + 32)} {x.arg(14)} {x.arg(15)}"), x.ret(1, 64)))
        q(0x5E3F50, lambda x: (say(f"stream {self.seen(x, 'cnnn')}"), x.put(x.ecx, parts), x.put(x.ecx + 0x58, 5 * bool(self.bit() or self.bit())), x.put(x.ecx + 0x64, 0), x.ret(x.ecx, 16)))
        def line(x): n = x.u32(self.loops); x.put(self.loops, max(0, n - 1)); say(f"line {x.arg(1)} {x.arg(2) & 255}"); x.write(x.arg(0), (b"", b"a line with %NAME% in it", b"%other%", b"%", b"plain")[n % 5] + b"\0"); x.put(x.ecx + 0x64, int(n < 2)); x.ret(x.ecx, 12)
        q(0x5DF250, lambda x: (say(f"start {x.ecx:#x}"), x.ret())); q(0x6171C0, line); q(0x5E40F0, lambda x: (say("stream ends"), x.ret(0))); q(0x68EC43, lambda x: (say("its common part ends"), x.ret(0))); q(0x5F2270, lambda x: x.ret(x.arg(0), 4)); q(0x6A20FD, lambda x: x.ret(x.u32(self.gives) >> 3 & 0x7FFF))
        q(0x5F2A60, lambda x: (say(f"written {self.letters(x, x.arg(1))}"), x.ret(x.arg(0)))); q(0x5E1DA0, lambda x: (say(f"letter {x.arg(0) & 255}"), x.ret(x.ecx, 4))); q(0x5E1FA0, lambda x: (say("written out"), x.ret(x.ecx)))
        self.own_texts = [self.host + i for i in (0x748, 0x764, 0x780, 0x79C, 0x7BC, 0x7E4, 0x800, 0x81C, 0x838)] + [0x7E37C4, 0x7E39DC]
        for at in self.own_texts: m.put(at + 0x18, 15); self.rooms[at] = m.alloc(0x400)
    def pair(self, one, two): a = self.m.alloc(0x40); self.put_text(a, one); self.put_text(a + 0x1C, two); return a
    def fake_known(self):
        """A picture of the program with a table that notes."""
        m = self.m; p = m.alloc(0x100); table = m.alloc(0x100); m.put(p, table); m.put(p + 0x24, 16, 8)
        for at, kinds in ((0, "n"), (0x5C, ""), (0x60, ""), (0x6C, ""), (0x74, "nnnb"), (0x78, "nn"), (0xC8, "tt"), (0x50, ""), (0x80, "nn"), (0x84, "n")): m.put(table + at, self.stub(lambda x, at=at, kinds=kinds: (self.note(f"picture {x.ecx:#x} {at:#x} {self.seen(x, kinds)}"), x.ret(1, 4 * len(kinds)))))
        return p
    def program_case(self, names):
        rng, give, pokes, m, host = self.rng, self.give, self.pokes, self.m, self.host; choose = rng.choice; short = self.name.split("_")[1]; text = lambda at, *some: self.text(pokes, at, choose(some)); bit = lambda p=.5: int(rng.random() < p); byte = lambda at, p=.5: pokes.__setitem__((host + at, 1), bit(p)); word = lambda at, *some: pokes.__setitem__((host + at, 4), choose(some) & 0xFFFFFFFF)
        def real(at, *some): pokes[at, 4], pokes[at + 4, 4] = struct.unpack("<II", struct.pack("<d", choose(some)))
        pokes[0x731CDC, 4] = host; pokes[0x731CCB, 1] = bit(.1); pokes[0x731CF4, 1] = bit(); pokes[0x731CC8, 1] = 1; pokes[0x7E3E94, 4] = choose((0, 4000, 9000)); pokes[self.clock, 4] = choose((5000, 4500, 9500, 5100)); pokes[self.loops, 4] = rng.randrange(1, 5); pokes[self.choice, 4] = choose((0, 0, 6, 7, 3)); pokes[self.gives, 4] = rng.getrandbits(32); real(self.volume, 0.0, 0.5)
        for at in (0x365, 0x366, 0x36A, 0x4B8, 0x500): byte(at, .15)
        for at in (0x367, 0x368, 0x369, 0x37C, 0x39C, 0x3A4, 0x420, 0x421, 0x469, 0x4AC, 0x53E, 0x53F, 0x541, 0x542, 0x569, 0x56A, 0x56B, 0x56C, 0x56E, 0x570, 0x574, 0x604, 0x64A, 0x64B, 0x654, 0x664, 0x666, 0x675, 0xF2): byte(at)
        word(0xB4, 0, 0, 50, 1000); word(0xB8, 5, 77); word(0xBC, -3, 9); word(0xC0, 800, 641); word(0xC4, 600, 7)
        for at in (0xD0, 0xD8, 0xE0, 0xE8): real(host + at, 0.0, 0.85, 0.333, 1.0)
        word(0x460, 0, 0, 1, 2); word(0x464, 0, 1); real(host + 0x4C8, 0.0, 30.0, 190.0, 200.0); word(0x4D0, 0, 4400, 4990); word(0x4EC, 0, 1, 2); word(0x578, 0, 10); word(0x57C, 0, 5, 10, 12); word(0x514, 0, self.sounds, self.sounds, self.sounds) if short in ("PlaySample", "PlaySamplePanned", "SetSfxVolume", "SwitchScreenMode") else None; word(0x3A8, self.music) if short in ("Update", "UpdateFrames") else word(0x3A8, 0, self.music)
        if short == "ReleaseAllKeys": word(0x320, self.window, self.window, 0)
        if short in ("Remove3DData", "BeginPopup"): word(0x3A0, 0, self.device, self.device)
        pokes[self.device + 0x34, 4] = choose((0, self.card)); pokes[self.is3d, 1] = bit(); pokes[self.device + 0x58, 4] = choose((0, self.surface, self.surface)); pokes[self.device + 0x7C, 4] = choose((800, 1024)); pokes[self.device + 0x80, 4] = choose((600, 768)); pokes[self.device + 0xC4, 4] = choose((60, 100)); text(self.device + 0xD48, b"", b"what the card says"); text(self.card + 0x78, b"", b"bad"); pokes[self.window + 0x110, 4] = choose((0, 1))
        for i in range(0x11C, 0x21C, 28): pokes[self.window + i, 1] = 1
        updates = rng.randrange(100, 140); late = choose((0, 3, 15, 16, 40)); word(0x4E4, updates); word(0x5F0, updates - late); word(0x5FC, 3)
        for at in (0x580, 0x581, 0x582): byte(at, .4 if at != 0x582 else .2)
        text(host + 0x7C, b"Maker\\Game", b"Maker\\Game", b"Maker\\Game\\", b""); text(host + 0x424, b"http://here", b"some words")
        for at in (0x364, 0x3AC, 0x468, 0x4B9, 0x4BA, 0x4F8, 0x501, 0x53C, 0x56D, 0x56F, 0x575, 0x655, 0x665, 0xFC): byte(at, .3)
        for at in (0x4B0,): word(at, 0, 5, 9, 10, 30)
        word(0x4B4, 10, 10, 20); word(0x4E8, 0, 1, 1, 2, 2, 3); real(host + 0x4F0, 1.0, 1.0, 1.0, 0.0, 2.0, 0.55); real(host + 0x4C0, 0.0, 0.5, 1.5, 3.0); real(host + 0x4C8, 0.0, 5.0, 7.0, 10.0, 30.0, 190.0); word(0x650, 60, 75, 100); word(0x4DC, 4); word(0x4FC, 0, 0, updates + 2, updates + 50); word(0x508, 0, 4990); word(0x50C, 0, 0, 1, 2); word(0x510, *range(14)); word(0x658, 0, 1, 2, 3); word(0x65C, 0, 4000, 4900); word(0x660, 0, 30, 98, 99, 200); word(0x360, 0, 5, 6); word(0x374, 0, 0x33); word(0x100, 0, 0xC001); word(0x5E8, 300, 0); word(0x5EC, 300, 0); word(0x41C, 0, 0x44); word(0x518, 0x45); word(0x51C, 0x46); word(0x4E0, 0, 9)
        for i in range(14): word(0x3E8 + 4 * i, 0, 0x5000 + i)
        for i in range(0xD20, 0xD30, 4): pokes[self.device + i, 4] = choose((0, 293, 300, 93))
        pokes[self.device + 0xC8, 4] = choose((0, 20)); pokes[0x7E4F30, 4] = rng.randrange(2); pokes[0x7E4F2C, 4] = choose((0, 4900))
        if short == "ProcessMessage":
            word(0x374, 0x33); word(0x378, 0x34); word(0x398, 0, 1, 2, 3); word(0x3A0, self.device); word(0x320, *(self.window,) * 9, 0); byte(0x365, .3); word(0x4E4, updates); byte(0x53D, .9); byte(0x648); byte(0x64C, .8); byte(0x36B, .2); pokes[0x731D4E, 1] = bit(.1); word(0x5E8, 100, 90, 0); word(0x5EC, 100, 120); word(0x440, 0, 0, 0, 10000, 20000); word(0x444, 9000, 20000); word(0x448, 0, 9000, 14000); pokes[self.clock, 4] = choose((9100, 20100, 20900, 22900, 25000))
            pokes[self.device + 0xA0, 4] = choose((800, 1400)); pokes[self.device + 0xA4, 4] = choose((600, 1400)); pokes[self.window + 0x110, 4] = rng.randrange(8); pokes[self.window + 0x12C, 4] = choose((0, 0x010100, 0x0100, 0x010100)); byte(0x36A, .1); byte(0x364, .1); byte(0x580)
            for n in self.messages:
                kind = choose((3, 5, 5, 0x10, 0x15, 0x1C, 0x1C, 0x7E, 0x100, 0x101, 0x102, 0x103, 0x104, 0x104, 0x105, 0x113, 0x113, 0x113, 0x113, *range(0x200, 0x209), 0x209, 0x20A, 0x20B, 0x114, 0x1F0, 0x50, 0x80, 0x110)); what = choose((0, 1, 2, 13, 13, 0x44, 0x44, 0x1F2)) if kind != 0x20A else choose((120, -120 & 0xFFFF, 240)) << 16
                for i, v in enumerate((choose((0x33, 0x33, 0x33, 0x34, 0x35, 0x35)), kind, what, choose((100, 90, 130, 400, 0xFFFF)) | choose((100, 120, 160, 500)) << 16, 1, 2, 3)): pokes[n + 8 + 4 * i, 4] = v
            if rng.random() < .55:
                n = self.messages[0]; pokes[n + 8, 4], pokes[n + 12, 4] = 0x33, choose((5, 5, 0x113, 0x113, 0x113, 0x104)); byte(0x581, .1); byte(0x39C, 0); byte(0x365, 0); byte(0x364, .1); byte(0x36A, .1); byte(0x36B, .1); byte(0x53F); byte(0x469); byte(0x53E); byte(0x420, .8); byte(0x367); word(0x440, 0, 0, 13000, 20000); pokes[0x731D4E, 1] = bit(.2); word(0x444, 0, 22800); word(0x448, 0); pokes[self.gives, 4] = choose((1, 2, 5, 3)) << 5; pokes[self.clock, 4] = choose((22900, 25000)); pokes[n + 12, 4] == 0x104 and pokes.__setitem__((n + 16, 4), 13)
        for at in (0x584, 0x5A0, 0x3CC): text(host + at, b"demo", b"d", b"C:\\demo.dmo", b"a\\\\b", b"") if at != 0x3CC else text(host + at, b"1.2", b"a version of many letters")
        for n in self.marks: text(n + 8, b"here", b"a mark with a longer name"); pokes[n + 0x24, 4] = rng.randrange(99)
        if short in ("WriteDemoBuffer", "ReadDemoBuffer"):
            pokes[self.answer, 4] = choose((1, 1, 1, 0)); give("error", self.texts[2]); name = choose((b"1.2", b"1.2", b"other", b"x" * 300)); text(host + 0x3CC, b"1.2"); called = lambda t: struct.pack("<H", len(t)) + t; count = rng.randrange(3); marks = struct.pack("<I", count + choose((0, 0, 0, 1))) + b"".join(called(choose((b"one", b"a longer name of a mark"))) + struct.pack("<I", 7) for _ in range(count)); version = choose((1, 2, 2, 2, 3))
            tail = struct.pack("<I", 500) + choose((b"", b"recorded", b"a longer recording")); data = struct.pack("<III", choose((0x42BEEF78,) * 5 + (1,)), version, 1234) + struct.pack("<H", len(name)) + name[:255] + (struct.pack("<I", len(marks) + choose((0, 0, 0, 0, 900))) + marks if version > 1 else b"") + tail
            self.bytes_at(pokes, self.content, data); pokes[self.length, 4] = len(data); pokes[self.at, 4] = 0
        if short in ("DrawDirtyStuff", "MakeWindow"):
            word(0x320, self.window); pokes[0x731CF0, 4], pokes[0x731CF8, 4] = self.known[:2]; pokes[0x7E3E9C, 4] = choose((0, 4900)); short == "DrawDirtyStuff" and word(0x320, *(self.window,) * 5, 0); pokes[self.clock, 4] = choose((5000, 5010, 6100)); word(0x504, 0, 4990, 4995); word(0x508, 0, 4900, 5005, 5050); byte(0x55C); word(0x560, 0, 1, 2); pokes[0x731CF4, 1] = bit(.1); byte(0x571); word(0x3A0, self.device); text(host + 0x60, b"Title", b"a title of many letters"); byte(0x569); byte(0x56A)
        if short == "MakeWindow": word(0x3A0, 0, self.device, self.device); byte(0x649); byte(0x667); byte(0x668); word(0xB8, -1, 0, 1000, 100); word(0xBC, -1, 0, 700, 100); word(0xC0, 800, 640); word(0xC4, 600, 480); pokes[self.choice, 4] = choose((0, 0, 0, 4, 5, 6, 6, 7, 3)); pokes[self.card + 0xBA, 1] = bit(); word(0x374, 0, 0x33)
        if short == "PointerThread": word(0x3A0, self.device); byte(0x365, .05)
        if short == "RunUpdates": word(0x514, self.sounds)
        if short == "ProcessDemo": byte(0x365, .2)
        if short in ("RunUpdates", "DrawDirtyStuff"): pokes[self.passes, 4] = choose((0, 0, 7, 90, 400))
        if short == "MakeWindow": byte(0x36B)
        if short == "EnforceCursor": word(0x510, *range(13), 0, 10, 11, 12); word(0x3A0, *(self.device,) * 9, 0)
        if short == "EnforceCursor" and rng.random() < .4: at = choose((0, 10, 11, 12, 13, 13)); word(0x41C, 0); word(0x510, at); word(0x3E8 + 4 * at, 0); byte(0x53C, 1); byte(0x364, 0)
        if short == "ShutDown": word(0x3A0, self.device, self.device, 0)
        for d in self.dialogs: pokes[d + 0x160, 4] = choose((0xFFFFFFFF, 1000)); pokes[d + 0x48, 4] = choose((0, 300))
        for n in self.late: pokes[n + 8, 4] = rng.randrange(3); pokes[n + 12, 4] = choose((0, *self.dialogs[:3]))
        for e in self.entries_shared: pokes[e + 4, 4] = choose((0, 0, 1, 2)); pokes[e, 4] = choose((0, *self.known[:4]))
        # the recording
        tape = Bits(); command = next((c for k, c in COMMANDS.items() if k in short), 0x1F); wants = bit(.7); word(0x5DC, 0)
        if wants: brief = short == "PrepareDemoCommand" and bit(); tape.put(late & 15, 4).put(brief, 1).put(rng.randrange(2) if brief else command, 1 if brief else 5)
        if command == 0x12: words = self.words_plain(); data = struct.pack("<H", len(words)) + words if short != "DemoSyncBoolean" else bytes([bit()]); tape.put(len(data), 32).bytes(data)
        elif short == "ProcessDemo":
            tape = Bits()
            for i in range(rng.randrange(1, 4)):
                brief = bit(.3); tape.put(late & 15 if not i else choose((0, 0, 1)), 4).put(brief, 1)
                kind = rng.randrange(2) if brief else choose((0, 1, 1, 2, 2, 2, 2, 3, 4, 5, 6, 7, 8, 9, 10, 0x15, 0x17, 0x1F)); tape.put(kind, 1 if brief else 5).put(rng.getrandbits(24), 12 if brief and not kind else 4 if brief else {0: 24, 1: 1, 3: 8, 4: 8, 0x15: 8}.get(kind, 0))
                if kind == 5 and not brief: more = bit(); tape.put(more, 1).put(rng.getrandbits(16), 8 + 8 * more)
                if kind in (2, 0x17) and not brief: tape.put(rng.getrandbits(16) if kind != 2 else bit(), 8 if kind == 2 else 16)
        elif short == "ReadBuffer": size = rng.randrange(5); tape.put(bit(.8), 1).put(size, 32).put(rng.getrandbits(40), 40)
        elif command == 0xB: tape.put(bit(.8), 1); value = choose((struct.pack("<I", rng.randrange(3)), b"some letters")); tape.put(choose((1, 4)), 32).put(len(value), 32).bytes(value)
        else: tape.put(rng.getrandbits(16), 16)
        data = tape.data(); replays = pokes[host + 0x581, 1]; start = tape.count if not replays else 0; self.bytes_at(pokes, self.tape, data + bytes(8)); at = host + 0x5BC; pokes[at + 0x14, 4] = self.tape + len(data); pokes[at + 0x1C, 4] = tape.count; pokes[at + 0x20, 4] = 0; pokes[at + 0x24, 4] = tape.count; pokes[host + 0x5F4, 1] = wants
        # what it is asked with
        words = self.texts[1]; text(words, b"NAME", b"other", b"a name longer than fifteen", b"Zz", b"new", b"", b"Folder\\value", b"a\\longer folder in it\\name of a value", b"\\x"); wide = self.wides[1]; self.text(pokes, wide, self.words_plain(), True)
        if "name" in names and names["name"] == "Text*": give("name", words)
        for k, kind in names.items():
            if kind == "Text*" and k not in ("name", "result"): give(k, self.texts[2])
            if kind == "WideText*": give(k, wide)
        text(self.texts[2], b"some words", b"http://here", b"", b"a longer text with twenty letters")
        for k, v in (("number", choose((3, 7, 20, 5))), ("dialog", choose(self.dialogs)), ("modal", bit()), ("buttons", 2), ("part", 0x3F000000 if names.get("part") == "float" else self.area), ("code", 3), ("result", self.clean if names.get("result") != "Text*" else self.results[0]), ("isNew", choose((0, self.clean + 0x20))), ("clip", 0), ("widget", choose((0, self.dialogs[0]))), ("what", rng.randrange(3)), ("message", 0x400), ("cursor", rng.randrange(13)), ("pan", choose((0, -500)))):
            if k in names and names[k] not in ("bool",) or k == "modal" and k in names: give(k, v)
        if "listener" in names: give("listener", self.listener + 4); give("button", choose((1000, 1001, 5))); give("dialog", choose((1, 40)))
        if "picture" in names and names["picture"] == "void*": give("picture", choose(self.known))
        if short in ("GetSharedImage", "SetSharedImage"): text(words, b"one", b"TWO", b"!empty", b"", b"a longer name of a picture", b"new"); text(self.texts[2], b"", b"v", b"x")
        if short in ("GetString", "GetBoolean", "SetString", "SetBoolean", "SetInteger", "SetDouble"): pass
        for k in ("value", "otherwise", "volume"):
            if names.get(k) == "double": v = struct.unpack("<II", struct.pack("<d", choose((0.5, 1.0, 7.25)))); give(k, v[0]); give(k + " high", v[1])
            elif k in names and names[k] == "int": give(k, rng.randrange(100))
            elif k in names and names[k] in ("bool*", "int*"): give(k, self.clean)
        for k, v in (("kind", 1), ("length", None), ("root", 0x80000001)):
            if k in names: give(k, v if v is not None else 5)
        if short in ("RegistryReadKey", "RegistryRead"): give("kind", self.clean); give("value", self.clean + 8); give("length", self.clean + 4); pokes[self.clean + 4, 4] = 40
        if short == "RegistryWrite": give("value", self.clean + 8)
        if short == "IsAltKeyUsed": give("key", choose((13, 82, 114, 65)))
        if short == "FreeStringPair": give("pair", self.b.places["TextPair*"][0])
        if short == "FreeStringEntry": give("text", self.b.places["PictureName*"][0] + 0x1C)
        if short == "DemoSyncBuffer": give("buffer", self.buffer)
        if short == "DemoSyncBoolean": give("value", self.clean); pokes[self.clean, 1] = bit()
        if short in ("LoadProperties", "ReadProperties"): self.bytes_at(pokes, self.content, choose((b"<Properties><Integer id='NAME'>3</Integer></Properties>", b"<Properties><Integer", b"<Else>"))); pokes[self.length, 4] = 200; self.long = 200; pokes[self.interface, 4] = self.reader
        if short in ("LoadProperties",): pokes[self.length, 4] = 55
        if short in ("WriteBytesToFile", "WriteBuffer", "ReadBuffer"):
            size = choose((0, 9, 30)); give("size", size); give("data", self.content); give("path", self.texts[2]); give("buffer", self.buffer); self.bytes_at(pokes, self.content, bytes(range(40))); pokes[self.length, 4] = size; pokes[self.at, 4] = 0; pokes[self.answer, 4] = rng.randrange(16); pokes[self.interface, 4] = self.reader; pokes[self.content + 0x5000, 4] = choose((0x01010100, 0x02020201))
        if short in ("GetDesktopFolder", "GetFolderPath"): pokes[self.answer, 4] = rng.randrange(2); give("called", self.content); self.bytes_at(pokes, self.content, choose((b"shell32.dll\0", b"shfolder.dll\0"))); give("library", self.clean); pokes[self.missing, 4] = choose((6, 7, 7))
        if short == "LoopStep": give("updated", choose((0, self.clean)))
        line = choose((b'"C:\\a b\\game.exe" -x -y=3', b"game.exe one two", b"game.exe", b'"unfinished', b'"C:\\game.exe"', b"", b"some words"))
        if short in ("ReadCommandLine", "GetClipboard"): self.bytes_at(pokes, self.content, line + b"\0\0")
        if short == "Init":
            byte(0x365, .05); pokes[0x731CE0, 4] = choose((1, 1, 1, 0)); pokes[0x731CE4, 4] = choose((1, 1, 1, 0)); pokes[0x72DA98, 1] = pokes[0x72DA99, 1] = 0; pokes[0x7E3EC8, 1] = bit(); pokes[0x7E3EC9, 1] = bit(.8); pokes[0x731320, 4] = choose((0, 0x400000)); pokes[self.missing, 4] = 99; pokes[self.answer, 4] = choose((15, 15, 15, 0)); byte(0x37C, .3); byte(0x581); word(0x514, 0, self.sounds); byte(0xF0); byte(0xF1); word(0x374, 0, 0x33)
            text(host + 0x28, b"Maker"); text(host + 0x44, b"A product"); text(host + 0x98, b"C:\\a folder"); text(host + 0x5A0, b"demo", b"d", b"C:\\demo.dmo", b"\\\\there\\x", b"a:b", b"ab\\c"); wide_, high = choose((800, 640)), choose((600, 480, 900)); word(0xC0, wide_); word(0xC4, high)
            for i, v in enumerate((choose((16, 32, 24)), choose((wide_, wide_, wide_, 1024)), choose((high, high, high, 768)))): pokes[self.screen + 4 * i, 4] = v
        if self.name.startswith("SexyApp_"):
            for at in self.own_texts[:9]: text(at, b"", b"some words", b"a longer text with twenty letters")
            for at in (0x7E2DAC, 0x7E386C, 0x7E2D90): pokes[at + 0x14, 4] = 0; pokes[at + 0x18, 4] = 7
            build = self.content + 0x4000; self.bytes_at(pokes, build, choose((b"00000000no day", b"00001073a day of the year")) + b"\0"); pokes[0x7230D0, 4] = build; word(0x740, self.gone); word(0x744, 0, self.gone); word(0x858, 3); word(0x85C, 4); byte(0x854, 0); byte(0x855, 0); word(0x7D8, 77); word(0x7E0, 1073)
            if short == "Destruct": word(0x740, 0, self.gone)
            if short == "InitProperties": pokes[self.seller[0] + 0x14, 4] = choose((0, 7)); pokes[self.seller[1], 1] = bit()
            if short == "Delete": give("flags", rng.randrange(4))
            if short == "CommandLineArgument": text(words, b"-version", b"-betasite", b"-play", b"-else"); give("value", self.texts[2])
            if short == "OpenHtmlTemplate": give("path", self.texts[2]); pokes[self.count, 4] = rng.randrange(1, 4)
        if short == "TakeScreenshot": word(0x3A0, *(self.device,) * 5, 0); pokes[self.device + 0x68, 4] = choose((0, 0x5150, 0x5150, 0x5150)); pokes[self.count, 4] = rng.randrange(6)
        if short == "DebugKey": give("key", choose((0x71, 0x72, 0x72, 0x72, 0x77, 0x77, 0x79, 0x7A, 0x7A, 0x52, 0x52, 5))); word(0x320, self.window); pokes[self.window + 0x12C, 1] = bit(); pokes[self.window + 0x12E, 1] = bit(); pokes[0x731D4D, 1] = bit(); word(0x560, 0, 1); byte(0x55C); word(0x3A0, self.device)
        if short == "Start": byte(0x365, .1); byte(0x568); word(0x544, 0, 40, 900); word(0x564, 0, 0, 30); word(0x4DC, 4, 1000); word(0x4E0, 9, 700)
        if short == "CreateMusicInterface": byte(0xF0, .3); byte(0xF1); word(0x378, 0x34)
        if short.startswith("Make") and short.endswith("Image"):
            for i in (0x7E4FC4, 0x7E4FA0, 0x7E4F7C): pokes[i, 4] = rng.randrange(4)
            for i in (0x731CF0, 0x731CF8): pokes[i, 4] = choose((0, *self.known[:2]))
            pokes[0x7E2CF8, 1] = 0; real(0x7E2CF0, 400.0, 1500.0, 1003.0, 1000.0)
            pokes[0x731318, 4] = choose((0, 1, 60, 99, 0xFFFFFFFC)); pokes[0x731CF5, 1] = bit(.3); word(0x5E4, 9000, 700000); pokes[0x7E3E98, 4] = choose((0, 4900, 4400, 4000)); give("x", rng.randrange(900)); give("y", rng.randrange(700)); word(0x3A0, self.device); byte(0x56C)
        if short == "RemoveOldDemos": pokes[self.count, 4] = rng.randrange(5); give("start", self.texts[2]); give("kept", choose((0, 1, 2, 3, 5))); pokes[self.missing, 4] = 99
        if short == "GetProductVersion": give("path", self.texts[2]); (pokes.update({(0x7E3E88 + 4 * i, 4): m.u32(self.versions + 4 * i) for i in range(3)}) if bit() else pokes.__setitem__((0x7E3E88, 4), 0)); pokes[0x731CE8, 4] = 0x71
        if short == "LogScreenSaverError": give("error", self.texts[2]); pokes[0x72D823, 1] = bit(); pokes[self.answer, 4] = rng.randrange(8)
        if short == "Destruct": word(0x734, 0, self.gone); word(0x514, 0, self.sounds); word(0x320, self.window); word(0x3A0, *(self.device,) * 5, 0); end = m.u32(host + 0x33C); first = m.u32(end); pokes[first + 0x10, 4] = choose((0, m.u32(first + 0x10))); alone = bit(.2); alone and (pokes.__setitem__((end, 4), end), word(0x320, 0)); word(0xF8, 0, 0x70); word(0x378, 0, 0x34); pokes[0x731CF0, 4] = choose((0, self.known[4])); byte(0x37C, .2); byte(0x666, .7); byte(0x580, .2); pokes[0x731CC8, 1] = bit(.7); text(host + 0xC, b"Maker", b"a maker of many letters")
        if short == "ResourceError": word(0x734, self.b.places["ResourceManager*"][0])
        if short == "SplitCommandLine": text(self.texts[2], b"-a=1 -b", b'-name="two words" x', b"", b"a b  c", b'"q" r=', b"x=y=z", b"-one")
        if short == "CommandLineArgument" and not self.name.startswith("SexyApp_"): text(words, b"-play", b"-recnum", b"-recnum", b"-playnum", b"-playnum", b"-record", b"-demofile", b"-demofile", b"-screensaver", b"-changedir", b"-else", b"-a longer argument"); give("value", self.texts[2]); text(self.texts[2], b"3", b"0", b"-1", b"9", b"", b"C:\\a", b"x", b"a/\\", b"some path of letters")
        if short in ("WindowProc", "ScreenSaverMessage"):
            special = short == "ScreenSaverMessage"; kinds = (1, 1, 1, 1, 1, 1, 1, 0x112, 0x112, 0x200, 0x200, 6, 0x1C, 0x86, 0x100, 0x104, 0x201, 0x204, 0x207, 0x10, 0x10, 0x55, 0x111, 0x2000, 7, 0x205) if special else (2, 5, 5, 0xA, 0xF, 0x10, 0x13, 0x14, 0x15, 0x16, 0x1C, 0x20, 0x7E, 0xA1, 0x100, 0x100, 0x101, 0x102, 0x102, 0x102, 0x104, 0x104, 0x105, 0x106, 0x112, 0x112, 0x113, 0x200, 0x208, 0x20A, 0x214, 0x214, 0x214, 0x218, 0x218, 0xC001, 3, 1, 0x40, 0x114, 0x103, 0x209, 0x300)
            kind = choose(kinds); what = {0x112: lambda: choose((0xF170, 0xF170, 0xF170, 0xF140, 0xF140, 0xF140, 0xF040, 0xF050, 0xF063, 0xF013, 0xF100, 0xF200)), 0x102: lambda: choose(b"+-=PNMLJSpnmljs4567890xA~"), 0x104: lambda: choose((0x73, 0x12, 0x11, 5)), 0x100: lambda: choose((0x11, 0x12, 5)), 0x101: lambda: choose((0x11, 0x12, 5))}.get(kind, lambda: rng.randrange(3))()
            place = self.clean + 0x40; give("window", choose((0x10033, 0x10033, 0x10033, 0x10034))); give("kind", kind); give("what", what); give("where", place if kind == 0x214 else choose((100, 101)) | choose((50, 51)) << 16); give("answer", self.clean)
            for i, v in enumerate((choose((10, 0)), choose((20, 5)), choose((700, 900, 1300)), choose((550, 900)))): pokes[place + 4 * i, 4] = v
            nobody = not special and kind in (0xF, 0x14, 0x16, 0x20); pokes[self.owner, 4] = host if nobody or rng.random() < (.6 if kind in (0x13, 0xA1, 0x112, 0x218) else .9) else 0; word(0x374, 0x33); byte(0x37C, .1); byte(0x39C, .15); byte(0x36C, .8); byte(0x37D); byte(0x56B, .7); byte(0x573); byte(0x674, .8); byte(0x540); byte(0x53D); word(0x374, 0x10033); pokes[0x731D4E, 1] = bit(.2); pokes[0x731CFC, 4] = choose((0, 4900)); word(0x398, 0, 3, 3, 3); word(0x68C, 4, 16); word(0x690, 3, 9); byte(0x581); word(0x4B4, 10, 20); word(0x5E4, 9000); word(0x3A0, self.device); word(0x320, self.window)
            for n in self.messages: pokes[n + 12, 4] = choose((0x10, 0x113, 0x15, 0x7E, 5, 5, 5, 0x200, 0x200))
            pokes[0x7E3EA0, 1] = bit(.3); pokes[0x7E3EA4, 4] = choose((0, 2, 3, 3, 4)); pokes[0x7E3EA8, 4] = 100; pokes[0x7E3EAC, 4] = 50; pokes[0x7E3EB0, 1] = bit(.1); pokes[0x7E3EB4, 4] = choose((0, self.check, self.check))
            if special and rng.random() < .1: pokes[0x731CDC, 4] = 0
            if special: pokes[self.answer, 4] = 1
            if special and kind == 1 and bit(): pokes[self.gives, 4] = choose([v for v in range(0x400) if v % 3 == 1 and v & 0xC == 8]); pokes[0x7E3EB0, 1] = 0; pokes[0x7E3EA0, 1] = 0; pokes[0x731CDC, 4] = host
            if special: word(0x3A0, 0, self.device, self.device)

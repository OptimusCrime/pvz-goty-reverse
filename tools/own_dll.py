#!/usr/bin/env python3
"""Puts all our functions in the place of the original's in an emulated game (play_both.py, play_game.py): pvzre.dll as Detours does it, or with the word `own` the program of its own
(docs/own_program.md): pvz_game.dll, and none of the original's code left.

Whoever runs into the original's code then stops there: its place is filled with int 3, as in the real program."""
import collections, os, re, struct, sys, zlib
import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_INTR
import emutest
from emulate import STACK, STACK_SIZE
from emutest import AT, ROOT, SOURCES, Dll
from survey import IMG, offset
OWN = ROOT / "build" / os.environ.get("PVZRE_OWN_BUILD", "libraries") / "bin/Release/pvz_game.dll"
OWN_PROGRAM = "own" in sys.argv or os.environ.get("PVZRE_PLAY_OWN") == "1"
if OWN_PROGRAM: os.environ["PVZRE_PLAY_OWN"] = "1"  # for the workers
CODE, CODE_END, WINDOWS_AT = 0x401000, 0x6D5000, 0x0EE00000  # the last: where our library's calls of Windows arrive
SHARED = re.compile(r"^ORIGINAL\((0x[0-9A-F]+), [^,]+, (\w+), ", re.M)  # headers whose functions have a side of their own
HEADERS = ("framework/library.h", "framework/misc/file_libraries.h", "framework/misc/text_print.h", "framework/app/left_out.h")

def empty_places():
    """What own_program/player_copy.cpp writes where the original does nothing."""
    text = (ROOT / "src/own_program/player_copy.cpp").read_text(encoding="utf-8"); out = {}
    for address, taken, answer in re.findall(r"\{(0x[0-9A-F]{6}), (\d+)(?:, Answer::(\w+))?\}", text): out[int(address, 16)] = {"": b"", "No": b"\xb0\0", "Yes": b"\xb0\1"}[answer] + (b"\xc2" + struct.pack("<H", int(taken)) if int(taken) else b"\xc3")
    for a, b in re.findall(r"\{(0x[0-9A-F]{6}), (0x[0-9A-F]{6})\}", text): out[int(a, 16)] = b"\xe9" + struct.pack("<i", int(b, 16) - int(a, 16) - 5)
    return out

class OwnDll(Dll):
    def __init__(self):
        super().__init__(OWN); self.pe = pefile.PE(str(OWN)); base = self.pe.OPTIONAL_HEADER.ImageBase; self.named = {}
        for name, at in re.findall(r"^ \d{4}:[0-9a-f]{8}\s+\?(\w+)@(?:misc@)?pvzre@@\S+\s+([0-9a-f]{8}) ", OWN.with_suffix(".map").read_text(errors="replace"), re.M): self.named.setdefault(name, AT + int(at, 16) - base)
        self.shared = {int(a, 16): n for h in HEADERS for a, n in SHARED.findall((SOURCES / h).read_text(encoding="utf-8"))} | {0x607010: "PrintInto"}  # the last: what every text from a pattern goes through (text_print.h)
    def load(self, m):
        super().load(m)
        base = self.pe.OPTIONAL_HEADER.ImageBase; m.u.mem_map(WINDOWS_AT, 0x2000)
        for n, i in enumerate(i for library in self.pe.DIRECTORY_ENTRY_IMPORT for i in library.imports): m.names[WINDOWS_AT + 8 * n] = (i.name or b"#").decode(); m.put(AT + i.address - base, WINDOWS_AT + 8 * n)
        m.u.hook_add(UC_HOOK_CODE, m._import, None, WINDOWS_AT, WINDOWS_AT + 0x1FFF)  # answered as the original's calls are
        tls = self.pe.DIRECTORY_ENTRY_TLS.struct; raw = self.pe.get_data(tls.StartAddressOfRawData - base, tls.EndAddressOfRawData - tls.StartAddressOfRawData)
        block, blocks = self.spare, self.spare + len(raw) + tls.SizeOfZeroFill + 16; m.write(block, raw); m.put(blocks, block); m.put(0x2C, blocks); self.spare = (blocks + 31) & ~15  # the thread's own variables
    ANSWERED = ()
    def stand_ins(self, m, but=()):
        super().stand_ins(m, but)
        for address, name in self.shared.items():
            if address in m.stand_ins and name in self.named and address not in but: m.write(self.named[name], b"\xe9" + struct.pack("<i", address - self.named[name] - 5))
        m.u.ctl_flush_tb()
    def without_original(self, m):
        """Only jumps to ours, the emulator's stand-ins and the empty places are left of the code."""
        kept = {a: m.read(a, 5 if m.stand_ins[a] != a else 16) for a in m.stand_ins if CODE <= a < CODE_END}; m.write(CODE, b"\xcc" * (CODE_END - CODE))
        for a, code in empty_places().items(): m.write(a, code)
        for a, entry in self.entries.items(): m.write(a, b"\xe9" + struct.pack("<i", entry - a - 5))
        for a, code in kept.items(): m.write(a, code)
        fill = next(AT + e.address for e in self.pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name == b"pvzre_fill_tables"); m.call(fill)  # our tables of functions (framework/tables/own_table.h)
        def stops(u, number, data): m.bad = f"reaches the original's code at {m.eip - 1:#x}, called from {m.u32(m.esp):#x}"; u.emu_stop()
        m.u.hook_add(UC_HOOK_INTR, stops); m.u.ctl_flush_tb()

def differing(a, b, areas):
    """The words that differ between two machines. Two addresses of their stacks count as the same: they are left over in fields that nobody sets, and our functions use the stack differently."""
    out = []; on_stack = lambda v: STACK <= v < STACK + STACK_SIZE
    for start, size in areas:
        x, y = a.read(start, size), b.read(start, size)
        if x == y: continue
        for page in range(0, size, 0x1000):
            if x[page:page + 0x1000] == y[page:page + 0x1000]: continue
            for i in range(page, min(page + 0x1000, size), 4):
                v, w = int.from_bytes(x[i:i + 4], "little"), int.from_bytes(y[i:i + 4], "little")
                if v != w and not (on_stack(v) and on_stack(w)): out.append(start + i)
    return out
def unpack(m):
    """Python's zlib for both sides: the original's takes other room in memory than today's. What they unpack is compared by check_unpacking.py."""
    data = zlib.decompress(m.read(m.arg(2), m.arg(3))); m.write(m.arg(0), data); m.put(m.arg(1), len(data)); m.ret(0)
def prepare(m):
    """Before both sides run on: what would differ in the program of its own without mattering."""
    if OWN_PROGRAM: m.replace(0x637C10, unpack)
def join(m):
    """All our functions into this machine; m.calls counts how often each is entered, by its address in the original."""
    dll = OwnDll() if OWN_PROGRAM else Dll(); dll.load(m); m.calls = collections.Counter()
    for address in dll.entries:  # some tools write a few instructions of their own over a function: that is a stand-in, too
        if address not in m.stand_ins and m.read(address, 5) != IMG[offset(address):offset(address) + 5]: m.stand_ins[address] = address
    for address, entry in dll.entries.items():
        if address in m.stand_ins: continue  # absent in the emulator
        m.write(address, b"\xe9" + struct.pack("<i", entry - address - 5))
        at = dll.bodies.get(address, entry); m.u.hook_add(UC_HOOK_CODE, lambda u, a, n, x: m.calls.update((x,)), address, at, at)  # counted in ours: they call each other without the way over the original's address
    emutest.SPECS.update(emutest.functions()); dll.stand_ins(m)  # what the emulator has a stand-in for (music) is not run by ours either
    if OWN_PROGRAM: dll.without_original(m)
    m.u.ctl_flush_tb()

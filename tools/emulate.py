#!/usr/bin/env python3
"""Run single functions of the original in an emulator (unicorn) on memory we prepare.

This is not the game: no window, no files, no start-up code, no licence code. It answers "what does this
function do with these inputs". Calls into Windows stop the run unless a stand-in is given.

  from emulate import Machine
  m = Machine(); board = m.alloc(0x57d8); result = m.call(0x40c560, 9, edx=board)
"""
import os, struct
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_INVALID, UcError
from unicorn.x86_const import *
from survey import IMG, SECTIONS, BASE, ROOT

def _imports():
    """slot address -> (name, bytes of arguments removed by the function; None when unknown)"""
    import pefile
    pe = pefile.PE(str(ROOT / "analysis/game_image.bin"), fast_load=True); pe.parse_data_directories([pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
    return {i.address: (i.name or b"#%d" % i.ordinal).decode() for d in pe.DIRECTORY_ENTRY_IMPORT for i in d.imports}
IMPORTS = _imports()
# harmless stand-ins: name -> (arguments, result). Anything else stops the run and is named.
QUIET = {"EnterCriticalSection": (1, 0), "LeaveCriticalSection": (1, 0), "InitializeCriticalSection": (1, 0), "InitializeCriticalSectionAndSpinCount": (2, 1), "DeleteCriticalSection": (1, 0),
         "GetTickCount": (0, 1000), "timeGetTime": (0, 1000), "GetCurrentThreadId": (0, 1), "GetCurrentProcessId": (0, 1), "GetLastError": (0, 0), "SetLastError": (1, 0),
         "TlsGetValue": (1, 0), "GetProcessHeap": (0, 1), "InterlockedIncrement": (1, 1), "InterlockedDecrement": (1, 0), "SteamRemoteStorage": (0, 0), "Sleep": (1, 0),
         "AcquireSRWLockExclusive": (1, 0), "ReleaseSRWLockExclusive": (1, 0), "WakeAllConditionVariable": (1, 0)}  # the last three: today's library, before it makes a static variable of a function
REGS = {n: globals()["UC_X86_REG_" + n.upper()] for n in ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp", "eip")}
HEAP, HEAP_SIZE, STACK, STACK_SIZE, STOP = 0x10000000, 0x4000000, 0x0F000000, 0x100000, 0x0EFF0000
IMPORT_CODE, REPLACED = 0x0EF00000, 0x0EF80000
NEW, DELETE, FREE = 0x68EAD7, 0x69FD0A, 0x6A00DB

COVER = os.environ.get("PVZ_COVER")  # a folder: which ways the code took is noted there (tools/coverage.py)
if COVER: from ways import watch

WRONG = []  # the tester makes failures of these
SEEN = set()  # stand-ins looked at already, with what they take off the stack
def taken(address):
    """What the original's function at this address takes off the stack at its end; None if it can not be told."""
    from check_calls import walk
    from survey import offset
    if not 0x401000 <= address < 0x6D0000 or offset(address) is None: return None
    ends = walk(address)[0]; return ends.pop() if len(ends) == 1 else None

class Machine:
    def __init__(self):
        self.u = u = Uc(UC_ARCH_X86, UC_MODE_32)
        u.mem_map(BASE, 0x400000); u.mem_map(HEAP, HEAP_SIZE); u.mem_map(STACK, STACK_SIZE); u.mem_map(STOP, 0x1000)
        u.mem_map(0, 0x1000)  # thread block for the exception list at fs:[0]; segment base is 0
        for va, raw, size in SECTIONS: u.mem_write(va, IMG[raw:raw + size])
        self.top, self.stand_ins, self.actions, self.of = HEAP + 0x1000, {}, {}, {}; u.mem_map(REPLACED, 0x4000)
        u.hook_add(UC_HOOK_CODE, lambda u, a, s, d: self.actions[a](self), None, REPLACED, REPLACED + 0x3FFF)
        self.replace(NEW, lambda m: m.ret(m.alloc(max(m.arg(0), 1)))); self.replace(DELETE, lambda m: m.ret(0)); self.replace(FREE, lambda m: m.ret(0))
        u.hook_add(UC_HOOK_MEM_INVALID, self._invalid)
        if COVER: watch(u)
        self.bad = None; self.names = {}
        u.mem_map(IMPORT_CODE, 0x4000)
        for n, (slot, name) in enumerate(IMPORTS.items()): self.put(slot, IMPORT_CODE + 8 * n); self.names[IMPORT_CODE + 8 * n] = name
        u.hook_add(UC_HOOK_CODE, self._import, None, IMPORT_CODE, IMPORT_CODE + 0x3FFF)
    def _import(self, u, address, size, data):
        name = self.names.get(address, "?")
        if name in QUIET: self.ret(QUIET[name][1], 4 * QUIET[name][0])
        elif name in ("HeapAlloc",): n = self.arg(2); self.ret(self.alloc(n), 12)
        elif name in ("QueryPerformanceCounter", "QueryPerformanceFrequency"): self.put(self.arg(0), 1000, 0); self.ret(1, 4)
        elif name == "GetSystemTimeAsFileTime": self.put(self.arg(0), 0, 0x01D00000); self.ret(1, 4)
        elif name == "HeapFree": self.ret(1, 12)
        else: self.bad = f"calls Windows function {name}, callers {[hex(a) for a in self.callers()]}"; u.emu_stop()
    # memory
    def alloc(self, n):
        a = self.top; self.top += (n + 0x1F) & ~0xF
        if self.top > HEAP + HEAP_SIZE: raise MemoryError("emulated heap is full")
        return a
    def read(self, a, n): return bytes(self.u.mem_read(a, n))
    def write(self, a, data): self.u.mem_write(a, data)
    def u32(self, a): return struct.unpack("<I", self.read(a, 4))[0]
    def i32(self, a): return struct.unpack("<i", self.read(a, 4))[0]
    def f32(self, a): return struct.unpack("<f", self.read(a, 4))[0]
    def put(self, a, *values):
        for i, v in enumerate(values): self.write(a + 4 * i, struct.pack("<f", v) if isinstance(v, float) else struct.pack("<I", v & 0xFFFFFFFF))
    def text(self, s):
        a = self.alloc(len(s) + 1); self.write(a, s.encode("latin1") + b"\0"); return a
    def __getattr__(self, name):
        if name in REGS: return self.u.reg_read(REGS[name])
        raise AttributeError(name)
    def set(self, **regs):
        for k, v in regs.items(): self.u.reg_write(REGS[k], v & 0xFFFFFFFF)
    # stand-ins: a function that replaces the original at this address
    def arg(self, i): return self.u32(self.esp + 4 + 4 * i)
    def ret(self, value=None, pop=0):
        back = self.u32(self.esp); a = self.of.get(self.eip)
        if a is not None and (a, pop) not in SEEN:
            SEEN.add((a, pop)); real = taken(a)
            if real is not None and real != pop: WRONG.append(f"wrong stand-in for {a:#x}: takes {pop} bytes off the stack, the original {real}")
        if value is not None: self.set(eax=value)
        self.set(esp=self.esp + 4 + pop, eip=back)
    def replace(self, address, action):
        """One hook per address slows everything down, so the address gets a jump into one shared, hooked region."""
        if address not in self.stand_ins:
            self.stand_ins[address] = at = REPLACED + 16 * len(self.stand_ins); self.of[at] = address
            self.write(address, b"\xe9" + struct.pack("<i", at - address - 5)); self.u.ctl_flush_tb()
        self.actions[self.stand_ins[address]] = action
    def import_(self, slot, action):
        """Give an import address table slot a stand-in."""
        a = STOP + 0x100 + 16 * len(self.stand_ins); self.put(slot, a); self.replace(a, action)
    def callers(self, n=8):
        """Return addresses found on the stack, innermost first (may include stale ones)."""
        out, sp = [], self.esp
        while len(out) < n and sp < STACK + STACK_SIZE - 0x1000:
            v = self.u32(sp); sp += 4
            if 0x401000 <= v < 0x6D4E9C and (self.read(v - 5, 1) == b"\xe8" or self.read(v - 2, 1) == b"\xff" or self.read(v - 3, 1) == b"\xff"): out.append(v)
        return out
    def _invalid(self, u, kind, address, size, value, data):
        self.bad = f"touches {address:#x} at {self.eip:#x}, callers {[hex(a) for a in self.callers()]}"; return False
    def call(self, address, *stack, limit=5_000_000, seconds=0, **regs):
        """Call with stack arguments and registers; returns eax as a signed number. With seconds, a time limit replaces the instruction limit (much faster)."""
        sp = STACK + STACK_SIZE - 0x1000; self.put(sp, STOP, *stack)
        for r in ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp"): self.set(**{r: regs.get(r, 0)})
        self.set(esp=sp); self.u.reg_write(UC_X86_REG_FPCW, 0x27F); self.bad = None
        try: self.u.emu_start(address, STOP, timeout=int(seconds * 1e6), count=0 if seconds else limit)
        except UcError as e: raise RuntimeError(f"{address:#x}: {self.bad or e} (eip {self.eip:#x})") from None
        if self.bad: raise RuntimeError(f"{address:#x}: {self.bad}")
        if self.eip != STOP: raise RuntimeError(f"{address:#x}: did not finish (eip {self.eip:#x})")
        v = self.eax; return v - (1 << 32) if v >> 31 else v

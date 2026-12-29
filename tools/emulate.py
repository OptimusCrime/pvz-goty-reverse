#!/usr/bin/env python3
"""Run single functions of the original in an emulator (unicorn) on memory we prepare.

This is not the game: no window, no files, no start-up code, no licence code. It answers "what does this
function do with these inputs". Calls into Windows stop the run unless a stand-in is given.

  from emulate import Machine
  m = Machine(); board = m.alloc(0x57d8); result = m.call(0x40c560, 9, edx=board)
"""
import struct
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_INVALID, UcError
from unicorn.x86_const import *
from survey import IMG, SECTIONS, BASE
REGS = {n: globals()["UC_X86_REG_" + n.upper()] for n in ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp", "eip")}
HEAP, HEAP_SIZE, STACK, STACK_SIZE, STOP = 0x10000000, 0x4000000, 0x0F000000, 0x100000, 0x0EFF0000
NEW, DELETE, FREE = 0x68EAD7, 0x69FD0A, 0x6A00DB

class Machine:
    def __init__(self):
        self.u = u = Uc(UC_ARCH_X86, UC_MODE_32)
        u.mem_map(BASE, 0x400000); u.mem_map(HEAP, HEAP_SIZE); u.mem_map(STACK, STACK_SIZE); u.mem_map(STOP, 0x1000)
        u.mem_map(0, 0x1000)  # thread block for the exception list at fs:[0]; segment base is 0
        for va, raw, size in SECTIONS: u.mem_write(va, IMG[raw:raw + size])
        self.top, self.stand_ins, self.log, self.trace = HEAP + 0x1000, {}, [], None
        self.replace(NEW, lambda m: m.ret(m.alloc(max(m.arg(0), 1)))); self.replace(DELETE, lambda m: m.ret(0)); self.replace(FREE, lambda m: m.ret(0))
        u.hook_add(UC_HOOK_MEM_INVALID, self._invalid)
        self.bad = None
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
        back = self.u32(self.esp)
        if value is not None: self.set(eax=value)
        self.set(esp=self.esp + 4 + pop, eip=back)
    def replace(self, address, action):
        if address in self.stand_ins: self.u.hook_del(self.stand_ins[address])
        self.stand_ins[address] = self.u.hook_add(UC_HOOK_CODE, lambda u, a, s, d: action(self), None, address, address)
    def import_(self, slot, action):
        """Give an import address table slot a stand-in."""
        a = STOP + 0x100 + 16 * len(self.stand_ins); self.put(slot, a); self.replace(a, action)
    def _invalid(self, u, kind, address, size, value, data):
        self.bad = f"touches {address:#x} at {self.eip:#x}"; return False
    def call(self, address, *stack, limit=200_000_000, **regs):
        """Call with stack arguments and registers; returns eax as a signed number."""
        sp = STACK + STACK_SIZE - 0x1000; self.put(sp, STOP, *stack)
        for r in ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp"): self.set(**{r: regs.get(r, 0)})
        self.set(esp=sp); self.bad = None
        try: self.u.emu_start(address, STOP, count=limit)
        except UcError as e: raise RuntimeError(f"{address:#x}: {self.bad or e} (eip {self.eip:#x})") from None
        if self.eip != STOP: raise RuntimeError(f"{address:#x}: did not finish (eip {self.eip:#x})")
        v = self.eax; return v - (1 << 32) if v >> 31 else v

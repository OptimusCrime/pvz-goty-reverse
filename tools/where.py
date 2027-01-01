#!/usr/bin/env python3
"""Where a running pvz.exe is at the moment: for each of its threads the function and the calls that led there, with names. It only reads; the threads stand still for a moment.

  python tools/where.py [times]     PVZRE_OWN_BUILD chooses the build whose names are used
Like tools/crash.py it reads the stack word by word, so some places are left over from calls that had ended.
"""
import ctypes, subprocess, sys, time
from ctypes import wintypes as w
import crash, own_dll
K = ctypes.WinDLL("kernel32", use_last_error=True); P = ctypes.WinDLL("psapi")
CONTEXT_SIZE, FLAGS, CONTROL_WORD, EIP, ESP = 716, 0x1000F, 0x1C, 0xB8, 0xC4  # WOW64_CONTEXT, all but the debug registers
PRECISION = {0: "24", 1: "?", 2: "53", 3: "64"}  # binary digits of the floating-point unit
THREAD_RIGHTS, PROCESS_RIGHTS, THREADS = 0x004A, 0x0410, 4  # suspend, read the registers; query, read memory

class ThreadEntry(ctypes.Structure): _fields_ = [("size", w.DWORD), ("use", w.DWORD), ("id", w.DWORD), ("owner", w.DWORD), ("base", w.LONG), ("delta", w.LONG), ("flags", w.DWORD)]
for f, r, a in ((K.OpenThread, w.HANDLE, [w.DWORD, w.BOOL, w.DWORD]), (K.OpenProcess, w.HANDLE, [w.DWORD, w.BOOL, w.DWORD]), (K.CreateToolhelp32Snapshot, w.HANDLE, [w.DWORD, w.DWORD])): f.restype, f.argtypes = r, a
K.ReadProcessMemory.argtypes = [w.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
for f in (K.Thread32First, K.Thread32Next): f.argtypes = [w.HANDLE, ctypes.POINTER(ThreadEntry)]
for f in (K.SuspendThread, K.ResumeThread, K.CloseHandle): f.argtypes = [w.HANDLE]
K.Wow64SuspendThread.argtypes = [w.HANDLE]; K.Wow64GetThreadContext.argtypes = [w.HANDLE, ctypes.c_void_p]
P.EnumProcessModulesEx.argtypes = [w.HANDLE, ctypes.c_void_p, w.DWORD, ctypes.POINTER(w.DWORD), w.DWORD]; P.GetModuleBaseNameW.argtypes = [w.HANDLE, w.HMODULE, w.LPWSTR, w.DWORD]

def threads_of(process):
    shot = K.CreateToolhelp32Snapshot(THREADS, 0); entry = ThreadEntry(size=ctypes.sizeof(ThreadEntry)); out = []; more = K.Thread32First(shot, entry)
    while more: out += [entry.id] * (entry.owner == process); more = K.Thread32Next(shot, entry)
    K.CloseHandle(shot); return out
def modules(handle):
    room = (w.HMODULE * 512)(); need = w.DWORD(); P.EnumProcessModulesEx(handle, room, ctypes.sizeof(room), need, 3); out = []
    for m in room[:need.value // ctypes.sizeof(w.HMODULE)]: name = ctypes.create_unicode_buffer(260); P.GetModuleBaseNameW(handle, m, name, 260); out.append((m, name.value))
    return sorted(out)
def read(handle, at, size):
    room = ctypes.create_string_buffer(size); got = ctypes.c_size_t(); K.ReadProcessMemory(handle, at, room, size, got); return room.raw[:got.value]
def sample(handle, thread, known, base, all_modules):
    t = K.OpenThread(THREAD_RIGHTS, False, thread); context = ctypes.create_string_buffer(CONTEXT_SIZE); context[0:4] = FLAGS.to_bytes(4, "little")
    if not t: return None
    K.Wow64SuspendThread(t)
    try:
        if not K.Wow64GetThreadContext(t, context): return None
        at, top = (int.from_bytes(context.raw[i:i + 4], "little") for i in (EIP, ESP)); stack = read(handle, top, 0x1000 - (top & 0xFFF)) + read(handle, (top | 0xFFF) + 1, 0x1000)
    finally: K.ResumeThread(t); K.CloseHandle(t)
    def name(a):
        if base <= a < base + known[-1][0] + 0x1000: return crash.name_of(known, a - base)
        m = [(b, n) for b, n in all_modules if b <= a]; return f"{m[-1][1]}+{a - m[-1][0]:x}" if m and a - m[-1][0] < 0x2000000 else f"{a:x}"
    words = [int.from_bytes(stack[i:i + 4], "little") for i in range(0, len(stack) - 3, 4)]
    return f"{name(at)}, calculates with {PRECISION[context.raw[CONTROL_WORD + 1] & 3]} digits", [name(a) for a in words if base <= a < base + known[-1][0]][:25]

def main():
    found = subprocess.run(["tasklist", "/fi", "imagename eq pvz.exe", "/fo", "csv", "/nh"], capture_output=True, text=True, errors="replace").stdout.split('"')
    if len(found) < 4: print("pvz.exe is not running"); return 1
    process = int(found[3]); handle = K.OpenProcess(PROCESS_RIGHTS, False, process); all_modules = modules(handle); known = crash.places(own_dll.OWN.with_name("pvz_game.map"))
    base = next(b for b, n in all_modules if n.lower() == "pvz_game.dll")
    for _ in range(int(sys.argv[1]) if len(sys.argv) > 1 else 1):
        for thread in threads_of(process):
            if got := sample(handle, thread, known, base, all_modules):
                if got[1]: print(f"thread {thread}: {got[0]}\n    " + "\n    ".join(got[1]))
        print(flush=True); time.sleep(.5)
    return 0
if __name__ == "__main__": sys.exit(main())

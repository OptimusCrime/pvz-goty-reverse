"""Marks which ways the emulated code takes (src/ways.c); used by emulate.py when PVZ_COVER names a folder, read by coverage.py."""
import ctypes, multiprocessing.util, os, subprocess
from survey import BASE, ROOT
SIZE, WENT_ON, JUMPED, ENTERED = 0x400000, 1, 2, 4
LIB = ROOT / "analysis/ways.dll"

def build():
    """Compile the 64-bit helper with Visual Studio's compiler."""
    where = subprocess.run([r"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe", "-latest", "-products", "*", "-property", "installationPath"], capture_output=True, text=True).stdout.strip()
    work = ROOT / "analysis"; line = f'"{where}\\VC\\Auxiliary\\Build\\vcvars64.bat" && cl /nologo /O2 /LD "{ROOT / "src/ways.c"}" /Fe:ways.dll'
    p = subprocess.run(f'cmd /s /c "{line}"', cwd=work, capture_output=True, text=True, errors="replace")
    if not LIB.exists(): raise SystemExit("the helper was not built:\n" + p.stdout + p.stderr)

TABLE = None
def watch(u):
    global TABLE
    from unicorn.unicorn_py3.unicorn import uclib
    from unicorn import UC_HOOK_BLOCK
    if TABLE is None:
        TABLE = ctypes.create_string_buffer(4 + SIZE); watch.lib = ctypes.CDLL(str(LIB))
        multiprocessing.util.Finalize(None, keep, exitpriority=1)
    handle = ctypes.c_size_t(); add = uclib["uc_hook_add"]; add.restype = ctypes.c_int
    bad = add(u._uch, ctypes.byref(handle), ctypes.c_int(UC_HOOK_BLOCK), ctypes.cast(watch.lib.block, ctypes.c_void_p), ctypes.cast(TABLE, ctypes.c_void_p), ctypes.c_uint64(1), ctypes.c_uint64(0))
    if bad: raise RuntimeError(f"the helper could not be attached: {bad}")
def keep():
    import pathlib
    (pathlib.Path(os.environ["PVZ_COVER"]) / f"{os.getpid()}.ways").write_bytes(TABLE.raw[4:])
def merge(folder):
    """All tables in a folder as one; replaces them by the sum."""
    out = 0; files = list(folder.glob("*.ways"))
    for f in files: out |= int.from_bytes(f.read_bytes(), "little")
    data = out.to_bytes(SIZE, "little")
    if len(files) > 1: [f.unlink() for f in files]; (folder / "all.ways").write_bytes(data)
    return data

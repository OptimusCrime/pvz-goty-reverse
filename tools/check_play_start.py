#!/usr/bin/env python3
"""The start of playing back, with the original's own functions in the emulator: a real recording is loaded, then what the start asks for is read from it.
Before that the same without loading, as the original does it: it finds no properties file (docs/replaying.md).

  python tools/check_play_start.py [recording]     without one: the newest in recordings/raw; without any there is nothing to check
"""
import pathlib, struct, sys
from emulate import Machine
from recording import Recording
RAW = pathlib.Path(__file__).resolve().parent.parent / "recordings/raw"
def text(m, at, s): m.write(at + 4, s + b"\0"); m.put(at + 0x14, len(s), 15)
def main():
    found = sorted(RAW.glob("*.dmo"), key=lambda p: p.stat().st_mtime); path = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else found[-1] if found else None
    if not path: print("no recording to check"); return 0
    data = path.read_bytes(); r = Recording(data); m = Machine(); app = m.alloc(0xA18); f = [0]; seeds = []
    m.replace(0x6A2B64, lambda x: x.ret()); m.replace(0x69FD92, lambda x: x.ret(x.alloc(max(x.arg(0), 1)))); m.replace(0x68EAD7, lambda x: x.ret(x.alloc(max(x.arg(0), 1)))); m.replace(0x6A00DB, lambda x: x.ret()); m.replace(0x69FD0A, lambda x: x.ret())
    m.replace(0x6A0FA1, lambda x: x.ret(0x1234)); m.replace(0x5CDC80, lambda x: x.ret()); m.replace(0x605330, lambda x: (seeds.append(x.arg(0)), x.ret()))
    def read(x): n = x.arg(1) * x.arg(2); d = data[f[0]:f[0] + n]; x.write(x.arg(0), d) if d else None; f[0] += len(d); x.ret(len(d) // max(1, x.arg(1)))
    def seek(x): f[0] = struct.unpack("<i", struct.pack("<I", x.arg(1)))[0] + (0, f[0], len(data))[x.arg(2)]; x.ret(0)
    m.replace(0x6A134B, read); m.replace(0x6A1671, seek); m.replace(0x6A1893, lambda x: x.ret(f[0])); m.u.ctl_flush_tb()
    m.call(0x63C200, ecx=app + 0x5BC); text(m, app + 0x3CC, r.product.encode()); m.write(app + 0x581, b"\1"); m.write(app + 0x5F4, b"\1"); name, out, error = m.alloc(0x1C), m.alloc(0x20), m.alloc(0x1C); text(m, name, b"p.xml"); text(m, error, b""); m.call(0x63C200, ecx=out)
    ask = lambda: (m.call(0x5D3760, name, out, 0, ecx=app, seconds=30) & 0xFF, m.u32(out + 0x14) - m.u32(out + 0x10))
    first = ask(); m.write(app + 0x5F4, b"\1"); m.put(app + 0x5F0, 0); m.put(app + 0x5FC, 0); m.call(0x63C3E0, ecx=app + 0x5BC)
    loaded = m.call(0x5CD540, error, ecx=app, seconds=50) & 0xFF; got = []; want = []
    for t, n, v in r.commands():
        if n != "file read" or t: break
        want.append(v[0])
    for w in want: a = m.call(0x5D3760, name, out, 0, ecx=app, seconds=30) & 0xFF; start = m.u32(out + 0x10); got.append(m.read(start, m.u32(out + 0x14) - start) if a else None)
    good = not first[0] and loaded == 1 and got == want and seeds == [r.seed] and len(want) > 1
    print(f"{'ok  ' if good else 'FAIL'} {path.name}: without loading {'nothing' if not first[0] else 'something'} is read; loaded {loaded}, seed {'right' if seeds == [r.seed] else seeds}, {sum(g == w for g, w in zip(got, want))} of {len(want)} first files as recorded"); return not good
if __name__ == "__main__": sys.exit(main())

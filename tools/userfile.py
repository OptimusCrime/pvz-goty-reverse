#!/usr/bin/env python3
"""Read a player file (userN.dat) or the player list (users.dat). Layout: re/user_file.md.

  python tools/userfile.py <file>
Not yet checked on a real file. It stops if the version differs or the file does not end where expected.
"""
import struct, sys
from pathlib import Path

class Reader:
    def __init__(self, data): self.d, self.at = data, 0
    def get(self, form):
        size = struct.calcsize("<" + form)
        if self.at + size > len(self.d): raise ValueError(f"file ends inside a field at {self.at:#x}")
        v = struct.unpack_from("<" + form, self.d, self.at); self.at += size
        return v if len(v) > 1 else v[0]
    def end(self):
        if self.at != len(self.d): raise ValueError(f"{len(self.d) - self.at} bytes left over")

def player(data):
    r = Reader(data)
    if (v := r.get("I")) != 12: raise ValueError(f"version {v}, expected 12")
    out = {"numbers_0x50": r.get("3i"), "records_0x5c": r.get("100i"), "purchases_0x1ec": r.get("80i"), "numbers_0x32c": r.get("21i")}
    count = out["numbers_0x32c"][-1]
    if not 0 <= count <= 200: raise ValueError(f"{count} garden plants")
    out["garden_plants"] = [r.get("88s") for _ in range(count)]
    out["flag_pairs"] = [r.get("2B") for _ in range(21)]; out["flag_0x381"] = r.get("B")
    count = r.get("i")
    if not 0 <= count <= 100: raise ValueError(f"{count} heads")
    out["heads"] = [r.get("18i") for _ in range(count)]
    out["flags_0x646c"] = r.get("20B"); out["flag_0x380"] = r.get("B"); r.end()
    return out

def users(data):
    r = Reader(data)
    if (v := r.get("I")) != 14: raise ValueError(f"version {v}, expected 14")
    out = []
    for _ in range(r.get("H")): n = r.get("H"); r.get(f"{n}s"); out.append({"name_length": n, "used": r.get("I"), "id": r.get("I")})
    r.end(); return out

if __name__ == "__main__":
    if len(sys.argv) != 2: raise SystemExit(__doc__)
    path = Path(sys.argv[1]); data = path.read_bytes()
    if path.name.lower() == "users.dat": print(*users(data), sep="\n")
    else: print(*player(data).items(), sep="\n")

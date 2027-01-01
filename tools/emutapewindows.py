"""Bench for the two small windows of a played recording and the text of F8 (framework/app/program_tape_dialogs, program_display_info): Windows' parts of a window are stand-ins that note what they are told."""
import struct

BEGINS, COMMAND, CLOSES = 0x110, 0x111, 0x10
CHOSEN, NUMBER = 0x188, 0x199  # questions to a list: which line, and the number kept with it
LIST = 0x91  # the part of the window
SEND, NEW_ROOM, WINDOW_AREA = 0x6D53D4, 0x6D5100, 0x6D5394
PARTS, PLACES = 0x7E2D18, 0x7E4F34  # the maps of the measured parts and of the other windows

class TapeDialogs:
    """Part of the bench Misc."""
    def tape_dialogs(self):
        m, say, call = self.m, self.note, self.windows_call; self.line = m.alloc(4); self.kept = m.alloc(4); self.typed = m.alloc(0x40); self.lays = m.alloc(4)
        call("GetDlgItem", 2, lambda x: (say(f"part {self.seen(x, 'nn')}"), LIST)[-1]); call("GetDC", 1, lambda x: (say(f"canvas {x.arg(0):#x}"), 0x92)[-1]); call("ReleaseDC", 2, lambda x: (say(f"canvas goes {self.seen(x, 'nn')}"), 1)[-1])
        call("SelectObject", 2, lambda x: (say(f"selects {self.seen(x, 'nn')}"), 0x94)[-1]); call("GetTextMetricsA", 2, lambda x: (say(f"letters {x.arg(0):#x}"), x.write(x.arg(1), struct.pack("<14I", *range(3, 17))), 1)[-1])
        call("GetTextExtentPoint32A", 4, lambda x: (say(f"size {self.seen(x, 'ncn')}"), x.put(x.arg(3), 7 * x.arg(2), 12), 1)[-1]); call("MoveWindow", 6, lambda x: (say(f"moves {self.seen(x, 'nnnnnn')}"), 1)[-1])
        def send(x):
            what = x.arg(1); say(f"sends {self.seen(x, 'nnnc' if what == 0x180 else 'nnnn')}")
            return {0x31: 0x93, CHOSEN: x.u32(self.line), NUMBER: x.u32(self.kept), 0x180: 6}.get(what, 0)
        self.sends, self.sent_before = send, None; call("EndDialog", 2, lambda x: (say(f"ends {self.seen(x, 'nn')}"), 1)[-1]); call("SetWindowTextA", 2, lambda x: (say(f"shows {self.seen(x, 'nc')}"), 1)[-1])
        call("GetWindowTextA", 3, lambda x: (say(f"reads {self.seen(x, 'n')} {x.arg(2)}"), x.write(x.arg(1), x.read(self.typed, 0x40)), 5)[-1])
        self.room = m.alloc(0x400); self.room_given = m.alloc(4); others = m.actions[m.stand_ins[m.u32(NEW_ROOM)]]; m.put(NEW_ROOM, self.stub(lambda x: (say(f"room {x.arg(0):#x} {x.arg(1)}"), x.ret(x.u32(self.room_given) & ~1, 8)) if x.u32(self.room_given) else others(x))); call("GlobalFree", 1, lambda x: (say(f"room goes {x.arg(0):#x}"), 0)[-1])
        call("DialogBoxIndirectParamA", 5, lambda x: (say(f"window {self.seen(x, 'nnnnn')} {x.read(x.arg(1), 0x400).hex()}"), 3)[-1])
        # Direct Draw, asked for the card's memory; and what a picture has on the card
        self.draws = m.alloc(4); functions = m.alloc(0x80); m.put(self.draws, functions)
        m.put(functions + 0x5C, self.stub(lambda x: (say(f"memory? {x.arg(0):#x} {x.read(x.arg(1), 16)}"), x.put(x.arg(2), 0x4000000), x.put(x.arg(3), x.u32(self.gives) & 0x3FFFFFF), x.ret(0, 16))))
        m.put(m.u32(self.sounds) + 0x44, self.stub(lambda x: (say(f"how many sounds {x.ecx:#x}"), x.ret(12)))); self.warned = self.card + 0x94; m.put(self.warned + 0x18, 15); self.rooms[self.warned] = m.alloc(0x400); self.textures = [m.alloc(0x48) for _ in range(4)]; self.whole = m.alloc(0x400)
    def makes_window(self):
        """Room for a window's description, empty as Windows gives it, or none."""
        self.pokes[0x731320, 4] = 0x400000; self.pokes[self.host + 0x374, 4] = 0x33; self.pokes[self.room_given, 4] = self.rng.choice((1, self.room, self.room, self.room)); self.bytes_at(self.pokes, self.room, bytes(0x400))
    case_SexyAppBase_ShowMarkerList = case_SexyAppBase_ShowJumpToTime = makes_window
    def answers(self):
        if not self.sent_before:  # another bench has put its own there since: what is not for our list stays with that
            actions, at = self.m.actions, self.m.stand_ins[self.m.u32(SEND)]; self.sent_before = actions[at]; actions[at] = lambda x: x.ret(self.sends(x) & 0xFFFFFFFF, 16) if x.arg(0) == LIST else self.sent_before(x)
        choose, give, pokes, host = self.rng.choice, self.give, self.pokes, self.host; message = choose((BEGINS, BEGINS, COMMAND, COMMAND, COMMAND, CLOSES, 5, 0x200)); now = self.rng.randrange(100)
        give("window", 0x10055); give("message", message); give("what", choose((0, 1, 1, 2, 3, 100)) | choose((0, 0, 1, 2, 2)) << 16); pokes[host + 0x4E4, 4] = now; pokes[host + 0x5E4, 4] = choose((500, 90000, 2000000)); pokes[host + 0x4B4, 4] = choose((10, 20, 7))
        pokes[self.line, 4] = choose((0, 1, 5, 0xFFFFFFFF)); pokes[self.kept, 4] = now + choose((-1, 0, 1, 40)) & 0xFFFFFFFF; self.bytes_at(pokes, self.typed, choose((b"1:20:30", b"15", b"", b"2:05", b"::7", b"words")) + b"\0")
    case_SexyAppBase_MarkerListDialogProc = case_SexyAppBase_JumpToTimeDialogProc = answers
    def case_SexyAppBase_ShowDisplayInfo(self):
        choose, pokes, host = self.rng.choice, self.pokes, self.host; pokes[host + 0x3A0, 4] = self.device; pokes[host + 0x514, 4] = self.sounds; pokes[self.device + 0x5C, 4] = choose((0, self.draws, self.draws))
        self.text(pokes, self.card + 0x78, choose((b"", b"", b"bad"))); self.text(pokes, self.warned, choose((b"", b"a warning")))
        for t in self.textures: pokes[t + 0x38, 4] = self.rng.randrange(3000000); pokes[t + 0x44, 4] = choose((1, 2, 4, 8, 16, 1, 2))
        for p in self.known[:4]: pokes[p + 0x40, 4] = choose((0, *self.textures))
    # other programs' windows, words from another copy, and the measured parts of the program
    def neighbours(self):
        m, say, call = self.m, self.note, self.windows_call; self.standing = m.alloc(4); self.sent = m.alloc(12); self.mark = m.alloc(0x18); self.parts_known = []; self.windows_known = []; self.marked = [m.alloc(0x20) for _ in range(4)]
        for name, at in (("IsIconic", 0), ("IsWindowVisible", 1)): call(name, 1, lambda x, name=name, at=at: (say(f"{name} {x.arg(0):#x}"), x.u32(self.standing) >> at & 1)[-1])
        others = m.actions[m.stand_ins[m.u32(WINDOW_AREA)]]; m.put(WINDOW_AREA, self.stub(lambda x: x.ret(0, 8) if x.u32(self.standing) & 4 else others(x)))
        call("GetCurrentDirectoryW", 2, lambda x: (say(f"folder {x.arg(0)}"), x.write(x.arg(1), x.read(self.typed, 0x40)), 3)[-1]); call("LoadLibraryW", 1, lambda x: (say(f"library {self.seen(x, 'w')}"), 0x44)[-1])
        m.put(m.u32(self.host) + 0x1A4, self.stub(lambda x: (say(f"words {self.told_wide(x, x.arg(0))}"), x.ret(1, 4))))
        for a, t in zip(self.marked, (b"Draw", b"update", b"zebra", b"none")): m.write(a, t + b"\0")
        def known(at, t): m.write(at, bytes(0x2C)); self.parts_known.append(at - 4)
        put = lambda at, v: m.put(at, v)
        spare = self.tree({a: 0 for a in self.marked[:3]}, known, 0x2C, put_key=put, key=0x10, keyed=0x14); m.write(PARTS, m.read(spare, 0x20)); m.put(PARTS, PARTS)
        spare = self.tree({w: 0 for w in (0x10031, 0x10033)}, lambda at, v: self.windows_known.append(at), 0x10, put_key=put, keyed=0x10); m.write(PLACES, m.read(spare, 0x20)); m.put(PLACES, PLACES)
        others_print = m.actions[m.stand_ins[0x6A154C]]
        def prints(x):
            pattern = self.letters(x, x.arg(1)); real = lambda i: struct.unpack("<d", x.read(x.esp + 4 + 4 * i, 8))[0]
            if pattern.startswith(b"Total"): t = b"all %.17g" % real(2)
            elif b"calls" in pattern: say(f"part {self.letters(x, x.arg(2))} {[x.arg(i) for i in (3, 6, 9, 12)]} {[real(i) for i in (4, 7, 10, 13)]} {pattern}"); t = b"a part"
            else: return others_print(x)
            x.write(x.arg(0), t + b"\0"); x.ret(len(t))
        self.quiet(0x6A154C, prints)
    def case_SexyAppBase_EnumWindowsForMove(self):
        rng, pokes = self.rng, self.pokes; self.give("window", rng.choice((0x10031, 0x10033, 0x10040))); self.give("putsBack", rng.randrange(2)); pokes[self.standing, 4] = rng.randrange(8); pokes[0x7E4F54, 4] = rng.choice((0, 1, 1, 1, 1))
        for at in self.windows_known: self.bytes_at(pokes, at, struct.pack("<4i", *(rng.randrange(-50, 900) for _ in range(4))))
    def case_SexyApp_HandleCopyData(self):
        rng, pokes = self.rng, self.pokes; words = "some words of another".encode("utf-16-le"); self.bytes_at(pokes, self.content, words); pokes[self.host + 0x100, 4] = 0xC001
        self.give("message", rng.choice((0x4A, 0x4A, 0x4A, 5))); self.give("where", self.sent); self.give("answer", self.clean); pokes[self.sent, 4] = rng.choice((0xC001, 0xC001, 7)); pokes[self.sent + 4, 4] = rng.choice((0, 5, 8, 14, 16, len(words))); pokes[self.sent + 8, 4] = self.content
    def case_ImageLib_FindJ2KLibrary(self):
        self.pokes[0x731D9C, 4] = self.rng.choice((0, 0, 0, 0x55)); self.bytes_at(self.pokes, self.typed, (self.rng.choice(("C:\\", "C:\\games", "D:\\a folder\\", "")) + "\0").encode("utf-16-le"))
    def measured(self):
        rng, pokes = self.rng, self.pokes; self.give("mark", self.mark); real = lambda at, v: self.bytes_at(pokes, at, struct.pack("<d", v)); now = rng.choice((5000, 1 << 33)); times = (0.0, 0.001, 0.00999, 0.01, 0.5, 700.0, 1e10)
        self.bytes_at(pokes, self.mark, struct.pack("<IIqII", rng.choice(self.marked), 0, now, rng.randrange(2), 0)); real(0x731D60, rng.choice((100.0, 3.5))); pokes[0x731D4D, 1] = rng.randrange(2)
        for at in self.parts_known: self.bytes_at(pokes, at + 8, struct.pack("<qqddii", now - rng.choice((0, 100, 4000)), rng.randrange(9000), rng.choice(times), rng.choice(times), rng.randrange(3), rng.randrange(1, 9)))
    def collected(self):
        """Marks that wait to be looked at; what measuring took so far, and since when."""
        self.measured(); rng, pokes = self.rng, self.pokes; self.waiting = getattr(self, "waiting", None) or self.m.alloc(0x18 * 6); some = rng.randrange(6); pokes[0x7E2D0C, 4] = self.waiting; pokes[0x7E2D10, 4] = self.waiting + 0x18 * 6; pokes[0x731D6C, 4] = some; pokes[0x731D68, 4] = rng.randrange(3)
        for i in range(6): self.bytes_at(pokes, self.waiting + 0x18 * i, struct.pack("<IIqII", rng.choice(self.marked), 0, 6000 + 500 * i, rng.randrange(2), 0))
        self.bytes_at(pokes, 0x731328, struct.pack("<qq", rng.randrange(1 << 20), rng.choice((0, rng.randrange(5000))))); pokes[self.steps, 4] = rng.randrange(1 << 21, 1 << 30); pokes[0x731D58, 4] = rng.choice((3_000_000, 2_800_000_000 & 0x7FFFFFFF)); pokes[0x731D5C, 4] = rng.choice((0, 0, 1)); self.give("startsLater", rng.randrange(2))
    case_Perf_AddRecord = case_Perf_GetResults = case_Perf_IsOn = measured
    def case_PerfTimer_MeasureCPUSpeed(self):
        """Also with the finer clock about to pass 32 bits."""
        rng, pokes = self.rng, self.pokes; pokes[self.gives, 4] = rng.randrange(1 << 20); pokes[self.steps, 4] = rng.randrange(1 << 21, 1 << 31); pokes[self.steps + 4, 4] = rng.choice((5000, (1 << 32) - rng.randrange(80_000), (1 << 32) - rng.randrange(35_795, 45_000))); pokes[self.steps + 8, 4] = rng.randrange(3)
    case_Perf_CollateRecords = case_Perf_Begin = case_Perf_End = collected

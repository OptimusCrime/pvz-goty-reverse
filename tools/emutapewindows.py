"""Bench for the two small windows of a played recording and the text of F8 (framework/app/program_tape_dialogs, program_display_info): Windows' parts of a window are stand-ins that note what they are told."""
import struct

BEGINS, COMMAND, CLOSES = 0x110, 0x111, 0x10
CHOSEN, NUMBER = 0x188, 0x199  # questions to a list: which line, and the number kept with it
LIST = 0x91  # the part of the window
SEND, NEW_ROOM = 0x6D53D4, 0x6D5100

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

"""Files for the bench of sounds (emusound.py): wav, au and others made up in memory, an archive and a disk that hold them, buffers and samples with room, and the memory shared with other programs.
Names are noted as texts and not by where they lie: how many copies of a text are made on the way is left to each program."""
import struct, zlib

FILE_FUNCTIONS = ("DSoundManager_Load", "DSoundManager_CacheAsFile", "DSoundManager_WriteToCache", "DSoundManager_ReadFromCache", "DSoundManager_OpenVorbis", "BassMusicInterface_LoadMusic", "FModMusicInterface_Load")
NAMES = (b"sounds\\tap", b"C:\\games\\sounds\\a longer one", b"\\root", b"/root of another kind", b"ab", b"C:", b"abc", b"x:y", b"music.ogg", b"a longer name of music.WAV", b"loud.Mp3", b"score.mo3", b"a.b\\noending", b"two.ogg.txt", b"wav", b"ends with.")
NEW_BUFFER, NO_LOCK, NO_UNLOCK, NO_FILE, NO_WRITE, NO_SAMPLE, NO_SAMPLE_LOCK, NO_OGG, NOT_CONNECTED, NO_ENTRY, NO_MUSIC, OTHER_SAMPLE, NO_CREATE, NOT_SHARED = (1 << i for i in range(14))
ROOM = 0x800

class Files:
    def __init__(self, s):
        self.s, self.m = s, s.m; m = s.m; quiet, stub, note = s.quiet, s.stub, s.note; b = s.b
        self.trouble, self.length, self.place, self.lacking, self.mode, self.part, self.rate, self.inside = (m.alloc(8) for _ in range(8)); self.content = m.alloc(ROOM); self.entry = m.alloc(ROOM); self.info = m.alloc(0x10); self.format = m.alloc(0x20)
        self.rooms = {a: m.alloc(ROOM) for a in s.buffers}; self.samples = [m.alloc(ROOM) for _ in range(4)]
        def named(a): return m.read(a, 0x200).split(b"\0")[0].decode("latin1")
        def text(a): return named(m.u32(a + 4) if m.u32(a + 0x18) > 15 else a + 4)
        def fails(bit): return bool(m.u32(self.trouble) & bit)
        def on(place, count, act, pops=True): quiet(place, lambda x: x.ret(act(x, [x.arg(i) for i in range(count)]), 4 * count if pops else 0))
        def slot(at, count, act): m.put(at, stub(lambda x: x.ret(act(x, [x.arg(i) for i in range(count)]) & 0xFFFFFFFF, 4 * count)))
        self.text = text
        # the device and its buffers
        table = m.u32(s.device)
        def create(x, a):
            wish = [x.u32(a[1] + 4 * i) for i in range(5)]; note(f"new buffer {[hex(w) for w in wish[:4]]} {x.read(wish[4], 16).hex() if wish[4] else ''}")
            if fails(NEW_BUFFER): return 0x88780064
            x.put(a[2], s.buffers[2]); return 0
        slot(table + 0xC, 4, create); slot(table + 0x18, 3, lambda x, a: note(f"device shared {a[1]:#x} {a[2]}") or (0x88780046 if fails(NOT_SHARED) and a[2] == 2 else 0)); table = m.u32(s.buffers[0])
        def lock(x, a):
            note(f"lock {a[0]:#x} from {a[1]} for {a[2]} {a[5:]}")
            if fails(NO_LOCK): return 0x88780032
            x.put(a[3], self.rooms[a[0]]); x.put(a[4], a[2]); return 0
        def unlock(x, a): note(f"unlock {a[0]:#x} {a[1]:#x} {a[2]} {a[3:]}" if a[1] in self.rooms.values() else f"unlock {a[0]:#x} without room"); return 0x88780032 if fails(NO_UNLOCK) else 0
        def format_of(x, a):
            if a[1]: x.write(a[1], x.read(self.format, min(a[2], 0x12)))
            if a[3]: x.put(a[3], 0x12)
            return 0
        slot(table + 0x2C, 8, lock); slot(table + 0x4C, 5, unlock); slot(table + 0x14, 4, format_of); slot(table + 0x38, 2, lambda x, a: note(f"set format {x.read(a[1], 16).hex()}") or 0)
        # the archive: a file that is made up, or the noted calls of the bench
        table = m.u32(m.u32(s.archive)); old = {at: m.actions[m.u32(table + at)] if m.u32(table + at) in m.actions else m.actions[m.stand_ins[m.u32(table + at)]] for at in (0xC, 0x10, 0x14, 0x28)}
        def either(at, count, act):
            def run(x):
                if x.u32(self.inside): x.ret(act(x, [x.arg(i) for i in range(count)]) & 0xFFFFFFFF, 4 * count)
                else: old[at](x)
            m.put(table + at, stub(run))
        def seek(x, a): note(f"seek {a[1]} {a[2]}"); x.put(self.place, a[1] + (x.u32(self.length) if a[2] == 2 else x.u32(self.place) if a[2] == 1 else 0)); return 0
        def read(x, a):
            at, end = x.u32(self.place), x.u32(self.length); n = max(0, min(a[1] * a[2], end - at)); note(f"read {a[1] * a[2]} at {at}"); n and x.write(a[0], x.read(self.content + at, n)); x.put(self.place, at + n); return n // a[1] if a[1] else 0
        either(0xC, 3, seek); either(0x10, 1, lambda x, a: x.u32(self.place)); either(0x14, 4, read); either(0x28, 1, lambda x, a: int(x.u32(self.place) >= x.u32(self.length)))
        slot(table + 4, 2, lambda x, a: note(f"open {named(a[0])} {named(a[1])}") or (0 if fails(NO_FILE) else s.file)); slot(table + 8, 1, lambda x, a: note(f"close {a[0]:#x}") or x.u32(s.number))
        quiet(0x627E60, lambda x: x.ret(1 if x.u32(self.inside) else x.u32(s.answer) & 1))
        slot(0x6D5080, 0, lambda x, a: 0x1234); slot(0x6D507C, 6, lambda x, a: note(f"shared {a[:5]} {named(a[5])}") or 0x7100); slot(0x6D5078, 5, lambda x, a: note(f"view {a}") or s.archive)
        # the disk
        on(0x6A0FA1, 2, lambda x, a: note(f"disk open {named(a[0])} {named(a[1])}") or (0 if fails(NO_WRITE) else 0x7700), False)
        on(0x6A14CA, 4, lambda x, a: note(f"disk write {x.read(a[0], a[1] * a[2]).hex()} to {a[3]:#x}") or a[2], False); on(0x6A102F, 1, lambda x, a: note(f"disk close {a[0]:#x}") or x.u32(s.number), False)
        on(0x606B90, 1, lambda x, a: note(f"folders {text(a[0])}"), False)
        def full(x, a): word = b"Q:\\all\\" + text(a[1]).encode("latin1"); self.make(x, a[0], word); return a[0]
        on(0x6065E0, 2, full, False)
        def folder(x, a): self.make(x, a[0], b"Q:\\player's own\\"); return a[0]
        on(0x605490, 1, folder, False)
        # finding functions in a library
        def find(x, a):
            name = named(a[1]); note(f"find {a[0]:#x} {name}")
            if name == "DirectSoundCreate": return 0 if fails(NO_CREATE) else self.start
            return 0 if x.u32(self.lacking + 4 * (zlib.crc32(name.encode()) >> 5 & 1)) >> (zlib.crc32(name.encode()) & 31) & 1 else 0x500000 + (zlib.crc32(name.encode()) & 0xFFFF)
        def formatted(x):  # the original's sprintf wants more of the runtime than the emulator starts
            word = named(x.arg(1)); word = word.replace("%s", named(x.arg(2))) if "%s" in word else word.replace("%d", str(x.arg(2))); x.write(x.arg(0), word.encode("latin1") + b"\0"); x.ret(len(word))
        quiet(0x6A154C, formatted)
        def start(x, a): note(f"start sound {a[0]} {a[2]}"); x.put(a[1], s.device); return 0x88780078 if x.u32(s.answer) else 0
        self.start = m.alloc(16); quiet(self.start, lambda x: x.ret(start(x, [x.arg(i) for i in range(3)]), 12))
        slot(0x6D50CC, 1, lambda x, a: note(f"library {named(a[0])}") or (0 if fails(NO_FILE) else 0x7000)); slot(0x6D50C8, 2, find)
        slot(0x6D52A4, 4, lambda x, a: note(f"message {a[0]} {named(a[1])} {named(a[2])} {a[3]}") or 1)
        # samples of FMOD, music of both libraries
        fmod, bass = s.libraries["fmod"], s.libraries["bass"]
        def sample_mode(x, a): kind = x.u32(self.mode); return kind ^ 8 if a[0] & 1 and fails(OTHER_SAMPLE) else kind
        def sample_rate(x, a): note(f"defaults of {a[0]:#x} {a[2:]}"); x.put(a[1], x.u32(self.rate) + (a[0] & 1 and x.u32(self.trouble) >> 20 & 1)); return 1
        def sample_lock(x, a):
            note(f"sample lock {a[0]:#x} {a[1]} {a[2]}")
            if fails(NO_SAMPLE_LOCK) and not (x.u32(self.trouble) >> 21 & 1 and a[0] == 0x9003): return 0xABCD00
            x.put(a[3], self.samples[a[0] & 3]); x.put(a[4], 0); x.put(a[5], a[2]); x.put(a[6], 0); return 0xABCD01
        slot(fmod + 0x18, 4, lambda x, a: note(f"sample {a[0]:#x} {named(a[1])} {a[2:]}") or (0 if fails(NO_SAMPLE) and (s.bit() or not x.u32(self.trouble) >> 21 & 1) else 0x9000 + (len(b.outside) & 1)))
        slot(fmod + 0x1C, 7, lambda x, a: note(f"new sample {a}") or 0x9003); slot(fmod + 0x20, 1, lambda x, a: note(f"free sample {a}") or 1); slot(fmod + 0x24, 7, sample_lock)
        slot(fmod + 0x28, 5, lambda x, a: note(f"sample unlock {a}") or 1); slot(fmod + 0x2C, 3, lambda x, a: note(f"repeat {a}") or 1); slot(fmod + 0x30, 1, lambda x, a: x.u32(s.number) % 40 + (a[0] & 3)); slot(fmod + 0x34, 5, sample_rate); slot(fmod + 0x38, 1, sample_mode)
        slot(fmod + 0x60, 1, lambda x, a: note(f"song {named(a[0])}") or (0 if fails(NO_MUSIC) else 0x9100))
        for at, count in ((8, 1), (0xC, 1), (0x10, 3)): slot(fmod + at, count, lambda x, a, at=at: note(f"fmod {at:#x} {a}") or 1)
        def music(x, a, what): note(f"{what} {a[0]} {named(a[1]) if not a[0] else x.read(a[1], x.u32(self.length)).hex()} {a[2:]}"); return 0 if fails(NO_MUSIC) else 0x9200
        slot(bass + 0x88, 5, lambda x, a: music(x, a, "module")); slot(bass + 0x8C, 6, lambda x, a: music(x, a, "new module")); slot(bass + 0x94, 5, lambda x, a: music(x, a, "stream"))
        def add(x, pieces, result, piece): note(f"piece into {pieces:#x} {x.u32(piece)} {x.read(piece + 8, 0x22).hex()}"); x.put(result, x.u32(pieces), 0); x.write(result + 8, b"\1"); return result
        quiet(0x461C50, lambda x: x.ret(add(x, x.arg(0), x.ebx, x.arg(1)), 8)); quiet(0x6304D0, lambda x: x.ret(add(x, x.ecx, x.arg(0), x.arg(1)), 8))
        # ogg
        on(0x647840, 8, lambda x, a: note(f"ogg {a[0]:#x} {a[2:]}") or (0xFFFFFF7B if fails(NO_OGG) else 0), False); on(0x647E10, 2, lambda x, a: note(f"ogg facts {a[1]:#x}") or self.info, False); on(0x6476E0, 1, lambda x, a: note("ogg end") or 0, False)
        def samples(x, a): note(f"ogg length {a[1]:#x}"); x.set(edx=0); return x.u32(s.number) % 50
        def decode(x, a):
            at, n = x.u32(self.place), x.u32(self.part); note(f"ogg read {a[1]:#x} {a[2]}")
            if at + n > x.u32(self.length): return 0 if s.bit() else 0xFFFFFFFD
            n = min(n, a[2]); x.write(a[1], x.read(self.content + at, n)); x.put(self.place, at + n); return n
        on(0x6478A0, 2, samples, False); on(0x647E80, 4, decode, False)
        # the memory shared with other programs
        shared = lambda act, count: lambda x: x.ret(act(x, [x.arg(i) for i in range(count)]), 4 * count)
        quiet(0x612510, shared(lambda x, a: 0xABCD00 | (not fails(NOT_CONNECTED)), 0)); quiet(0x612940, shared(lambda x, a: note(f"entry {text(a[0])} {text(a[1])} {a[2]}") or (0 if fails(NO_ENTRY) else self.entry), 3))
        quiet(0x612BF0, shared(lambda x, a: note(f"announce {a}"), 1)); quiet(0x612AC0, shared(lambda x, a: note(f"entry written {a}"), 1)); quiet(0x612780, shared(lambda x, a: note(f"entry read {a}"), 1))
        quiet(0x6128B0, shared(lambda x, a: note(f"request {[text(t) for t in a]}"), 3))
        def look(x, a):
            note(f"look for {text(a[0])} {text(a[1])}")
            if fails(NO_ENTRY): return 0xABCD00
            x.put(a[2], self.entry); x.put(a[3], 0x100); return 0xABCD01
        quiet(0x612550, shared(look, 4))
        def move(x, to): p, other, n = x.arg(0), x.arg(1), x.arg(2); at = x.u32(p); x.write(at if to else other, x.read(other if to else at, n)); x.put(p, at + n); x.ret(0)
        quiet(0x612CC0, lambda x: move(x, True)); quiet(0x612D30, lambda x: move(x, False))
        # the loaders for each other
        def loader(at, name, count): quiet(at, lambda x: (lambda bit: (note(f"{name} {x.arg(0)} {[text(x.arg(i)) for i in range(1, count)]}"), x.ret(0xABCD00 | bit, 4 * count)))(s.bit()))
        for at, name in ((0x628740, "wav"), (0x628CB0, "by fmod"), (0x628FB0, "from ogg"), (0x629280, "au"), (0x62A600, "to shared"), (0x62AA20, "from shared")): loader(at, name, 2)
        loader(0x62A190, "keep", 3); quiet(0x62E570, lambda x: (note(f"stream {text(x.arg(0))}"), x.ret(0 if fails(NO_SAMPLE) and s.bit() else 0x9000 + (len(b.outside) & 1), 4)))
        m.put(m.u32(s.manager) + 0x10, stub(lambda x: (note(f"release {x.arg(0)}"), x.ret(0, 4))))
        for word in NAMES:
            a = m.alloc(0x1C); self.make(m, a, word); s.names.append(a); b.fixed |= {a + at for at in range(0, 0x1C, 4)}
        b.fixed |= {t + at for t in (fmod, bass) for at in range(0, 0x100, 4) if at != 8}
        # what is made for the texts on the way is not noted
        for at in (0x69FD92, 0x68EAD7, 0x69FD0A, 0x6A00DB):
            act = m.actions[m.stand_ins[at]]; new = at in (0x69FD92, 0x68EAD7); quiet(at, lambda x, act=act, new=new: act(x) if not x.u32(self.inside) else x.ret(x.alloc(max(x.arg(0), 1)) if new else 0))
    def make(self, x, at, word):
        if len(word) > 15: room = x.alloc(len(word) + 1); x.write(room, word + b"\0"); x.put(at + 4, room)
        else: x.write(at + 4, word + b"\0")
        x.put(at + 0x14, len(word), len(word) | 15)
    def wav(self, rng, now):
        chunk = lambda tag, data, length=None: tag + struct.pack("<I", len(data) if length is None else length) + data; samples = rng.randbytes(rng.randrange(60)); some = rng.random
        out = [chunk(b"fmt ", struct.pack("<HHIIHH", 1 if some() < .9 else 85, rng.choice((1, 2)), rng.choice((8000, 22050, 44100)), rng.randrange(1 << 18), rng.randrange(9), rng.choice((8, 16))))] if some() < .9 else []
        if some() < .5: name = rng.choice((b"short", b"a name with some letters.ogg", b"n" * 300)); out.append(chunk(b"dep ", struct.pack("<H", len(name)) + name + struct.pack("<II", now + (some() < .15), 7 + (some() < .15))))
        if some() < .4: out.append(chunk(b"xor ", rng.randbytes(1)))
        if some() < .3: out.insert(rng.randrange(len(out) + 1), chunk(rng.choice((b"LIST", b"fact")), rng.randbytes(rng.randrange(20))))
        if some() < .9: out.append(chunk(b"data", samples, len(samples) + (3 if some() < .15 else 0)))
        if some() < .1: out.append(b"dat")
        return (b"RIFF" if some() < .95 else b"RIFX") + struct.pack("<I", 0x24) + (b"WAVE" if some() < .95 else b"AVI ") + b"".join(out)
    def au(self, rng):
        length = rng.randrange(60); gap = rng.randrange(8); some = rng.random
        return (b".snd" if some() < .93 else b".sn2") + struct.pack(">IIIII", 24 + gap, length + (some() < .15), rng.choice((1, 1, 1, 2, 2, 3, 0)), rng.choice((8000, 22050)), rng.choice((1, 2))) + rng.randbytes(gap) + bytes(rng.choice((rng.randrange(256), rng.randrange(256), 0, 0x80)) for _ in range(length))
    def case(self, pokes, rng, name, give):
        s = self.s; some = rng.random; files = name.startswith(FILE_FUNCTIONS); blocks = [(self.content, ROOM), (self.entry, ROOM), *((a, ROOM) for a in (*self.rooms.values(), *self.samples))]
        for k in [k for k in pokes if any(a <= k[0] < a + n for a, n in blocks) or k[0] in range(self.trouble, self.content)]: del pokes[k]
        def put(at, data): pokes[at, len(data)] = int.from_bytes(data, "little")
        pokes[self.inside, 4] = int(files); pokes[self.trouble, 4] = rng.choice((0, 0, 0, 1 << rng.randrange(14), 1 << rng.randrange(14), rng.getrandbits(14))) | rng.choice((0, 0, 0, 1, 2)) << 20; pokes[self.place, 4] = 0
        if name.endswith("LoadStream") and some() < .5: pokes[self.trouble, 4] = NO_SAMPLE | 2 << 20 | rng.choice((0, 0, 0, NO_WRITE, NO_SAMPLE_LOCK))  # the player's own is not there, the other is
        pokes[self.mode, 4] = rng.choice((0, 8, 0x20, 0x28)); pokes[self.rate, 4] = rng.choice((8000, 22050, 44100)); pokes[self.part, 4] = rng.choice((1, 7, 16, 200)); lack = [rng.choice(("BASS_SetConfig", "BASS_SetConfig", "BASS_SetVolume", "BASS_SetGlobalVolumes", "BASS_Init", "BASS_MusicLoad", "_FSOUND_Init@12")) for _ in range(rng.randrange(5))]; mask = 0
        for word in lack: code = zlib.crc32(word.encode()); mask |= 1 << (code & 31) + 32 * (code >> 5 & 1)
        pokes[self.lacking, 4], pokes[self.lacking + 4, 4] = mask & 0xFFFFFFFF, mask >> 32
        put(self.format, struct.pack("<HHIIHHH", 1, rng.choice((1, 2)), rng.choice((8000, 22050, 44100)), 1, 2, rng.choice((8, 16)), 0)); put(self.info, struct.pack("<iii", 0, rng.choice((1, 2)), rng.choice((22050, 44100))))
        pokes[0x731D7C, 4] = rng.choice((0, 0x7100)); give("window", rng.choice((0, 0x777777, 0x777777, 0x777777))); give("function", rng.choice((0, 0x500000)))
        for a in (*self.rooms.values(), *self.samples): put(a, rng.randbytes(64))
        if not files: return
        if some() < .7: pokes[s.answer, 4] = 0
        data = self.wav(rng, pokes[s.number, 4]) if name.endswith("Wav") else self.au(rng) if name.endswith("Au") else rng.randbytes(rng.choice((0, 40, 200))); pokes[self.length, 4] = len(data); data and put(self.content, data)
        size = rng.randrange(60); put(self.entry, struct.pack("<IHIHHI", size, rng.choice((1, 2)), 22050, rng.choice((8, 16)), 2, 44100) + rng.randbytes(size))
        sound = rng.choice((0, 3, 255, rng.randrange(256))); checks_it = name.endswith(("LoadSound", "CacheAsFile", "WriteToCache"))
        if not checks_it or some() < .85: give("sound", sound)
        for i in range(256) if checks_it else (sound,): pokes[s.manager + 4 + 4 * i, 4] = s.buffers[1]; pokes[s.manager + 0x2008 + 4 * i, 4] = size
        if name.startswith("BassMusic"): pokes[s.player + 0x28, 4] = rng.randrange(1 << 16)
        pokes[s.libraries["fmod"] + 4, 4] = pokes[s.libraries["bass"] + 4, 4] = 0x7000

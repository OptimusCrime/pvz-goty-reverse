# File formats

## main.pak
Every byte is XORed with 0xF7. After that, little-endian:

| Field | Size | Meaning |
|---|---|---|
| magic | 4 | 0xBAC04AC0 |
| version | 4 | 0 |
| entries | varies | flag byte (0: entry follows, 0x80: end), name length (1), name, file size (4), Windows file time (8) |
| contents | rest | the files one after another, in index order, not compressed |

Checked on the whole file: 3,198 entries, and index plus contents is exactly the file's 45,453,180 bytes. Tool: `tools/pak.py`.
That the 8 bytes are a Windows file time is an assumption from their size and position.

## Compiled files (`compiled\...`)
0xDEADFED4 (4), inflated size (4), then a zlib stream. All 251 files inflate to exactly the stated size.
The inflated data begins with a 4-byte number that is the same for every file of one kind: a checksum (CRC-32) over the
definition's structure, sizes, types, offsets and names of choices (0x448a40). A file with another number is refused. 0xB393B4C0 animations (144 files), 0x411F994D particles (106), 0xAB8B62B3 the trail (1).
All three come out when the original's function is run on its own tables (`tools/animation_rules.py`). The game reads only the compiled files; if one is missing it says so and ends (0x448da0).

### Animations
After that number, little-endian. "Pointer" fields are left-overs of the program that wrote the file and have no meaning.

| Part | Contents |
|---|---|
| header | pointer (4), track count (4), frames per second (float), pointer or zero (4), track record size, 12 (4) |
| per track | name pointer (4), frames pointer (4), frame count (4) |
| then per track | name; frame record size, 0x2C (4); all frame records; then for each frame its image, font and text names |

A frame record is eight floats (x, y, x skew, y skew, x scale, y scale, frame flag, alpha) and three pointers. -10000 means
"not given". A name is its length (4) and the bytes. The meanings follow the tag names of the readable files (`x y kx ky sx sy f a i font text`).

Checked with `tools/reanim.py check` against the readable files in the same archive: every file decodes without a byte left
over, and of 4,382,191 values three differ, in two files, and only in white space or in escaped characters.

### Definition tables
The program describes these formats itself. Each kind of record has a table of fields (name, offset in memory, type code) that
drives the reading of the compiled file; the readable XML is not read by this build. `tools/definitions.py` extracts them to `re/definitions.csv`.

Type codes seen: 1 whole number, 2 float, 3 text, 4 one of a list of names, 6 a list of records, 7 a value that changes over
time (8 bytes in the record), 8 a set of flags, 9 image, 10 font. Those of 1 to 3, 9 and 10 follow from the animation files; the others
are inferred from their descriptions and use.

### Particles and trails
The field tables give the layout. After the 4-byte kind number comes the outer record, then its fields in table order; only
these have data of their own after the record: text, image and font (length and bytes), lists (record size, all records, then
each record's own fields) and values over time (key count, then 20-byte keys: time, low, high, two whole numbers for the
kinds of curve). `tools/compiled.py check` decodes all 107 files to the last byte. Texts, flags, choices, whole numbers,
list lengths and 967 plain values agree with the readable files; two image names differ in upper and lower case.
The 1,162 values written with several keys, ranges or curves agree as well.

Written form of a value over time: keys separated by spaces, each `value` or `[low high]`, optionally `,time` in percent.
Times not given are spread evenly between their neighbours. A curve name may stand between two keys. Numbers of the curves
in the compiled files: Constant 0, Linear 1 (the default), EaseIn 2, EaseOut 3, EaseInOutWeak 5, FastInOutWeak 7, Bounce 9.
One file has `[.3.8]`, clearly meant as two numbers; the original read it as .3 alone.

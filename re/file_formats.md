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

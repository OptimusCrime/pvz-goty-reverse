# Framework: archive reader, buffer, start-up and error report

Read from the code. Lines marked * were run in the emulator (`tools/base_rules.py`) on an archive made in Python and compared with plain Python; Windows' file functions were stand-ins.
Not looked at, on purpose: registration codes and signatures (0x638150 to 0x6395c0, 0x639b30, 0x63a550 to 0x63a700), beta login, the PopCapDRM client. Format of the archive: `tools/pak.py`.

## Archive reader (PakInterface, vtable 0x703744)
Object: list of mapped archives 0x04, map of files by upper-case name 0x20. Made by 0x63f900, freed by 0x63f9a0; 0x63f870 puts its address into shared memory named after the process.
Entry of a file: archive 0x00, name 0x04, time 0x20, start 0x28, size 0x2c. An open file: entry 0x00 (0 = ordinary file), place 0x04, C file 0x08.

- **Adding (0x63fa40):** the file is mapped into memory whole; if it cannot be opened, a resource of kind `PAK` in the program is taken. The first number must be bac04ac0, the version 0 *(others refused)*. Sizes are added up to get the starts.
- *Of two archives the later one wins for a name in both.* The archive also enters itself, *but its start is moved behind the header like all others*: opened by its own name later it would be read past its end. Only while adding is it right.
- **Opening (0x6404e0):** modes `r`, `rb`, `rt`: *archive first, then the disk.* Any other mode goes to the disk at once.
- **Names (0x640340):** *capitals; `/` becomes `\`; several in a row become one; the program's folder in front is cut off.*
  - *Slip: `..` does not take away the first folder of a name wholly: `one\..\two` becomes `OTWO`. Deeper down it is right.* *A single `.` stays, so `.\one` is not found in the archive.*
- **Reading (0x640840):** each byte xor f7; *never past the end; result = whole elements read, the place moves by all bytes.* `rt` changes nothing here; only the two readers of letters and lines drop 0d.
- **Seeking (0x640720):** *always kept between 0 and the size, always success. From the end the distance counts backwards: 3 gives size - 3, where C's own function wants -3.* So the same call means different things for a file in the archive and one on the disk.
- **Lines (0x640a10):** *up to and with 0a, every 0d dropped, also in the middle.* *Slip: room n takes n letters and then the closing 0, one byte more than C's function.*
- **Letters (0x640930, 0x6409b0):** *putting one back only goes back a place; the letter given is ignored, and a 0d dropped before is not counted.* End: 0x640af0; place: 0x640810; closing: 0x6406e0.
- **Searching (0x640f00, 0x641080, 0x641100, compare 0x640b30):** in the archive only patterns with a star, split at the first one; what follows it must be the end of the name, `.*` or nothing fits all. *Names come in order, without folder; after the last of the archive the search goes on on the disk.*
  - *A star also covers folders: `dir\*.txt` finds `dir\sub\d.txt` as `d.txt`.* The mark for a folder is therefore never set in the tried cases.

**Who uses it:** the interface's address is only touched by five small functions (0x4603a0 to 0x460510) and the music loader 0x4605a0. Both places that seek from the end do so with distance 0, and nobody was found that reads letters or lines or searches. So the slips above should not show in the game.

## Buffer (0x63c200)
Bytes 0x04, bits used 0x1c, place for reading 0x20 and writing 0x24, both in bits. *40 mixes of 245 values agree.*
Used by: saved levels and players (32-bit numbers and bytes only), the recording of a session ("demo": bits, texts, truth values), the list of advertisements (lines), property files (UTF-8), crash report. Nobody was found for 16 bits by themselves (0x63c6d0, 0x63cbd0), only inside texts.

| Value | Write, read | Form |
|---|---|---|
| byte, truth value | 0x63c480, 0x63c900; 0x63c6b0, 0x63cbb0 | 8 bits from any bit on, lowest first |
| n bits | 0x63c5b0, 0x63ca80 | lowest first; reading can spread the sign |
| 16, 32 bits | 0x63c6d0, 0x63cbd0; 0x63c700, 0x63cc10 | lowest byte first |
| text | 0x63c750, 0x63cc70 | length in 16 bits, then the letters; from 32,768 letters on it reads back empty (read) |
| line | 0x63c7b0, 0x63cd30 | *0d 0a at the end; reading drops every 0d and also stops at a 0* |
| bytes | 0x63c840, 0x63cdf0 | one by one |

- *Behind the end every read gives 0 and the place stays.* 0x63cea0 end, 0x63ce80 length, 0x63ce30 start of the bytes, 0x63c3e0 back to the front.
- *New contents (0x63c880) leave the reading place where it was;* only 0x63c400 empties it and sets all to 0.
- **UTF-8 (0x63c2a0, one letter 0x63bf50):** *a mark in front is dropped. The first faulty letter ends the text without a word: too long forms, halves of pairs, fffe, ffff, a lone second byte.* *Letters above ffff lose their upper bits (1f600 becomes f600).*

## Start-up and end
| Function | What |
|---|---|
| 0x63b640 | reads `properties\partner.xml` (may be missing; its signature is checked unless the program runs as a screen saver). `NoReg` sets 0x854 and 0x855; `ProdName` the product's name 0x44; `DefaultWindowed` 0x367; `Title` with the version 0x3cc the window's title 0x60. Then the list of advertisements and the beta login's object (0x744) |
| 0x63ba60 | three texts for errors from the properties, the address of the maker, version and date into the debug output, then the start of the base class (0x5df250). Counts the start in 0x85c; as a screen saver 0x7dc is set |
| 0x63af40, 0x63b360 | additions to the crash report: times played (0x858), build number (0x7e0), date (0x7e4), partner number (0x780) if there is one; for the web the same and the user's name (0x800) instead of the times |
| 0x63be30 | message from another copy of the program (Windows' WM_COPYDATA) with our number (0x100): its text goes to slot 105 |
| 0x6396f0 | fills a page's template line by line with values, into `temp\tpl` and a random number, after deleting older ones there, and opens it |
| 0x63aa80, 0x63aaf0 | advertisement: every second time, not as a screen saver; with 0x854 only if one is ready. The other opens the one fetched and ends the program |
| 0x63b5f0 | only with 0x11c: asks for the beta login and ends the program if it fails |

## Unknown
The MD5 sum (0x645070 to 0x6452d0) only serves the beta login and the signatures.

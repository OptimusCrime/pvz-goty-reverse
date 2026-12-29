# Saved levels (`game<n>_<n>.dat`)

Read from the code and checked in the emulator (`tools/check_saved_level.py`): the original saved a running level, `tools/savedlevel.py` read
every byte, the original loaded it into a fresh level, and both then played on alike for 1,500 updates. No real file has been read yet. Loading and saving share one function (0x48ffd0), so the order is
the same both ways. The two numbers in the name come from the user record (0x94c, field 0x20) and the game mode (application, 0x918).

A **block** is a 4-byte length followed by that many bytes (0x48f9b0).

1. Block, 12 bytes: 0xFEEDDEAD, version 2, and the value at 0x7327d0. A file whose third value differs is refused.
   It is the CRC-32 (0x637a60) of the compile date and time in the program, set at start-up (0x6d34c0), so every build has its own.
2. Block, 0x565c bytes: the board from offset 0x17c to its end (0x17c + 0x565c = 0x57d8, exactly the board's size).
3. The six board pools in the order zombies, plants, projectiles, coins, lawnmowers, grid items. Each: free-list head (4), used
   slots (4), live records (4), then one block with the used records.
4. Six pools of the effect system (application, 0x940), the same way.
5. Links of the live effect records, as numbers instead of pointers:
   - particle system: type; number of emitters and one 4-byte block per emitter id; then per emitter its index, picture number,
     number of particles and one 4-byte block per particle id
   - animation: type; block with its tracks (0x60 bytes each, the number comes from the animation); a picture number per track
   - trail: type
6. Blocks for the board's parts at 0x150 (0x4c), 0x154 (0x2c), 0x158 (0x31c), 0x15c (0x350), 0x178 (0xbc), and the application's part at 0x95c (0x4c).
7. 0xFEEDDEAD again. If it is missing the load fails.

## Damaged files
Run with `tools/ways_saved.py` (lines marked *).
- *Refused: a file that ends too early, wherever (161 places tried); another mark, version or build; any block of a wrong length; more records than the file has; an unknown animation or one with another number of tracks; a missing end mark. Bytes after the end do no harm.*
- *A kind of particle system or trail that is out of range leaves the pointer as it was in the copied record; where the data end the first kind is put in and the file counts as damaged (0x48faf0, 0x48fb90; `tools/ways_loading.py`).*
- *Refused in the adventure when its level (board 0x5568) is not the player's present one (0x4905d0); other modes do not look.*
- *Not checked: the free place and number alive of a pool, picture numbers (a wrong one is read from beyond the table 0x725990). The number of records is not compared with the pool's room: a refusal clears as many as the file asked for, and below 0 that stops the program.*
- *A refused file is deleted without a message and the level begins anew (0x454400, 0x4541d0). A good one stays on the disk and the dialog to go on or start again appears.*

Where the files lie when Steam's cloud is used (`userdata_backup/`): [user_file.md](user_file.md).

The pools' id counters (header 0x14) are not stored, so records made after a load get other ids than they would have had.

The records are copies of memory, pointers included, so after a load 0x4902d0 repairs them. The format therefore depends on
this exact build: any change of a record's layout makes older files unreadable.

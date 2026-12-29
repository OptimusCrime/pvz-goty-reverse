# Saved levels (`game<n>_<n>.dat`)

Read from the code; not yet checked against a real file. Loading and saving share one function (0x48ffd0), so the order is
the same both ways. The two numbers in the name come from the user record (0x94c, field 0x20) and the game mode (application, 0x918).

A **block** is a 4-byte length followed by that many bytes (0x48f9b0).

1. Block, 12 bytes: 0xFEEDDEAD, version 2, and the value at 0x7327d0. A file whose third value differs is refused.
   It is the CRC-32 (0x637a60) of the compile date and time in the program, set at start-up (0x6d34c0), so every build has its own.
2. Block, 0x565c bytes: the board from offset 0x17c to its end (0x17c + 0x565c = 0x57d8, exactly the board's size).
3. The six board pools in the order zombies, plants, projectiles, coins, lawnmowers, grid items. Each: free-list head (4), used
   slots (4), live records (4), then one block with the used records.
4. Six pools of the effect system (application, 0x940), the same way.
5. For the live effect records, their links to definitions, stored as numbers rather than pointers.
6. Blocks for the board's parts at 0x150 (0x4c), 0x154 (0x2c), 0x158 (0x31c), 0x15c (0x350), 0x178 (0xbc), and the application's part at 0x95c (0x4c).
7. 0xFEEDDEAD again. If it is missing the load fails.

The records are copies of memory, pointers included, so after a load 0x4902d0 repairs them. The format therefore depends on
this exact build: any change of a record's layout makes older files unreadable.

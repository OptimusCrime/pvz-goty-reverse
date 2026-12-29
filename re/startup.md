# Start-up

Read from the image; not yet observed in the running game.

`WinMain` (0x4534f0):
1. Starts the Steam API. On failure it shows a message, and then still goes on. On success it registers a callback with the Steam client.
2. Sets several global tables and function pointers (0x723acc, 0x7254d0, 0x725970 to 0x725978, 0x731c88).
3. Allocates 0xa18 bytes and constructs the application object. The global pointer to it is **0x731c50**.
4. Looks for `properties\resources.xml` in the current folder, then in the parent, and changes to the folder where it was found.
5. Calls three virtual functions of the object in order: byte offsets 0xc4, 0xc0, 0xa8. By position these look like folder change, initialise and run (inferred). Then deletes it.

Application object, known fields (byte offsets): 0x00 and 0x04 vtables; 0xc0 width (800); 0xc4 height (600);
0xc8 32, probably bits per pixel; 0xd0 and 0xd8 two doubles, 0.85 and about 0.5525, probably the default volumes; 0x994 a cursor.

## Software triangle drawing

`RegisterTriangleDrawers` (0x51ee30) registers 64 functions: four pixel formats (8888, 888, 565, 555) times sixteen
combinations of four yes/no options. The options' meaning is not established. Two functions serve both 8888 and 888.
These are the large functions without strings. They only matter when drawing without 3D hardware, so they have low priority.

# Start-up

Read from the image; text between * was run in the emulator (`tools/ways_loading.py`). Not yet observed in the running game.

`WinMain` (0x4534f0):
1. *Starts the Steam API. On failure it shows a message, and then still goes on. On success it sets 0x731c85 and registers a callback with the Steam client.*
2. Sets several global tables and function pointers (0x723acc, 0x7254d0, 0x725970 to 0x725978, 0x731c88).
3. Allocates 0xa18 bytes and constructs the application object. The global pointer to it is **0x731c50**.
4. *Looks for `properties\resources.xml` in the current folder, then in the parent, and keeps the folder as text at 0x98: `..` only if the parent alone has the file, else `.`, also when neither has it.* The folder is not changed here.
5. *Calls three virtual functions of the object, then deletes it:*
   - byte offset 0xc4, `GameApp_Init` (0x456950): prepares resources and creates the title screen;
   - 0xc0, `GameApp_Start` (0x457380): runs the framework's loop (0x5dd5a0), unless the flag at 0x56d is set;
   - 0xa8, `GameApp_Shutdown` (0x453e80): *while the loading thread still runs (0x56a not set) it only sets 0x56d (stop); otherwise closes
     dialogs 0 to 58 and takes down the board and the other parts. It does nothing when already shutting down (0x365)* (order: [app_life.md](app_life.md)).

Application object, known fields (byte offsets): 0x00 and 0x04 vtables; 0xc0 width (800); 0xc4 height (600);
0xc8 32, probably bits per pixel; 0xd0 and 0xd8 two doubles, 0.85 and about 0.5525, probably the default volumes; 0x994 a cursor.

## Software triangle drawing

`RegisterTriangleDrawers` (0x51ee30) registers 64 functions: four pixel formats (8888, 888, 565, 555) times sixteen
combinations of four yes/no options. The options: 8 picture has alpha, 4 corner colours, 2 whole colour, 1 smoothing (table: [drawing.md](drawing.md)). Two functions serve both 8888 and 888.
These are the large functions without strings. They only matter when drawing without 3D hardware, so they have low priority.

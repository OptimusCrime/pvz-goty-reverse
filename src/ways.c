/* Called by the emulator (unicorn) at the start of every block: marks in a table with one byte per address of the
   original how blocks were left and which were entered. Built and loaded by tools/coverage.py, only when asked for. */
#define BASE 0x400000u
#define SIZE 0x400000u
enum { WENT_ON = 1, JUMPED = 2, ENTERED = 4 };
struct ways { unsigned last; unsigned char at[SIZE]; }; /* last: address after the block before */

__declspec(dllexport) void block(void *uc, unsigned long long address, unsigned size, struct ways *w)
{
    unsigned a = (unsigned)address, last = w->last - BASE;
    (void)uc;
    if (last < SIZE) w->at[last] |= a == w->last ? WENT_ON : JUMPED;
    if (a - BASE < SIZE) w->at[a - BASE] |= ENTERED;
    w->last = a + size;
}

// Sorting of the rows in which the board draws what is on it (the rest: game/drawing/draw_level.cpp).
#include "game_memory.h"
#include "game_sort.h"

namespace pvzre::containers {
struct DrawRow { int kind, order; void* what; };
using RowRange = SortRange<DrawRow>;
using DrawnBefore = Before<DrawRow>;

RowRange* Rows_Part(RowRange* result, DrawRow* first, DrawRow* last, DrawnBefore before) { *result = PartRecords(first, last, before); return result; }
REPLACE(0x4225D0, 0, Rows_Part, s0, s1, s2, s3)
void Rows_ChooseMiddle(DrawRow* first, DrawRow* middle, DrawRow* last, DrawnBefore before) { ChooseMiddle(first, middle, last, before); }
REPLACE_VOID(0x4228B0, 0, Rows_ChooseMiddle, eax, s0, s1, s2)
void Rows_SortThree(DrawRow* first, DrawRow* middle, DrawRow* last, DrawnBefore before) { SortThree(first, middle, last, before); }
REPLACE_VOID(0x422B50, 0, Rows_SortThree, edi, esi, eax, s0)
void Rows_MakeHeap(DrawRow* first, DrawRow* last, DrawnBefore before) { MakeHeap(first, last, before); }
REPLACE_VOID(0x422960, 0, Rows_MakeHeap, ecx, eax, s0)
void Rows_SortHeap(DrawRow* first, DrawRow* last, DrawnBefore before) { SortHeap(first, last, before); }
REPLACE_VOID(0x4229D0, 0, Rows_SortHeap, eax, ecx, s0)
void Rows_FillHole(DrawRow* heap, int hole, int count, DrawRow value, DrawnBefore before) { FillHole(heap, hole, count, value, before); }
REPLACE_VOID(0x422BF0, 0, Rows_FillHole, ebx, eax, s0, s1, s2, s3, s4)
void Rows_RaiseInHeap(DrawRow* heap, int hole, int top, DrawRow value, DrawnBefore before) { RaiseInHeap(heap, hole, top, value, before); }
REPLACE_VOID(0x422CA0, 0, Rows_RaiseInHeap, s0, eax, s1, s2, s3, s4, s5)
}  // namespace pvzre::containers

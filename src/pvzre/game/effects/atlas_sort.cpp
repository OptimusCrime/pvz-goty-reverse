// Putting the pictures of an atlas in order, tall ones first (re/data_details.md). The order of pictures that count as equal follows from the steps,
// so these are the original's: parts around a middle one, a heap when that goes on too long, inserting for up to 32.
#include "game/effects/atlas_shared.h"

namespace pvzre {
struct AtlasMiddle { AtlasEntry* first; AtlasEntry* end; };  // those as good as the one in the middle
void Atlas_SortSwap(AtlasEntry* a, AtlasEntry* b);

namespace {
constexpr int kFewEnoughToInsert = 32, kManyForMedian = 40;
int Between(const AtlasEntry* first, const AtlasEntry* end) { return static_cast<int>(end - first); }
void SwapIfBefore(AtlasEntry* a, AtlasEntry* b, AtlasOrder before) { if (before(b, a)) Atlas_SortSwap(b, a); }
void SortThree(AtlasEntry* a, AtlasEntry* b, AtlasEntry* c, AtlasOrder before) {
    SwapIfBefore(a, b, before);
    SwapIfBefore(b, c, before);
    SwapIfBefore(a, b, before);
}
bool Equal(const AtlasEntry* a, const AtlasEntry* b, AtlasOrder before) { return !before(a, b) && !before(b, a); }
}  // namespace

bool Atlas_Compare(const AtlasEntry* a, const AtlasEntry* b) {
    if (a->height != b->height) return a->height > b->height;
    if (a->width != b->width) return a->width > b->width;
    return b < a;
}
REPLACE(0x4782A0, 0, Atlas_Compare, s0, s1)

void Atlas_SortSwap(AtlasEntry* a, AtlasEntry* b) {
    if (a == b) return;
    const AtlasEntry kept = *a;
    *a = *b;
    *b = kept;
}
REPLACE_VOID(0x4791F0, 0, Atlas_SortSwap, ecx, eax)

// Moves some entries to the back, the last one first. Returns where they start then.
AtlasEntry* Atlas_SortMoveBack(AtlasEntry* first, AtlasEntry* end, AtlasEntry* newEnd) {
    AtlasEntry* const start = newEnd - Between(first, end);
    while (end != first) *--newEnd = *--end;
    return start;
}
REPLACE(0x4793C0, 0, Atlas_SortMoveBack, esi, ecx, eax)

// Lets an entry rise from a place of the heap, not above top.
void Atlas_SortSiftUp(int place, AtlasEntry* heap, int top, int x, int y, int width, int height, MemoryPicture* picture, AtlasOrder before) {
    const AtlasEntry entry{x, y, width, height, picture};
    while (top < place) {
        const int parent = (place - 1) / 2;
        if (!before(&heap[parent], &entry)) break;
        heap[place] = heap[parent];
        place = parent;
    }
    heap[place] = entry;
}
REPLACE_VOID(0x479320, 0, Atlas_SortSiftUp, eax, s0, s1, s2, s3, s4, s5, s6, s7)

// Fills a hole in the heap from below and puts an entry in where the hole ends.
void Atlas_SortSiftDown(int hole, AtlasEntry* heap, int count, int x, int y, int width, int height, MemoryPicture* picture, AtlasOrder before) {
    const int top = hole;
    int child = 2 * hole + 2;
    for (; child < count; child = 2 * child + 2) {
        if (before(&heap[child], &heap[child - 1])) --child;
        heap[hole] = heap[child];
        hole = child;
    }
    if (child == count) {  // only one below it
        heap[hole] = heap[count - 1];
        hole = count - 1;
    }
    Atlas_SortSiftUp(hole, heap, top, x, y, width, height, picture, before);
}
REPLACE_VOID(0x479250, 0, Atlas_SortSiftDown, eax, ebx, s0, s1, s2, s3, s4, s5, s6)

// The first of the heap goes to its end, and what lay there into the heap.
void Atlas_SortPopHeap(AtlasEntry* first, AtlasEntry* end, AtlasEntry* result, int x, int y, int width, int height, MemoryPicture* picture, AtlasOrder before) {
    *result = *first;
    Atlas_SortSiftDown(0, first, Between(first, end), x, y, width, height, picture, before);
}
REPLACE_VOID(0x479420, 0, Atlas_SortPopHeap, edx, ecx, eax, s0, s1, s2, s3, s4, s5)

void Atlas_SortMakeHeap(AtlasEntry* first, AtlasEntry* end, AtlasOrder before) {
    const int count = Between(first, end);
    for (int i = count / 2; i-- > 0;) Atlas_SortSiftDown(i, first, count, first[i].x, first[i].y, first[i].width, first[i].height, first[i].picture, before);
}
REPLACE_VOID(0x478FC0, 0, Atlas_SortMakeHeap, ecx, eax, s0)

void Atlas_SortHeap(AtlasEntry* first, AtlasEntry* end, AtlasOrder before) {
    for (; Between(first, end) > 1; --end) {
        const AtlasEntry last = end[-1];
        Atlas_SortPopHeap(first, end - 1, end - 1, last.x, last.y, last.width, last.height, last.picture, before);
    }
}
REPLACE_VOID(0x479030, 0, Atlas_SortHeap, ebx, eax, s0)

void Atlas_SortInsertion(AtlasEntry* first, AtlasEntry* end, AtlasOrder before) {
    for (AtlasEntry* next = first + 1; next != end; ++next) {
        const AtlasEntry entry = *next;
        AtlasEntry* place = next;
        if (before(&entry, first)) {
            Atlas_SortMoveBack(first, next, next + 1);
            place = first;
        } else {
            for (; before(&entry, place - 1); --place) *place = place[-1];
        }
        *place = entry;
    }
}
REPLACE_VOID(0x4790C0, 0, Atlas_SortInsertion, eax, s0, s1)

// The middle one of three, or of three threes, goes into the middle.
void Atlas_SortMedian(AtlasEntry* first, AtlasEntry* middle, AtlasEntry* last, AtlasOrder before) {
    const int count = Between(first, last);
    if (count > kManyForMedian) {
        const int step = (count + 1) / 8;
        SortThree(first, first + step, first + 2 * step, before);
        SortThree(middle - step, middle, middle + step, before);
        SortThree(last - 2 * step, last - step, last, before);
        SortThree(first + step, middle, last - step, before);
    } else SortThree(first, middle, last, before);
}
REPLACE_VOID(0x478DF0, 0, Atlas_SortMedian, eax, ebx, s0, edi)

// Those before the middle one to the front, those after it to the back.
AtlasMiddle* Atlas_SortPartition(AtlasMiddle* result, AtlasEntry* first, AtlasEntry* end, AtlasOrder before) {
    AtlasEntry* from = first + Between(first, end) / 2;
    Atlas_SortMedian(first, from, end - 1, before);
    AtlasEntry* to = from + 1;
    while (first < from && Equal(from - 1, from, before)) --from;
    while (to < end && Equal(to, from, before)) ++to;
    AtlasEntry* right = to;
    AtlasEntry* left = from;
    for (;;) {
        for (; right < end; ++right) {
            if (before(from, right)) continue;
            if (before(right, from)) break;
            if (to != right) Atlas_SortSwap(to, right);
            ++to;
        }
        for (; first < left; --left) {
            if (before(left - 1, from)) continue;
            if (before(from, left - 1)) break;
            --from;
            if (from != left - 1) Atlas_SortSwap(from, left - 1);
        }
        if (left == first && right == end) break;
        if (left == first) {  // the middle moves back by one
            if (to != right) Atlas_SortSwap(from, to);
            ++to;
            Atlas_SortSwap(from++, right++);
        } else if (right == end) {
            if (--left != --from) Atlas_SortSwap(left, from);
            Atlas_SortSwap(from, --to);
        } else Atlas_SortSwap(right++, --left);
    }
    *result = {from, to};
    return result;
}
REPLACE(0x478990, 0, Atlas_SortPartition, s0, s1, s2, s3)

void Atlas_Sort(AtlasEntry* first, AtlasEntry* end, int depth, AtlasOrder before) {
    int count = Between(first, end);
    for (; count > kFewEnoughToInsert && depth > 0; count = Between(first, end)) {
        AtlasMiddle middle;
        Atlas_SortPartition(&middle, first, end, before);
        depth = depth / 2 + depth / 2 / 2;
        if (Between(first, middle.first) < Between(middle.end, end)) {  // the smaller part first
            Atlas_Sort(first, middle.first, depth, before);
            first = middle.end;
        } else {
            Atlas_Sort(middle.end, end, depth, before);
            end = middle.first;
        }
    }
    if (count > kFewEnoughToInsert) {
        Atlas_SortMakeHeap(first, end, before);
        Atlas_SortHeap(first, end, before);
    } else if (count > 1) Atlas_SortInsertion(first, end, before);
}
REPLACE_VOID(0x478840, 0, Atlas_Sort, s0, s1, s2, s3)
}  // namespace pvzre

// The game's own lists: small links out of common stores, which grow by a block at a time and never give memory back.
#include "game/records.h"
#include "game_memory.h"

namespace pvzre::containers {
ORIGINAL(0x68EAD7, void*, NewArray, (Size bytes), STACK(0))

namespace {
constexpr int kPiecesPerBlock = 16;
inline BlockPool* const g_stores = reinterpret_cast<BlockPool*>(0x72F900);  // one for every size of pieces, in the order in which they were asked for
inline int& g_storeCount = *reinterpret_cast<int*>(0x731C8C);
struct FreePiece { FreePiece* next; };
struct StoreBlock { StoreBlock* older; };  // the pieces follow

void Grow(BlockPool* store) {
    auto* block = static_cast<StoreBlock*>(NewArray(store->perBlock * store->size + static_cast<Size>(sizeof(StoreBlock))));
    block->older = static_cast<StoreBlock*>(store->blocks);
    store->blocks = block;
    char* piece = reinterpret_cast<char*>(block + 1);
    for (int i = 0; i < store->perBlock; ++i, piece += store->size) {
        reinterpret_cast<FreePiece*>(piece)->next = static_cast<FreePiece*>(store->free);
        store->free = piece;
    }
}
BlockPool* StoreOf(int size) {
    for (int i = 0; i < g_storeCount; ++i)
        if (g_stores[i].size == size) return &g_stores[i];
    BlockPool* store = &g_stores[g_storeCount++];
    *store = {nullptr, nullptr, kPiecesPerBlock, 0, size};
    Grow(store);
    return store;
}
void* TakePiece(BlockPool* store) {
    ++store->used;
    if (!store->free) Grow(store);
    auto* piece = static_cast<FreePiece*>(store->free);
    store->free = piece->next;
    return piece;
}
EffectLink* NewLink(EffectList* list, std::uint32_t id) {
    if (!list->store) list->store = StoreOf(sizeof(EffectLink));
    return new (TakePiece(list->store)) EffectLink{id, nullptr, nullptr};
}
// Gives every link back to the store. Link says where the next one is found.
struct LargeLink { int value[3]; LargeLink* next; };
template <class Link> void ClearList(EffectList* list) {
    for (auto* link = reinterpret_cast<Link*>(list->first); link;) {
        Link* next = link->next;
        --list->store->used;
        reinterpret_cast<FreePiece*>(link)->next = static_cast<FreePiece*>(list->store->free);
        list->store->free = link;
        link = next;
    }
    list->first = list->last = nullptr; list->count = 0;
}
}  // namespace

BlockPool* BlockPool_OfSize(int size) { return StoreOf(size); }
REPLACE(0x521950, 0, BlockPool_OfSize, edi)
void BlockPool_Grow(BlockPool* store) { Grow(store); }
REPLACE_VOID(0x447E90, 0, BlockPool_Grow, esi)

void EffectList_AddFirst(EffectList* list, const unsigned* id) {
    EffectLink* link = NewLink(list, *id);
    link->next = list->first;
    if (list->first) list->first->before = link;
    else list->last = link;
    ++list->count;
    list->first = link;
}
REPLACE_VOID(0x527240, 4, EffectList_AddFirst, ebx, s0)
void EffectList_AddLast(EffectList* list, const unsigned* id) {
    EffectLink* link = NewLink(list, *id);
    link->before = list->last;
    if (list->last) list->last->next = link;
    else list->first = link;
    ++list->count;
    list->last = link;
}
REPLACE_VOID(0x5272C0, 4, EffectList_AddLast, ebx, s0)
void EffectList_Clear(EffectList* list) { ClearList<EffectLink>(list); }
REPLACE_VOID(0x4499B0, 0, EffectList_Clear, esi)
void EffectList_ClearByJump(EffectList* list) { ClearList<EffectLink>(list); }
REPLACE_VOID(0x449940, 0, EffectList_ClearByJump, esi)
void CardList_Clear(EffectList* list) { ClearList<LargeLink>(list); }
REPLACE_VOID(0x45C5B0, 0, CardList_Clear, esi)
}  // namespace pvzre::containers

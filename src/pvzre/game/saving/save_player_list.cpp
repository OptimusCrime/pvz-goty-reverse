// The list of players: find, add, rename, delete (re/app_life.md, re/data_details.md).
#include "framework/library.h"
#include "game/saving/save_players.h"
#include "game/tables/our_app_tables.h"

namespace pvzre {
namespace {
constexpr std::uint32_t kMostPlayers = 200;

struct OwnPair : PlayerPair {
    OwnPair(const Text* key, const Player* player) { PlayerPair_Construct(this, key, player); }
    ~OwnPair() { PlayerEntry_Free(this); }
};
void Empty(PlayerMap* map) {
    PlayerNode* const head = map->head;
    PlayerTree_EraseSubtree(map, head->parent);
    head->parent = head->left = head->right = head;
    map->size = 0;
}
void SetName(Player* player, const Text* name) { String_AssignPart(&player->name, name, 0, -1); }
PlayerPut Put(PlayerMap* map, const Text* name, const Player* player) {
    PlayerPut result;
    const OwnPair pair(name, player);
    PlayerMap_Put(map, &result, &pair);
    return result;
}
// Its file is read, and it counts as the one used last.
Player* Choose(PlayerList* list, PlayerNode* node) {
    Player* const player = PlayerOf(node);
    {
        const OwnText byNumber(g_noLetters);
        Player_Load(player, &byNumber);
    }
    player->lastUse = list->nextUse++;
    return player;
}
}  // namespace

PlayerList* PlayerList_Construct(PlayerList* list) {
    list->table = kPlayerListTable;
    PlayerMap_Construct(&list->map);
    PlayerList_Clear471df0(list);
    return list;
}
REPLACE(0x471BF0, 4, PlayerList_Construct, s0)

void PlayerList_Destruct(PlayerList* list) {
    list->table = kPlayerListTable;
    PlayerMap_Free(&list->map);
    Library_Delete(list->map.own);
}
REPLACE_VOID(0x471CE0, 0, PlayerList_Destruct, ecx)

PlayerList* PlayerList_DeleteObject(PlayerList* list, int way) {
    PlayerList_Destruct(list);
    if (way & 1) Library_Delete(list);
    return list;
}
REPLACE(0x471C70, 4, PlayerList_DeleteObject, ecx, s0)

void PlayerList_Clear471df0(PlayerList* list) {
    Empty(&list->map);
    list->nextNumber = list->nextUse = 1;
}
REPLACE_VOID(0x471DF0, 0, PlayerList_Clear471df0, edi)

Player* PlayerList_First(PlayerList* list) { return list->map.size == 0 ? nullptr : Choose(list, list->map.head->left); }
REPLACE(0x471D30, 0, PlayerList_First, esi)

Player* PlayerList_Nth(PlayerList* list, int number) {
    PlayerPlace place{list->map.own, list->map.head->left};
    for (int i = 0; i < number && place.node != list->map.head; ++i) PlayerMap_Next(&place);
    return place.node == list->map.head ? nullptr : Choose(list, place.node);
}
REPLACE(0x472F20, 4, PlayerList_Nth, edi, s0)

Player* PlayerList_ByName(PlayerList* list, const Text* name) {
    PlayerPlace place;
    PlayerList_Find(&list->map, &place, name);
    return place.node == list->map.head ? nullptr : Choose(list, place.node);
}
REPLACE(0x472E20, 8, PlayerList_ByName, s0, s1)

Player* PlayerList_FindOrAdd(PlayerMap* map, const Text* name) {
    PlayerNode* node = PlayerMap_LowerBound(map, name);
    if (node == map->head || String_LessNoCase(name, &node->name)) {
        const NewPlayer blank;
        const OwnPair pair(name, &blank);
        PlayerPlace place;
        node = PlayerMap_PutNear(map, &place, &pair, map->own, node)->node;
    }
    return PlayerOf(node);
}
REPLACE(0x473300, 4, PlayerList_FindOrAdd, ecx, s0)

// A name that is there already changes nothing.
void PlayerList_Insert(PlayerList* list, const Text* name, const Player* player, const int* number) {
    const PlayerPut put = Put(&list->map, name, player);
    if (!put.isNew) return;
    Player* const added = PlayerOf(put.place.node);
    SetName(added, name);
    added->number = *number;
    added->lastUse = *number;
}
REPLACE_VOID(0x4731F0, 16, PlayerList_Insert, s0, s1, s2, s3)

// None when the name is taken.
Player* Player_New(PlayerList* list, const Text* name) {
    PlayerPut put;
    {
        const NewPlayer blank;
        put = Put(&list->map, name, &blank);
    }
    if (!put.isNew) return nullptr;
    Player* const player = PlayerOf(put.place.node);
    SetName(player, name);
    player->number = list->nextNumber++;
    player->lastUse = list->nextUse++;
    while (list->map.size > kMostPlayers) PlayerList_DropOldest(list);
    return player;
}
REPLACE(0x473040, 4, Player_New, edi, s0)

void PlayerList_DropOldest(PlayerList* list) {
    PlayerMap* const map = &list->map;
    if (map->size == 0) return;
    PlayerNode* oldest = map->head->left;
    for (PlayerPlace place{map->own, oldest}; place.node != map->head; PlayerMap_Next(&place))
        if (static_cast<std::uint32_t>(PlayerOf(place.node)->lastUse) < static_cast<std::uint32_t>(PlayerOf(oldest)->lastUse)) oldest = place.node;
    Player_DeleteFiles(PlayerOf(oldest));
    PlayerPlace after;
    PlayerList_EraseNode(map, &after, map->own, oldest);
}
REPLACE_VOID(0x472D20, 4, PlayerList_DropOldest, s0)

void PlayerList_DeleteEntry(PlayerList* list, void* own, PlayerNode* node) {
    Player_DeleteFiles(PlayerOf(node));
    PlayerPlace after;
    PlayerList_EraseNode(&list->map, &after, own, node);
}
REPLACE_VOID(0x472AA0, 12, PlayerList_DeleteEntry, s0, s1, s2)

bool PlayerList_Delete(PlayerList* list, const Text* name) {
    PlayerPlace place;
    PlayerList_Find(&list->map, &place, name);
    if (place.node == list->map.head) return false;
    PlayerList_DeleteEntry(list, place.own, place.node);
    return true;
}
REPLACE(0x472B00, 0, PlayerList_Delete, ebx, eax)

// To a name that is free, or to the same in other letters: then the entry stays under its old key.
bool PlayerList_Rename(PlayerList* list, const Text* from, const Text* to) {
    PlayerMap* const map = &list->map;
    PlayerPlace place;
    PlayerList_Find(map, &place, from);
    if (place.node == map->head) return false;
    if (Library_CompareNoCase(Letters(from), Letters(to)) == 0) {
        SetName(PlayerOf(place.node), to);
        return true;
    }
    const PlayerPut put = Put(map, to, PlayerOf(place.node));
    if (!put.isNew) return false;
    PlayerPlace after;
    PlayerList_EraseNode(map, &after, place.own, place.node);
    SetName(PlayerOf(put.place.node), to);
    return true;
}
REPLACE(0x472B50, 4, PlayerList_Rename, edx, ecx, s0)

// Every player's name, use and number. A list of another version is left as it was.
void PlayerList_Sync(PlayerList* list, PlayerFile* file) {
    constexpr int kListVersion = 14;
    int version = kListVersion;
    if (file->reader) DataReader_Read(file->reader, &version, sizeof(version));
    else DataWriter_WriteNumber(file->writer, version);
    file->version = version;
    if (version != kListVersion) return;
    if (!file->reader) {
        DataWriter_WriteShort(file->writer, list->map.size);
        for (PlayerPlace place{list->map.own, list->map.head->left}; place.node != list->map.head; PlayerMap_Next(&place)) Player_SyncSummary(PlayerOf(place.node), file);
        return;
    }
    Empty(&list->map);
    std::uint32_t lastUse = 0, lastNumber = 0;
    std::uint16_t count;
    DataReader_Read(file->reader, &count, sizeof(count));
    for (int i = 0; i < count; ++i) {
        NewPlayer player;
        Player_SyncSummary(&player, file);
        if (static_cast<std::uint32_t>(player.lastUse) > lastUse) lastUse = player.lastUse;
        if (static_cast<std::uint32_t>(player.number) > lastNumber) lastNumber = player.number;
        Player_Assign(PlayerList_FindOrAdd(&list->map, &player.name), &player);
    }
    list->nextNumber = lastNumber + 1;
    list->nextUse = lastUse + 1;
}
REPLACE_VOID(0x471E30, 8, PlayerList_Sync, s0, s1)
}  // namespace pvzre

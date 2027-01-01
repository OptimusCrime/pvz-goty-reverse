// A player's record in a file: numbers and texts one after another, one function for reading and writing (re/user_file.md).
#include "game/saving/save_players.h"

namespace pvzre {
void Achievements_TakeFromService(Player* player);
namespace {
constexpr int kFileVersion = 12, kAchievements = 21, kFaceParts = 9, kSmallFlags = 20;
constexpr std::uint32_t kShortestFile = 0x334;  // everything up to the plants of the garden
// Rows of numbers go into the file as they lie in the record; the marks begin two numbers before the first that has a name.
constexpr int kModes = offsetof(Player, best) + 4, kBought = offsetof(Player, bought), kMarks = offsetof(Player, rakeSwitch) - 8, kPlantCount = offsetof(Player, potCount);
void SyncNumber(PlayerFile* file, void* place) {
    if (file->reader) DataReader_Read(file->reader, place, sizeof(int));
    else DataWriter_WriteBytes(file->writer, place, sizeof(int));
}
void SyncFlag(PlayerFile* file, bool* place) {
    char flag = *reinterpret_cast<const char*>(place) != 0;
    if (file->reader) {
        DataReader_Read(file->reader, &flag, 1);
        *place = flag != 0;
    } else {
        DataWriter_WriteBytes(file->writer, &flag, 1);
    }
}
}  // namespace

// Up to the garden everything must be there; what is missing behind it stays as in a new player.
void Player_Sync(Player* player, PlayerFile* file) {
    char* const all = reinterpret_cast<char*>(player);
    if (file->reader) {
        Player_Reset(player);
        if (file->reader->size < kShortestFile) Fail(g_tooShort, g_readHeading);
    }
    int version = kFileVersion;
    SyncNumber(file, &version);
    file->version = version;
    if (version != kFileVersion) Fail(g_otherVersion, g_readHeading);
    SyncNumber(file, &player->level);
    SyncNumber(file, &player->money);
    SyncNumber(file, &player->finished);
    for (int at = kModes; at < kBought; at += 4) SyncNumber(file, all + at);
    for (int at = kBought; at < kMarks; at += 4) SyncNumber(file, all + at);
    for (int at = kMarks; at <= kPlantCount; at += 4) SyncNumber(file, all + at);
    for (int i = 0; i < player->potCount; ++i) {
        PottedPlant* const plant = &player->pots[i];
        if (file->reader) DataReader_Read(file->reader, plant, sizeof(PottedPlant));
        else DataWriter_WriteBytes(file->writer, plant, sizeof(PottedPlant));
    }
    try {
        for (int i = 0; i < kAchievements; ++i) {
            SyncFlag(file, &player->achievements[i]);
            SyncFlag(file, &player->achievementsNew[i]);
        }
        SyncFlag(file, &player->unused381);
        SyncNumber(file, &player->madeFaces);
        for (int face = 0; face < player->madeFaces; ++face)
            for (int part = 0; part < kFaceParts; ++part) {
                SyncNumber(file, &player->madeFace[face][kFaceParts + part]);  // what was chosen, then its colour
                SyncNumber(file, &player->madeFace[face][part]);
            }
        for (int i = 0; i < kSmallFlags; ++i) SyncFlag(file, &player->gamesWon[i]);
        SyncFlag(file, &player->facesNoticeRead);
    } catch (...) {
    }
    if (!player->achievementsTaken) Achievements_TakeFromService(player);
}
REPLACE_VOID(0x46E930, 8, Player_Sync, s0, s1)

void Player_SyncSummary(Player* player, PlayerFile* file) {
    Text* const name = &player->name;
    if (file->reader) DataReader_ReadString(file->reader, name);
    else DataWriter_WriteString(file->writer, name);
    SyncNumber(file, &player->lastUse);  // when it was last used
    SyncNumber(file, &player->number);
}
REPLACE_VOID(0x46E8B0, 4, Player_SyncSummary, eax, s0)

namespace {
struct Span { int from, to; };
constexpr Span kKept[] = {{offsetof(Player, lastUse), offsetof(Player, achievementsNew) + 21}, {offsetof(Player, level), offsetof(Player, unused381) + 1}, {offsetof(Player, pots), offsetof(Player, achievementsTaken) + 1}};  // all but the name and the gaps between
void CopyAll(Player* to, const Player* from) {
    String_AssignPart(&to->name, &from->name, 0, -1);
    for (const Span& span : kKept) std::memcpy(reinterpret_cast<char*>(to) + span.from, reinterpret_cast<const char*>(from) + span.from, span.to - span.from);
}
}  // namespace

Player* Player_CopyFrom(Player* player, const Player* from) {
    Text* const name = &player->name;
    name->capacity = 15;
    name->size = 0;
    name->inside[0] = 0;
    CopyAll(player, from);
    return player;
}
REPLACE(0x473A80, 4, Player_CopyFrom, ebx, s0)

Player* Player_Assign(Player* player, const Player* from) {
    CopyAll(player, from);
    return player;
}
REPLACE(0x472040, 4, Player_Assign, ebx, s0)
}  // namespace pvzre

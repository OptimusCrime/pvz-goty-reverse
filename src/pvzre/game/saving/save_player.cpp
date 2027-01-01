// A player's record in a file: numbers and texts one after another, one function for reading and writing (re/user_file.md).
#include "game/saving/save_players.h"

namespace pvzre {
void Achievements_TakeFromService(Player* player);
namespace {
constexpr int kFileVersion = 12, kAchievements = 21, kFaceParts = 9, kSmallFlags = 20;
constexpr std::uint32_t kShortestFile = 0x334;  // everything up to the plants of the garden
constexpr int kModes = 0x5C, kBought = 0x1EC, kMarks = 0x32C, kPlantCount = 0x37C, kPlantsAt = 0x388, kFaceCount = 0x4848, kFaceColours = 0x484C, kFaceChoices = 0x4870, kFlags = 0x646C;
constexpr int kEarned = 0x24, kShown = 0x39, kFirstFlag = 0x380, kTermsAccepted = 0x381, kAskedService = 0x6480;
void SyncNumber(PlayerFile* file, void* place) {
    if (file->reader) DataReader_Read(file->reader, place, sizeof(int));
    else DataWriter_WriteBytes(file->writer, place, sizeof(int));
}
void SyncFlag(PlayerFile* file, char* place) {
    char flag = *place != 0;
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
    for (int i = 0; i < FieldAt<int>(player, kPlantCount); ++i) {
        char* const plant = all + kPlantsAt + i * static_cast<int>(sizeof(PottedPlant));
        if (file->reader) DataReader_Read(file->reader, plant, sizeof(PottedPlant));
        else DataWriter_WriteBytes(file->writer, plant, sizeof(PottedPlant));
    }
    try {
        for (int i = 0; i < kAchievements; ++i) {
            SyncFlag(file, all + kEarned + i);
            SyncFlag(file, all + kShown + i);
        }
        SyncFlag(file, all + kTermsAccepted);
        SyncNumber(file, all + kFaceCount);
        for (int face = 0; face < FieldAt<int>(player, kFaceCount); ++face)
            for (int part = 0; part < kFaceParts; ++part) {
                const int at = 4 * (18 * face + part);
                SyncNumber(file, all + kFaceChoices + at);
                SyncNumber(file, all + kFaceColours + at);
            }
        for (int i = 0; i < kSmallFlags; ++i) SyncFlag(file, all + kFlags + i);
        SyncFlag(file, all + kFirstFlag);
    } catch (...) {
    }
    if (!all[kAskedService]) Achievements_TakeFromService(player);
}
REPLACE_VOID(0x46E930, 8, Player_Sync, s0, s1)

void Player_SyncSummary(Player* player, PlayerFile* file) {
    Text* const name = reinterpret_cast<Text*>(player);
    if (file->reader) DataReader_ReadString(file->reader, name);
    else DataWriter_WriteString(file->writer, name);
    SyncNumber(file, &player->lastUse);  // when it was last used
    SyncNumber(file, &player->number);
}
REPLACE_VOID(0x46E8B0, 4, Player_SyncSummary, eax, s0)

namespace {
struct Span { int from, to; };
constexpr Span kKept[] = {{0x1C, 0x4E}, {0x50, 0x382}, {0x388, 0x6481}};  // all but the name and the gaps between
void CopyAll(Player* to, const Player* from) {
    String_AssignPart(reinterpret_cast<Text*>(to), reinterpret_cast<const Text*>(from), 0, -1);
    for (const Span& span : kKept) std::memcpy(reinterpret_cast<char*>(to) + span.from, reinterpret_cast<const char*>(from) + span.from, span.to - span.from);
}
}  // namespace

Player* Player_CopyFrom(Player* player, const Player* from) {
    Text* const name = reinterpret_cast<Text*>(player);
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

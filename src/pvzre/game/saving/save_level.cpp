// A saved level: the board with its lists and parts, copied as they lie in memory, one function for both directions (re/saved_level.md).
#include "framework/library.h"
#include "game/effects/animation_shared.h"
#include "game/effects/particle_shared.h"
#include "game/saving/save_shared.h"

namespace pvzre {
void SyncBytes(void* bytes, int count, SavedFile* file);
void SyncTrailType(void** data, SavedFile* file);
void SyncParticleSystem(Board* board, Particles* system, SavedFile* file);
void SyncAnimation(Board* board, Animation* animation, SavedFile* file);
void Zombie_StartLoop(Zombie* zombie);
ORIGINAL(0x607010, Text*, Text_FormatNumbers, (Text* result, const char* pattern, int first, int second), STACK(3) STACK(2) STACK(1) STACK(0))

namespace {
static_assert(sizeof(Emitter) == 0xB0 && sizeof(Animation) == 0xA0 && sizeof(Trail) == 0xEC);
struct FileName : Text { FileName() { capacity = 0; } ~FileName() { if (capacity >= 16) Library_Delete(elsewhere); } };

void SyncNumber(std::uint32_t* number, SavedFile* file) {
    if (!file->reading) return Buffer_WriteLong(file, *number);
    if (static_cast<std::uint32_t>((file->bitsThere - file->bitsRead + 7) / 8) < sizeof(int)) file->failed = true;
    *number = file->failed ? 0 : Buffer_ReadLong(file);
}
// The next id is not kept.
template <class T> void SyncPool(Pool<T>* pool, SavedFile* file) {
    SyncNumber(&pool->firstFree, file);
    SyncNumber(&pool->used, file);
    SyncNumber(&pool->live, file);
    SyncBytes(pool->block, pool->used * static_cast<int>(sizeof(T)), file);
}
template <class T> void SetOwners(Pool<T>* pool, App* app, Board* board) {
    for (T* record = nullptr; (record = NextLive(pool, record)) != nullptr;) {
        record->app = app;
        record->board = board;
    }
}
template <class T> void SetOwner(T* part, App* app, Board* board) {
    part->app = app;
    part->board = board;
}
}  // namespace

void SyncZombiePool(Pool<Zombie>* pool, SavedFile* file) { SyncPool(pool, file); }
REPLACE_VOID(0x490950, 0, SyncZombiePool, s0, eax)
void SyncPlantPool(Pool<Plant>* pool, SavedFile* file) { SyncPool(pool, file); }
REPLACE_VOID(0x490A40, 0, SyncPlantPool, s0, eax)
void SyncProjectilePool(Pool<Projectile>* pool, SavedFile* file) { SyncPool(pool, file); }
REPLACE_VOID(0x490B30, 0, SyncProjectilePool, s0, eax)
void SyncCoinPool(Pool<Coin>* pool, SavedFile* file) { SyncPool(pool, file); }
REPLACE_VOID(0x490C20, 0, SyncCoinPool, s0, eax)
void SyncLawnMowerPool(Pool<Mower>* pool, SavedFile* file) { SyncPool(pool, file); }
REPLACE_VOID(0x490D10, 0, SyncLawnMowerPool, s0, eax)
void SavedLevel_SyncSystems(Pool<Particles>* pool, SavedFile* file) { SyncPool(pool, file); }
REPLACE_VOID(0x490E00, 0, SavedLevel_SyncSystems, s0, eax)
void SavedLevel_SyncEmitters(Pool<Emitter>* pool, SavedFile* file) { SyncPool(pool, file); }
REPLACE_VOID(0x490F10, 0, SavedLevel_SyncEmitters, s0, eax)
void SavedLevel_SyncPool_a0(Pool<Animation>* pool, SavedFile* file) { SyncPool(pool, file); }  // of particles too, which are as large
REPLACE_VOID(0x491000, 0, SavedLevel_SyncPool_a0, s0, eax)
void SyncPool_ec(Pool<GridItem>* pool, SavedFile* file) { SyncPool(pool, file); }  // of trails too
REPLACE_VOID(0x4910F0, 0, SyncPool_ec, s0, eax)
void SavedLevel_SyncAttachments(Pool<Attachment>* pool, SavedFile* file) { SyncPool(pool, file); }
REPLACE_VOID(0x4911E0, 0, SavedLevel_SyncAttachments, s0, eax)

void SavedLevel_Sync(Board* board, SavedFile* file) {
    SyncBytes(&board->paused, sizeof(Board) - 0x17C, file);
    SyncZombiePool(&board->zombies, file);
    SyncPlantPool(&board->plants, file);
    SyncProjectilePool(&board->projectiles, file);
    SyncCoinPool(&board->coins, file);
    SyncLawnMowerPool(&board->mowers, file);
    SyncPool_ec(&board->gridItems, file);
    Effects* const effects = board->app->effects;
    ParticlePools* const particles = effects->particles;
    Pool<Trail>* const trails = static_cast<Pool<Trail>*>(effects->trails);
    SyncPool(&particles->systems, file);
    SyncPool(&particles->emitters, file);
    SyncPool(&particles->particles, file);
    SyncPool(effects->animations, file);
    SyncPool(trails, file);
    SyncPool(effects->attachments, file);

    for (Particles* system = nullptr; (system = NextLive(&particles->systems, system)) != nullptr;) SyncParticleSystem(board, system, file);
    for (Animation* animation = nullptr; (animation = NextLive(effects->animations, animation)) != nullptr;) SyncAnimation(board, animation, file);
    for (Trail* trail = nullptr; (trail = NextLive(trails, trail)) != nullptr;) {
        void** const kindAndPool = reinterpret_cast<void**>(trail->all + 0xB4);
        SyncTrailType(kindAndPool, file);
        if (file->reading) kindAndPool[1] = trails;
    }

    constexpr int kGlowSize = 0x2C, kMessageSize = 0x31C, kChallengeSize = 0xBC;  // the last two have more behind that
    SyncBytes(board->hand, sizeof(Hand), file);
    SyncBytes(board->glow, kGlowSize, file);
    SyncBytes(board->message, kMessageSize, file);
    SyncBytes(board->bank, sizeof(Bank), file);
    SyncBytes(board->challenge, kChallengeSize, file);
    SyncBytes(board->app->music, sizeof(Music), file);
    std::uint32_t mark = kLevelMark;
    SyncNumber(&mark, file);
    if (mark != kLevelMark) file->failed = true;
}
REPLACE_VOID(0x48FFD0, 0, SavedLevel_Sync, s0, eax)

// After loading: the records still hold the addresses of the program that saved them.
void SavedLevel_FixPointers(Board* board) {
    App* const app = board->app;
    SetOwners(&board->plants, app, board);
    for (Zombie* zombie = nullptr; (zombie = NextLive(&board->zombies, zombie)) != nullptr;) {
        SetOwner(zombie, app, board);
        Zombie_StartLoop(zombie);
    }
    SetOwners(&board->projectiles, app, board);
    SetOwners(&board->coins, app, board);
    SetOwners(&board->mowers, app, board);
    SetOwners(&board->gridItems, app, board);
    *reinterpret_cast<App**>(board->message) = app;
    SetOwner(board->hand, app, board);
    SetOwner(board->glow, app, board);
    SetOwner(board->bank, app, board);
    for (Packet& packet : board->bank->packets) SetOwner(&packet, app, board);
    SetOwner(board->challenge, app, board);
    app->music->app = app;
    app->music->output = app->musicOutput;
}
REPLACE_VOID(0x4902D0, 0, SavedLevel_FixPointers, edi)

namespace {
bool HeaderIsOurs(SavedFile* file) {
    LevelHeader header;
    SyncBytes(&header, sizeof(header), file);
    return header.mark == kLevelMark && header.version == kLevelVersion && header.build == g_buildNumber;
}
}  // namespace

// Where the original goes when an error passes through it while a file is open.
void Buffer_DestructJump(SavedFile* file) { Buffer_Destruct(file); }
REPLACE_VOID(0x4906E0, 0, Buffer_DestructJump, ecx)

// In the adventure only a file of the player's present level counts.
bool SavedLevel_Load(Board* board, const Text* name) {
    App* const app = board->app;
    SavedFile file;
    ReadyBuffer(&file, true);
    bool good = App_ReadBuffer(app, name, &file, false) && HeaderIsOurs(&file);
    if (good) {
        SavedLevel_Sync(board, &file);
        good = !file.failed;
    }
    if (good) {
        SavedLevel_FixPointers(board);
        good = g_app->mode != Mode::Adventure || board->level == g_app->player->level;
    }
    if (good) app->state = AppState::Playing;
    Buffer_Destruct(&file);
    return good;
}
REPLACE(0x4905D0, 0, SavedLevel_Load, s0, s1)

bool SavedLevel_Save(Board* board, const Text* name) {
    App* const app = board->app;
    SavedFile file;
    ReadyBuffer(&file, false);
    LevelHeader header{kLevelMark, kLevelVersion, g_buildNumber};
    SyncBytes(&header, sizeof(header), &file);
    SavedLevel_Sync(board, &file);
    bool good = true;
    {
        FileName inCloud;
        Text_FormatNumbers(&inCloud, g_levelFilePattern, app->player->number, static_cast<int>(app->mode));
        if (UsesCloud(app)) {
            const int size = Buffer_GetLength(&file);
            Cloud_Write(&inCloud, &size, Buffer_GetData(&file));
        } else {
            good = App_WriteBuffer(app, name, &file);
            if (good && !NoCloud(app)) App_AskCloudUpload(app);
        }
    }
    Buffer_Destruct(&file);
    return good;
}
REPLACE(0x4906F0, 0, SavedLevel_Save, s0, s1)

// A file of the disk goes to the cloud, if this program made it.
void SavedLevel_Upload(const Text* name, const Text* inCloud) {
    SavedFile file;
    ReadyBuffer(&file, true);
    if (App_ReadBuffer(g_newRecordsApp, name, &file, false) && HeaderIsOurs(&file)) {
        const int size = Buffer_GetLength(&file);
        Cloud_Write(inCloud, &size, Buffer_GetData(&file));
    }
    Buffer_Destruct(&file);
}
REPLACE_VOID(0x490890, 0, SavedLevel_Upload, s0, s1)
}  // namespace pvzre

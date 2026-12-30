// The pictures of plants, zombies and mowers on cards and packets: each drawn once and kept (re/almanac.md).
#include "game/drawing/draw_screens.h"
#include "game/object_calls.h"

namespace pvzre {
struct PixelImage;
PixelImage* Atlas_NewPicture(int width, int height);
ORIGINAL(0x521950, BlockPool*, Pool_521950, (int size), REG(edi, 0))
ORIGINAL(0x447E90, void, Pool_Grow, (BlockPool* pool), REG(esi, 0))
void PlantImage_Create(Animation* body, int variant);
void Zombie_HideParts(Animation* animation, ZombieKind type);

namespace {
const char* Part(std::uintptr_t at) { return reinterpret_cast<const char*>(at); }
const char* const g_partHead = Part(0x6F28E8), * const g_partOtherHead = Part(0x6F2904), * const g_partButter = Part(0x6F2978), * const g_partWaterline = Part(0x6F2EDC), * const g_partArmed = Part(0x6ED1E8);
const char* const g_partHeads[] = {Part(0x6EE460), Part(0x6EE498), Part(0x6EE47C)};
const char* const g_partInnerArm = Part(0x6F2BA0), * const g_partFlag = Part(0x6F2EEC), * const g_partPoleVaulter = Part(0x6F2F28), * const g_partPogo = Part(0x6F2F1C);
const char* const g_partsBossArm[] = {Part(0x6F2EF8), Part(0x6F2F04), Part(0x6F2F10)};

// A new picture to draw on.
struct Canvas {
    void* const picture;
    Graphics page;
    Canvas(int width, int height) : picture(Atlas_NewPicture(width, height)) {
        Graphics_Construct(&page, picture);
        Graphics_SetLinearBlend(&page, true);
    }
    Canvas(const Canvas&) = delete;
    ~Canvas() { Graphics_Destruct(&page); }
    void Scale(float size) { ScaleX(page) = ScaleY(page) = size; }
};
void Delete(void* picture) { if (picture) CallVirtual<void>(picture, kDelete, 1); }
bool IsWidePlant(int type) { return IsOneOf(static_cast<PlantKind>(type), PlantKind::MelonPult, PlantKind::WinterMelon); }
}  // namespace

// One moment of an animation, in the size and colour of the page.
void AlmanacCard_DrawReanim(int kind, Graphics* g, float x, float y, const char* track, int variant) {
    constexpr int kCornThrower = 0x4A, kLaterMoment = 7;
    OwnAnimation body(kind, x, y);
    if (track && Reanim_HasTrack(&body, track)) Reanim_SetPart(&body, track);
    if (kind == kCornThrower) Reanim_SetTrackGroup(&body, g_partButter, -1);
    else if (kind == kLaterMoment) body.at = 0.15f;
    Reanim_SetTrackGroup(&body, g_partWaterline, -1);
    if (IsTinted(*g)) FieldAt<Colour>(&body, 0x48) = ColourOf(*g);
    body.scaleX = ScaleX(*g);
    body.scaleY = ScaleY(*g);
    if (variant != 0) PlantImage_Create(&body, variant);
    Reanim_DrawAll(&body, g);
}
REPLACE_VOID(0x477150, 20, AlmanacCard_DrawReanim, ecx, s0, s1, s2, s3, s4)

void* AlmanacCard_DrawMower(int kind) {
    constexpr struct { int animation; float y, size; } kMowers[] = {{8, 0, 0.85f}, {0x58, 25, 0.8f}, {0x59, 0, 0.85f}, {8, 0, 0.85f}};
    const char* const parts[] = {g_partMowerNormal, nullptr, nullptr, g_partMowerTricked};
    if (static_cast<unsigned>(kind) >= kMowerCards) return nullptr;
    Canvas canvas(90, 100);
    canvas.Scale(kMowers[kind].size);
    AlmanacCard_DrawReanim(kMowers[kind].animation, &canvas.page, 10, kMowers[kind].y, parts[kind], 0);
    return canvas.picture;
}
REPLACE(0x4772D0, 4, AlmanacCard_DrawMower, s0)

void* AlmanacCard_DrawPlant(int type, int copied) {
    constexpr int kEdge = 20, kSize = 120, kMore = 20;
    const auto is = [&](PlantKind kind) { return type == static_cast<int>(kind); };
    int left = kEdge, top = kEdge, width = kSize, height = kSize;
    if (is(PlantKind::TallNut)) { top += kMore; height += 2 * kMore; }
    else if (IsWidePlant(type)) { left += kMore; width += 2 * kMore; }
    else if (is(PlantKind::CobCannon)) width = 200;
    Canvas canvas(width, height);
    const int kind = g_plantRows[type].animation;
    const auto draw = [&](const char* part) { AlmanacCard_DrawReanim(kind, &canvas.page, static_cast<float>(left), static_cast<float>(top), part, copied); };
    if (is(PlantKind::PotatoMine) || is(PlantKind::CoffeeBean)) {
        constexpr int kSmallEdge = 12;
        canvas.Scale(0.8f);
        left += kSmallEdge;
        top += kSmallEdge;
        draw(is(PlantKind::PotatoMine) ? g_partArmed : g_partStands);
    } else if (is(PlantKind::ExplodingNut)) {  // the nut that explodes is red
        const Colour red{kFull, 64, 64, kFull};
        Graphics_SetColorizeImages(&canvas.page, true);
        Graphics_SetColor(&canvas.page, &red);
        draw(g_partStands);
    } else {
        draw(g_partStands);
        if (is(PlantKind::Peashooter) || is(PlantKind::SnowPea) || is(PlantKind::Repeater) || is(PlantKind::LeftRepeater) || is(PlantKind::GatlingPea)) draw(g_partHead);
        else if (is(PlantKind::SplitPea)) { draw(g_partHead); draw(g_partOtherHead); }
        else if (is(PlantKind::Threepeater)) for (const char* head : g_partHeads) draw(head);
    }
    return canvas.picture;
}
REPLACE(0x477510, 4, AlmanacCard_DrawPlant, ecx, s0)

void* AlmanacCard_DrawZombie(int type) {
    constexpr int kPoleVaulterOther = 35, kPlainBody = 0x15, kBossBody = 0x48, kBossDriver = 0x5D, kFlagPole = 0x8C;
    const auto is = [&](ZombieKind kind) { return type == static_cast<int>(kind); };
    Canvas canvas(200, 210);
    const int shown = type == kPoleVaulterOther ? static_cast<int>(ZombieKind::PoleVaulter) : type;
    const int kind = g_zombieRows[shown].animation;
    if (kind == kPlainBody) {
        OwnAnimation body(kind, 40, 40);
        Reanim_SetPart(&body, g_partStands);
        Zombie_HideParts(&body, static_cast<ZombieKind>(shown));
        if (is(ZombieKind::ScreenDoor)) Reanim_SetTrackGroup(&body, g_partInnerArm, 0);
        else if (is(ZombieKind::Flag) || is(ZombieKind::OwnFace)) {
            OwnAnimation flag(kFlagPole, 40, 40);
            Reanim_SetPart(&flag, g_partFlag);
            Reanim_DrawAll(&flag, &canvas.page);
        }
        Reanim_DrawAll(&body, &canvas.page);
    } else if (kind == kBossBody) {
        OwnAnimation body(kind, -524, -88);
        Reanim_SetPart(&body, g_partHead);
        OwnAnimation driver(kBossDriver, 46, 22);
        Reanim_SetPart(&driver, g_partStands);
        Reanim_DrawAll(&body, &canvas.page);
        Reanim_DrawAll(&driver, &canvas.page);
        for (const char* part : g_partsBossArm) Reanim_SetTrackGroup(&body, part, -1);
        Reanim_DrawAll(&body, &canvas.page);
    } else {
        const char* const part = is(ZombieKind::Pogo) ? g_partPogo : is(ZombieKind::PoleVaulter) ? g_partPoleVaulter : g_partStands;
        AlmanacCard_DrawReanim(kind, &canvas.page, 40, is(ZombieKind::Giant) ? 60.0f : 40.0f, part, 0);
    }
    return canvas.picture;
}
REPLACE(0x477850, 0, AlmanacCard_DrawZombie, ecx)

void AlmanacCard_Construct477d20(CardPictures* cards) {  // the list of copied ones is made elsewhere
    cards->app = g_newRecordsApp;
    for (void*& picture : cards->plants) picture = nullptr;
    for (void*& picture : cards->mowers) picture = nullptr;
    for (void*& picture : cards->zombies) picture = nullptr;
}
REPLACE_VOID(0x477D20, 0, AlmanacCard_Construct477d20, edx)

void AlmanacCard_FreeAll(CardPictures* cards) {
    for (void* picture : cards->plants) Delete(picture);
    CopiedCards& list = cards->copied;
    while (list.count != 0) {
        CopiedCard* const card = list.first;
        list.first = card->next;
        if (list.first) list.first->before = nullptr;
        else list.last = nullptr;
        void* const picture = card->picture;
        --list.count;
        --list.store->used;
        *reinterpret_cast<void**>(card) = list.store->free;
        list.store->free = card;
        Delete(picture);
    }
    for (void* picture : cards->mowers) Delete(picture);
    for (void* picture : cards->zombies) Delete(picture);
}
REPLACE_VOID(0x477E30, 0, AlmanacCard_FreeAll, eax)

// The newest first.
CopiedCard* AlmanacCard_AddCached(CopiedCards* list, const CopiedCard* values) {
    if (!list->store) list->store = Pool_521950(sizeof(CopiedCard));
    BlockPool* const store = list->store;
    ++store->used;
    if (!store->free) Pool_Grow(store);
    CopiedCard* const card = static_cast<CopiedCard*>(store->free);
    store->free = *reinterpret_cast<void**>(card);
    *card = {values->type, values->copied, values->picture, list->first, nullptr};
    if (list->first) list->first->before = card;
    else list->last = card;
    ++list->count;
    list->first = card;
    return card;
}
REPLACE(0x478120, 4, AlmanacCard_AddCached, ebx, s0)

// Draws a plant's picture, which is made the first time; one for each plant that is copied.
void AlmanacCard_FindCached(void* pictures, int copied, Graphics* g, float x, float y, PlantKind plant) {
    CardPictures* const cards = static_cast<CardPictures*>(pictures);
    const int type = static_cast<int>(plant);
    void* picture = nullptr;
    if (copied == 0) {
        if (!cards->plants[type]) cards->plants[type] = AlmanacCard_DrawPlant(type, 0);
        picture = cards->plants[type];
    } else {
        CopiedCard* card = cards->copied.first;
        while (card && (card->type != type || card->copied != copied)) card = card->next;
        if (card) picture = card->picture;
        if (!picture) {
            CopiedCard made{type, copied, AlmanacCard_DrawPlant(type, copied), nullptr, nullptr};
            AlmanacCard_AddCached(&cards->copied, &made);
            picture = made.picture;
        }
    }
    const int left = IsWidePlant(type) ? -40 : -20, top = plant == PlantKind::TallNut ? -40 : -20;
    if (!App_Is3D(cards->app) && ScaleX(*g) == 1 && ScaleY(*g) == 1) {
        Graphics_DrawImage(g, picture, Whole(static_cast<double>(left) + x), Whole(static_cast<double>(top) + y));
        return;
    }
    Image_DrawScaled(picture, g, static_cast<float>(static_cast<double>(left) * ScaleX(*g) + x), static_cast<float>(static_cast<double>(top) * ScaleY(*g) + y), ScaleX(*g), ScaleY(*g));
}
REPLACE_VOID(0x477F00, 16, AlmanacCard_FindCached, eax, edx, s0, s1, s2, s3)

void AlmanacCard_DrawMowerCached(void* pictures, Graphics* g, int kind, float x, float y) {
    void*& picture = static_cast<CardPictures*>(pictures)->mowers[kind];
    if (!picture) picture = AlmanacCard_DrawMower(kind);
    Image_DrawScaled(picture, g, static_cast<float>(x - 20.0), y, ScaleX(*g), ScaleY(*g));
}
REPLACE_VOID(0x478050, 8, AlmanacCard_DrawMowerCached, ebx, ecx, eax, s0, s1)

void AlmanacCard_DrawZombieCached(void* pictures, Graphics* g, int kind, float x, float y) {
    void*& picture = static_cast<CardPictures*>(pictures)->zombies[kind];
    if (!picture) picture = AlmanacCard_DrawZombie(kind);
    Image_DrawScaled(picture, g, x, y, ScaleX(*g), ScaleY(*g));
}
REPLACE_VOID(0x4780C0, 8, AlmanacCard_DrawZombieCached, ebx, ecx, eax, s0, s1)
}  // namespace pvzre

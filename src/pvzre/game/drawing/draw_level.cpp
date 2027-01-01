// The picture of the level: everything on the board by its order (re/board.md, re/board_life.md), what the hand holds, the button of the wheelbarrow.
#include "game/board/board_drawing.h"
#include "game/drawing/draw_shared.h"

namespace pvzre {
struct DrawRow { int kind; int order; void* what; };
using DrawnBefore = bool (*)(const DrawRow*, const DrawRow*);
struct DrawRange { DrawRow* first; DrawRow* last; };

bool Board_HitTest(Board* board, int x, int y, Hit* hit);
bool Board_NextParticleSystem(Board* board, Particles** at);
bool Board_NextTrailEffect420740(Board* board, Animation** at);
bool Board_ToolUnlocked(Board* board, int tool);
Rect* Board_HasShovel(Board* board, Rect* place);
Zombie* Board_FindBoss(Board* board);
bool Plant_DrawBehind(Plant* plant);
bool Zombie_HasShadow(Zombie* zombie);
void Board_DrawFadeOut(Board* board, Graphics* g);
void Board_DrawFog(Board* board, Graphics* g);
void Board_DrawFrontLayer(Board* board, Graphics* g);
void Board_DrawHouseDoor(Board* board, Graphics* g);
void Board_DrawIce(Board* board, int row, Graphics* g);
void Board_DrawMoney(Board* board, Graphics* g);
void Board_DrawPlantPreview(Glow* glow, Graphics* g);
void Board_DrawScenery(Board* board, Graphics* g);
void Board_DrawTop(Board* board, Graphics* g);
void Boss_DrawPart(Zombie* boss, Graphics* g, int part);
void Challenge_DrawWeather(Challenge* challenge, Graphics* g);
void Coin_Draw(Coin* coin, Graphics* g);
void GridItem_Draw(GridItem* item, Graphics* g);
void LawnMower_Draw(Mower* mower, Graphics* g);
void Plant_Draw(Plant* plant, Graphics* g);
void Plant_DrawSeedPacketFace(Plant* plant, Graphics* g);
void Projectile_Draw(Projectile* shot, Graphics* g);
void Projectile_DrawShadow(Projectile* shot, Graphics* g);
void ZenGarden_DrawNeed(Garden* garden, Plant* plant, Graphics* g);
void Zombie_Draw(Zombie* zombie, Graphics* g);
void Zombie_DrawBungeeTarget(Zombie* zombie, Graphics* g);
void Zombie_DrawShadow(Zombie* zombie, Graphics* g);
void ZenGarden_DrawSnailSpeech(GridItem* snail, Graphics* g);
void DrawList_AddBoss(DrawRow* rows, Board* board, int* count, Zombie* boss);
ORIGINAL(0x4225D0, void, DrawList_Part, (DrawRange* middle, DrawRow* first, DrawRow* last, DrawnBefore before), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x422960, void, DrawList_MakeHeap, (DrawRow* first, DrawRow* last, DrawnBefore before), STACK(2) REG(eax, 1) REG(ecx, 0))
ORIGINAL(0x4229D0, void, DrawList_SortHeap, (DrawRow* first, DrawRow* last, DrawnBefore before), STACK(2) REG(eax, 0) REG(ecx, 1))
// By order, then by where the thing lies in memory.
bool DrawRow_IsBefore(const DrawRow* row, const DrawRow* other) {
    if (row->order != other->order) return row->order < other->order;
    return reinterpret_cast<std::uintptr_t>(row->what) < reinterpret_cast<std::uintptr_t>(other->what);
}
inline const DrawnBefore g_drawnBefore = reinterpret_cast<DrawnBefore>(PLACE_OF(0x419B50, DrawRow_IsBefore));
inline int& g_introSlideStart = *reinterpret_cast<int*>(0x7320AC);

namespace {
enum DrawKind {
    kCoin = 0, kShot = 1, kZombie = 2, kZombieShadow = 3, kBungeeTarget = 4, kPlant = 5, kNeed = 6, kMetal = 7, kGlow = 8, kParticles = 9, kAnimation = 10, kIce = 11,
    kTop = 12, kFog = 13, kWeather = 14, kFrontLayer = 15, kScenery = 16, kHouseDoor = 17, kMoney = 18, kShotShadow = 19, kMower = 20, kFadeOut = 21, kBossPart = 22, kGridItem = 23, kSnailSpeech = 24
};
constexpr int kPerRow = 10000, kSceneryOrder = 100000, kIceOrder = 200002, kShadowOrder = 200003, kTargetOrder = 305001, kGardenOrder = 307000, kMetalOrder = 399999;
constexpr int kDoorRoofOrder = 301004, kDoorOrder = 331002, kFogOrder = 500000, kWeatherOrder = 500003, kMoneyOrder = 600000, kTopOrder = 700000, kFrontOrder = 800000, kFadeOrder = 900000;
constexpr int kFewRows = 32;  // these are sorted by putting each in its place

struct DrawList {
    DrawRow rows[2048];
    int count = 0;
    void Add(int kind, int order, void* what) { rows[count++] = {kind, order, what}; }
    void Add(int kind, int order, int number = 0) { Add(kind, order, reinterpret_cast<void*>(static_cast<std::intptr_t>(number))); }
};

// The packets and the sun lie over the lawn while a level is played, under everything while plants are chosen or the level is lost.
int OrderOfFrontLayer(Board* board) {
    constexpr int kPacketAdvice = 62, kBehindAll = kSceneryOrder + 1;
    if (board->frozenFor > 0) return kFrontOrder;
    if (IsOneOf(board->app->state, AppState::Playing, AppState::Lost)) return kBehindAll;
    const Intro& intro = *board->intro;
    if (intro.time > g_introSlideStart + intro.extraTime) return kBehindAll;
    const Lesson lesson = intro.board->lesson;
    return (lesson >= Lesson::TakeShovel && lesson <= Lesson::DigOn) || board->advice == kPacketAdvice ? kBehindAll : kFrontOrder;
}

void Collect(DrawList& list, Board* board) {
    const App& app = *board->app;
    for (Plant& p : Each<Plant>(board)) {
        if (p.carried != 0) continue;
        list.Add(kPlant, p.drawOrder, &p);
        if (app.mode == Mode::Garden && p.pot != -1) list.Add(kNeed, p.place.y + kGardenOrder, &p);
        if ((p.type == PlantKind::MagnetShroom || p.type == PlantKind::GoldMagnet) && Plant_DrawBehind(&p)) list.Add(kMetal, kMetalOrder, &p);
    }
    for (Coin& c : Each<Coin>(board)) list.Add(kCoin, c.drawOrder, &c);
    for (Zombie& z : Each<Zombie>(board)) {
        if (z.type == ZombieKind::Boss) { DrawList_AddBoss(list.rows, board, &list.count, &z); continue; }
        list.Add(kZombie, z.drawOrder, &z);
        if (Zombie_HasShadow(&z)) list.Add(kZombieShadow, kPerRow * z.row + kShadowOrder, &z);
        if (z.type == ZombieKind::Bungee) list.Add(kBungeeTarget, kPerRow * z.row + kTargetOrder, &z);
    }
    for (Projectile& s : Each<Projectile>(board)) {
        list.Add(kShot, s.drawOrder, &s);
        list.Add(kShotShadow, kPerRow * s.row + kShadowOrder, &s);
    }
    for (Mower& m : Each<Mower>(board)) list.Add(kMower, m.order, &m);
    for (Particles* p = nullptr; Board_NextParticleSystem(board, &p);) if (!p->hanging) list.Add(kParticles, *reinterpret_cast<const int*>(p->all + 0x20), p);
    for (Animation* a = nullptr; Board_NextTrailEffect420740(board, &a);) if (!a->hanging) list.Add(kAnimation, a->drawOrder, a);
    for (GridItem& i : Each<GridItem>(board)) {
        list.Add(kGridItem, i.drawOrder, &i);
        if (app.mode == Mode::Garden && i.type == ItemKind::Snail) list.Add(kSnailSpeech, Whole(i.y - 30.0) + kGardenOrder, &i);
    }
    for (int row = 0; row < 6; ++row) if (board->iceTime[row] != 0) list.Add(kIce, kPerRow * row + kIceOrder, row);
    const int frontOrder = OrderOfFrontLayer(board);
    list.Add(kScenery, kSceneryOrder);
    list.Add(kFrontLayer, frontOrder);
    list.Add(kMoney, kMoneyOrder);
    list.Add(kTop, kTopOrder);
    list.Add(kFadeOut, kFadeOrder);
    if (app.state == AppState::Lost) list.Add(kHouseDoor, board->scene == Scene::Roof || board->scene == Scene::RoofNight ? kDoorRoofOrder : kDoorOrder);
    const bool storm = IsStormLevel(app);
    if (!storm && app.mode != Mode::StormyNight && board->scene == Scene::Fog) list.Add(kFog, kFogOrder);
    if (storm || app.mode == Mode::Rain) list.Add(kWeather, kWeatherOrder);
    list.Add(kGlow, board->glow->unused[1], board->glow);
}

// Draws a record of the board on the page moved to its place, if it is to be seen.
template <class T, class Draw> void DrawAtPlace(T* thing, Graphics* g, Draw draw) {
    if (!thing->visible) return;
    MoveBy(g, thing->place.x, thing->place.y);
    draw(thing);
    MoveBack(g, thing->place.x, thing->place.y);
}

void DrawOne(const DrawRow& row, Board* board, Graphics* g) {
    void* const what = row.what;
    const int number = static_cast<int>(reinterpret_cast<std::intptr_t>(what));
    switch (row.kind) {
        case kPlant: return DrawAtPlace(static_cast<Plant*>(what), g, [&](Plant* p) { Plant_Draw(p, g); });
        case kNeed: return DrawAtPlace(static_cast<Plant*>(what), g, [&](Plant* p) { ZenGarden_DrawNeed(board->app->garden, p, g); });
        case kMetal: return DrawAtPlace(static_cast<Plant*>(what), g, [&](Plant* p) { Plant_DrawSeedPacketFace(p, g); });
        case kCoin: return DrawAtPlace(static_cast<Coin*>(what), g, [&](Coin* c) { Coin_Draw(c, g); });
        case kShot: return DrawAtPlace(static_cast<Projectile*>(what), g, [&](Projectile* s) { Projectile_Draw(s, g); });
        case kShotShadow: return DrawAtPlace(static_cast<Projectile*>(what), g, [&](Projectile* s) { Projectile_DrawShadow(s, g); });
        case kZombie: return DrawAtPlace(static_cast<Zombie*>(what), g, [&](Zombie* z) { Zombie_Draw(z, g); });
        case kZombieShadow: return DrawAtPlace(static_cast<Zombie*>(what), g, [&](Zombie* z) { Zombie_DrawShadow(z, g); });
        case kGlow: return DrawAtPlace(static_cast<Glow*>(what), g, [&](Glow* s) { Board_DrawPlantPreview(s, g); });
        case kBossPart:
            if (Zombie* boss = Board_FindBoss(board)) DrawAtPlace(boss, g, [&](Zombie* z) { Boss_DrawPart(z, g, number); });
            return;
        case kBungeeTarget: return Zombie_DrawBungeeTarget(static_cast<Zombie*>(what), g);
        case kMower: return LawnMower_Draw(static_cast<Mower*>(what), g);
        case kGridItem: return GridItem_Draw(static_cast<GridItem*>(what), g);
        case kSnailSpeech: return ZenGarden_DrawSnailSpeech(static_cast<GridItem*>(what), g);
        case kIce: return Board_DrawIce(board, number, g);
        case kParticles: return ParticleSystem_Draw(static_cast<Particles*>(what), g);
        case kAnimation: return Reanim_DrawAll(static_cast<Animation*>(what), g);
        case kMoney: return Board_DrawMoney(board, g);
        case kScenery: return Board_DrawScenery(board, g);
        case kHouseDoor: return Board_DrawHouseDoor(board, g);
        case kFrontLayer: return Board_DrawFrontLayer(board, g);
        case kTop: return Board_DrawTop(board, g);
        case kFog: return Board_DrawFog(board, g);
        case kWeather: return Challenge_DrawWeather(board->challenge, g);
        case kFadeOut: return Board_DrawFadeOut(board, g);
    }
}
}  // namespace

// Few rows: each in its turn goes before all that are drawn after it.
void Board_SortDrawList2(DrawRow* first, DrawRow* last, DrawnBefore before) {
    for (DrawRow* next = first + 1; next != last; ++next) {
        const DrawRow row = *next;
        DrawRow* to = next;
        if (before(&row, first)) for (; to != first; --to) *to = to[-1];
        else for (; before(&row, to - 1); --to) *to = to[-1];
        *to = row;
    }
}
REPLACE_VOID(0x422A60, 0, Board_SortDrawList2, s0, s1, s2)

// Parts the list about a middle, the shorter part first; a list that does not get shorter fast enough goes through a heap.
void Board_SortDrawList(DrawRow* first, DrawRow* last, int patience, DrawnBefore before) {
    while (last - first > kFewRows) {
        if (patience <= 0) {
            DrawList_MakeHeap(first, last, before);
            DrawList_SortHeap(first, last, before);
            return;
        }
        DrawRange middle;
        DrawList_Part(&middle, first, last, before);
        patience = patience / 2 + patience / 2 / 2;
        if (middle.first - first < last - middle.last) {
            Board_SortDrawList(first, middle.first, patience, before);
            first = middle.last;
        } else {
            Board_SortDrawList(middle.last, last, patience, before);
            last = middle.first;
        }
    }
    if (last - first > 1) Board_SortDrawList2(first, last, before);
}
REPLACE_VOID(0x422480, 0, Board_SortDrawList, s0, s1, s2, s3)

void Board_DrawSorted(Board* board, Graphics* g) {
    DrawList list;
    Collect(list, board);
    Board_SortDrawList(list.rows, list.rows + list.count, list.count, g_drawnBefore);
    for (int i = 0; i < list.count; ++i) DrawOne(list.rows[i], board, g);
}
REPLACE_VOID(0x419D50, 8, Board_DrawSorted, s0, s1)

// Nothing is drawn behind the shop and the almanac. The lowest number of pictures a second, measured every ten seconds, is kept.
void Board_Draw(Board* board, Graphics* g) {
    constexpr int kFindDialog = 0x124, kShop = 4, kAlmanac = 3, kMeasured = 10000;
    if (CallVirtual<void*>(board->app, kFindDialog, kShop) || CallVirtual<void*>(board->app, kFindDialog, kAlmanac)) return;
    Graphics_SetLinearBlend(g, true);
    const int now = CallLibrary<int>(reinterpret_cast<void*>(0x6D508C), 0);
    if (board->drawCount == 0 || !board->intro->loaded) {
        board->drawStarted = board->drawMeasured = now;
        board->drawCount = board->drawnTillThen = 1;
    } else if (const int passed = now - board->drawMeasured; passed > kMeasured) {
        const float rate = static_cast<float>((static_cast<double>(board->drawCount - board->drawnTillThen) * 1000.0 + 500.0) / passed);
        if (board->slowestRate > rate) board->slowestRate = rate;
        board->drawnTillThen = board->drawCount;
        board->drawMeasured = now;
    }
    ++board->drawCount;
    Board_DrawSorted(board, g);
}
REPLACE_VOID(0x41E590, 4, Board_Draw, ecx, s0)

namespace {
inline void*& g_pictureGoldCan = *reinterpret_cast<void**>(0x72EFDC);
inline void*& g_pictureGoldCanRing = *reinterpret_cast<void**>(0x72ECBC);
inline void*& g_pictureFertilizer = *reinterpret_cast<void**>(0x72EB80);
inline void*& g_pictureBugSpray = *reinterpret_cast<void**>(0x72EF1C);
inline void*& g_picturePhonograph = *reinterpret_cast<void**>(0x72EEFC);
inline void*& g_pictureGlove = *reinterpret_cast<void**>(0x72F140);
inline void*& g_pictureMoneySign = *reinterpret_cast<void**>(0x72F8C8);
inline void*& g_pictureTreeFood = *reinterpret_cast<void**>(0x72EDD8);
inline void*& g_pictureWheelbarrow = *reinterpret_cast<void**>(0x72F058);
inline void*& g_pictureCannonAim = *reinterpret_cast<void**>(0x72EBD4);

// A plant in the wheelbarrow, smaller the older it is. The places are from the first one's.
void DrawInWheelbarrow(Garden* garden, Graphics* g, PottedPlant* potted, const Shift& small, const Shift& medium, const Shift& large) {
    constexpr int kSmall = 1, kMedium = 2;
    const Shift& at = potted->age == kSmall ? small : potted->age == kMedium ? medium : large;
    const float scale = potted->age == kSmall ? 0.6f : potted->age == kMedium ? 0.5f : 0.4f;
    ZenGarden_DrawPottedPlant(garden, g, static_cast<float>(at.x), static_cast<float>(at.y), potted, scale, true);
}
}  // namespace

// What the hand holds, on a page moved to the pointer.
void Hand_Draw(Hand* hand, Graphics* g) {
    enum { kPacket = 1, kCoinPacket = 2, kGardenPlant = 3, kUsablePacket = 4, kFromWheelbarrow = 5, kShovel = 6, kHammer = 7, kCannon = 8, kWateringCan = 9, kFertilizer = 10, kBugSpray = 11,
        kPhonograph = 12, kChocolate = 13, kGlove = 14, kMoneySign = 15, kWheelbarrow = 16, kTreeFood = 17 };
    App* const app = hand->app;
    Board* const board = hand->board;
    const auto draw = [g](void* picture, int x, int y) { Graphics_DrawImage(g, picture, x, y); };
    const auto drawPotted = [&](PottedPlant* potted) {
        const bool ownPlace = board->scene == Scene::MushroomGarden || board->scene == Scene::Aquarium;
        ZenGarden_DrawPottedPlant(app->garden, g, ownPlace ? -10.0f : -22.0f, ownPlace ? -10.0f : -38.0f, potted, 1, !ownPlace);
    };
    switch (hand->holds) {
        case Holds::Shovel: return draw(g_pictureShovel, 10, -30);
        case Holds::WateringCan:
            if (app->player->bought[wares::kGoldenCan] == 0) return draw(g_pictureWateringCan, -3, 12);
            draw(g_pictureGoldCanRing, -62, -37);
            return draw(g_pictureGoldCan, -3, 12);
        case Holds::Fertilizer: return draw(g_pictureFertilizer, -15, 0);
        case Holds::BugSpray: return draw(g_pictureBugSpray, -9, -1);
        case Holds::Phonograph: return draw(g_picturePhonograph, -17, 10);
        case Holds::Chocolate: return draw(g_pictureChocolate, -2, -8);
        case Holds::Glove: return draw(g_pictureGlove, -17, 15);
        case Holds::MoneySign: return draw(g_pictureMoneySign, -17, -10);
        case Holds::TreeFood: return draw(g_pictureTreeFood, -15, 0);
        case Holds::Wheelbarrow:
            if (PottedPlant* potted = ZenGarden_InWheelbarrow(app->garden)) {
                draw(g_pictureWheelbarrow, -20, -23);
                DrawInWheelbarrow(app->garden, g, potted, {10, -35}, {15, -25}, {21, -15});
            } else draw(g_pictureWheelbarrow, -20, -30);
            return;
        case Holds::GardenPlant: return drawPotted(&app->player->pots[board->plants.block[hand->gardenPlant & 0xFFFF].pot]);
        case Holds::BarrowPlant: return drawPotted(ZenGarden_InWheelbarrow(app->garden));
        case Holds::Hammer: return Reanim_DrawAll(&app->effects->animations->block[hand->hammer & 0xFFFF], g);
        case Holds::CannonAim: {
            constexpr int kLawnTop = 80;
            Hit hit;
            Board_HitTest(board, board->pointerX, board->pointerY, &hit);
            if (hit.kind == 0 && board->pointerY >= kLawnTop) Graphics_DrawImageCel(g, g_pictureCannonAim, -11, 7, 0);
            return;
        }
        case Holds::Packet: case Holds::LyingPacket: case Holds::UsablePacket: {
            float x = -10, y = static_cast<float>(static_cast<double>(Plant_DrawOffset(nullptr, hand->type, board, -1, -1)) - 10.0);
            if (hand->type == PlantKind::CoffeeBean || hand->type == PlantKind::GraveBuster) y = static_cast<float>(y + 30.0);
            y = static_cast<float>(y - 15.0);
            if (IsZombiePuzzle(*app)) {
                x = -65;
                y = static_cast<float>(y - 70.0);
            }
            return PlantImage_Draw(g, hand->type, x, y, hand->copied, 0);
        }
    }
}
REPLACE_VOID(0x43CB10, 4, Hand_Draw, eax, s0)

// The button of the wheelbarrow with the plant that is in it.
void Board_DrawHeldGardenTool(Board* board, Graphics* g, int top) {
    constexpr int kFirstTool = 6, kLastTool = 15, kNotCounted = 14, kWheelbarrow = 13, kNarrower = 30, kToolWidth = 70, kInWheelbarrow = 2, kLessonState = 8;
    Rect place;
    Board_HasShovel(board, &place);
    int x = place.x;
    if (board->app->mode != Mode::Tree) {
        bool all = true;
        for (int tool = kFirstTool; tool <= kLastTool; ++tool) if (tool != kNotCounted && !Board_ToolUnlocked(board, tool)) all = false;
        x = all ? 0 : kNarrower;
        for (int tool = kFirstTool; tool < kWheelbarrow; ++tool) if (Board_ToolUnlocked(board, tool)) x += kToolWidth;
    }
    Player& player = *board->app->garden->app->player;
    PottedPlant* potted = nullptr;
    for (int i = 0; i < player.potCount && !potted; ++i) if (player.pots[i].garden == kInWheelbarrow) potted = &player.pots[i];
    const int y = place.y + top;
    if (!potted || board->hand->holds == Holds::BarrowPlant) return Graphics_DrawImage(g, g_pictureWheelbarrow, x - 7, y - 3);
    Graphics_DrawImage(g, g_pictureWheelbarrow, x - 7, board->challenge->state == kLessonState ? y - 3 : y + 4);
    DrawInWheelbarrow(board->app->garden, g, potted, {x + 23, y - 8}, {x + 28, y + 2}, {x + 34, y + 12});
}
REPLACE_VOID(0x41B990, 12, Board_DrawHeldGardenTool, s0, s1, s2)
}  // namespace pvzre

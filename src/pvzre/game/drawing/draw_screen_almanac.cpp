// The pages of the almanac (re/almanac.md); the cards beside them: draw_screen_almanac_cards.cpp.
#include "framework/widgets/widget_records.h"
#include "game_data.h"
#include "game/drawing/draw_screen_almanac.h"

namespace pvzre {
bool App_HasSeed(App* app, PlantKind plant);
int App_SeedsKnown(App* app);
bool Plant_SleepsByDay(PlantKind type);
int Almanac_PlantAt(AlmanacScreen* almanac, int x, int y);
int Almanac_ZombieAt(AlmanacScreen* almanac, int x, int y);
bool Almanac_ZombieKnown(AlmanacScreen* almanac, ZombieKind kind);
void Almanac_DrawPlantCard(AlmanacScreen* almanac, Graphics* g);
void Almanac_DrawZombieCard(AlmanacScreen* almanac, Graphics* g);
void Zombie_DrawShadow(Zombie* zombie, Graphics* g);
struct Graphics; struct PoolEffect; void PoolEffect_Draw(PoolEffect* effect, Graphics* g, bool night);
inline void PoolEffect_Draw(PoolSurface* pool, Graphics* g, bool night) { return Same<void>(static_cast<void (*)(PoolEffect*, Graphics*, bool)>(pvzre::PoolEffect_Draw), pool, g, night); }

namespace {
enum Page { kIndex = 0, kPlants = 1, kZombies = 2 };
constexpr int kPlantPlaces = 49, kZombiePlaces = 26, kGroundX = 521, kGroundY = 107, kZombieGroundX = 518, kZombieGroundY = 110;
struct TextMark { const char* name; void** font; Colour colour; int lineChange, flags; };
inline TextMark (&g_textMarks)[12] = GameVariable<TextMark[12]>(0x72CB48);

Shift PlantCard(int kind) {
    if (kind == static_cast<int>(PlantKind::Imitater)) return {20, 23};
    return {kind % 8 * 52 + 26, kind / 8 * 78 + 92};
}
Shift ZombieCard(int kind) {
    if (kind == static_cast<int>(ZombieKind::Boss)) return {192, 486};
    return {kind % 5 * 85 + 22, kind / 5 * 80 + 86};
}
bool HasPlant(App* app, int kind) { return kind == static_cast<int>(PlantKind::GatlingPea) ? app->player->bought[wares::kFirstPlant] > 0 : App_HasSeed(app, static_cast<PlantKind>(kind)); }

// A piece of water behind the plant, which moves.
void DrawPond(AlmanacScreen* almanac, Graphics* g, bool night) {
    constexpr double kUp = 145;
    if (!App_Is3D(almanac->ownApp)) return;
    Graphics_SetClipRect(g, 475, 0, 397, 500);
    g->y = static_cast<float>(g->y - kUp);
    PoolEffect_Draw(almanac->ownApp->poolSurface, g, night);
    g->y = static_cast<float>(g->y + kUp);
    Graphics_ClearClipRect(g);
}
void DrawGround(AlmanacScreen* almanac, Graphics* g) {
    const PlantKind plant = almanac->plant;
    const auto draw = [&](std::uintptr_t picture) { Graphics_DrawImage(g, PictureAt(picture), kGroundX, kGroundY); };
    if (IsOneOf(plant, PlantKind::LilyPad, PlantKind::TangleKelp, PlantKind::Cattail)) {
        draw(0x72F658);
        DrawPond(almanac, g, false);
    } else if (plant == PlantKind::SeaShroom) {
        draw(0x72EE44);
        DrawPond(almanac, g, true);
    } else if (Plant_SleepsByDay(plant) || IsOneOf(plant, PlantKind::GraveBuster, PlantKind::Plantern)) draw(0x72F2D8);
    else draw(plant == PlantKind::FlowerPot ? 0x72F350 : 0x72F4A4);
}

// The words as far as the slider has moved them; what lies outside of their frame is cut off.
template <class Draw> void DrawMoved(AlmanacScreen* almanac, Graphics* g, Draw draw) {
    AlmanacCardWords& card = WordsOf(almanac);
    GraphicsCopy page(g);
    Graphics_ClipRectOf(&page, &card.words);
    page.y = card.scroll = static_cast<float>(-(card.height * almanac->slider->value / 100.0));
    draw(&page);
}

// Where a zombie stands in its little window, in pixels.
struct Moved { int kind; double x, y; };
constexpr Moved kInWindow[] = {{3, 2, -3}, {1, 2, 10}, {2, 0, 12}, {4, 0, 9}, {7, -15, -1}, {12, 0, 3}, {14, -2, -10}, {18, 0, -3}, {23, 15, 17}, {24, -8, -7}, {20, -4, 3}, {11, -10, 0}, {19, 0, 4}, {22, -24, -1}, {8, 0, 15}, {9, -5, 20}, {13, 0, -8}, {21, 0, -3}};
constexpr Moved kOnCard[] = {{12, -30, 5}, {23, 0, 30}, {7, -10, 0}, {16, 0, -20}, {20, 15, 0}, {22, -10, 0}, {25, -540, -175}};
template <int count> void MoveFor(const Moved (&places)[count], int kind, Graphics& page) {
    for (const Moved& place : places) {
        if (place.kind != kind) continue;
        page.x = static_cast<float>(page.x + place.x);
        page.y = static_cast<float>(page.y + place.y);
    }
}
void DrawWindow(Graphics* g, void*& picture, const Shift& at, bool pointed) {
    Graphics_DrawImage(g, picture, at.x, at.y);
    if (!pointed) return;
    const Colour light{kFull, kFull, kFull, 48};
    Graphics_SetDrawMode(g, kAdded);
    Graphics_SetColor(g, &light);
    Graphics_SetColorizeImages(g, true);
    Graphics_DrawImage(g, picture, at.x, at.y);
    Graphics_SetDrawMode(g, kLaidOver);
    Graphics_SetColorizeImages(g, false);
}
void DrawZombiePlace(AlmanacScreen* almanac, Graphics* g, int kind, bool pointed) {
    const Shift at = ZombieCard(kind);
    if (!Almanac_ZombieKnown(almanac, static_cast<ZombieKind>(kind))) {
        Graphics_DrawImage(g, PictureAt(0x72F250), at.x, at.y);
        return;
    }
    DrawWindow(g, GameVariable<void*>(0x72F1A0), at, pointed);
    GraphicsCopy page(g);
    Graphics_SetClipRect(&page, at.x + 2, at.y + 2, 72, 72);
    MoveBy(&page, at.x + 1, at.y - 6);
    ScaleX(page) = ScaleY(page) = 0.5f;
    MoveFor(kInWindow, kind, page);
    if (kind == static_cast<int>(ZombieKind::Yeti) && IsYetiSecret(almanac->ownApp->player)) {
        const Colour shape{0, 0, 0, 64};
        Graphics_SetColor(&page, &shape);
        Graphics_SetColorizeImages(&page, true);
    }
    constexpr int kPoleVaulterHere = 35;
    const int shown = kind == static_cast<int>(ZombieKind::PoleVaulter) ? kPoleVaulterHere : kind;
    CardPictures* const pictures = static_cast<CardPictures*>(almanac->ownApp->smallPictures);
    if (!pictures->zombies[shown]) pictures->zombies[shown] = AlmanacCard_DrawZombie(shown);
    Image_DrawScaled(pictures->zombies[shown], &page, 0, 0, ScaleX(page), ScaleY(page));
    Graphics_SetColorizeImages(&page, false);
    DrawWindow(g, GameVariable<void*>(0x72F4A0), at, pointed);
}
void DrawShownZombie(Graphics* g, AlmanacScreen* almanac) {
    GraphicsCopy page(g);
    MoveBy(&page, almanac->shownZombie->place.x, almanac->shownZombie->place.y);
    Graphics_SetClipRect(&page, -42, -51, 197, 187);
    MoveFor(kOnCard, static_cast<int>(almanac->shownZombie->type), page);
    if (!IsOneOf(almanac->shownZombie->type, ZombieKind::Bungee, ZombieKind::Boss, ZombieKind::IceMachine, ZombieKind::Catapult)) Zombie_DrawShadow(almanac->shownZombie, &page);
    Zombie_Draw(almanac->shownZombie, &page);
}
// Some words show only to who has more than 31 plants, and never in the trial.
void HideMarkedWords(App* app) {
    constexpr int kMayBeHidden = 2, kSeedsNeeded = 32;
    for (TextMark& mark : g_textMarks) {
        if (!(mark.flags & kMayBeHidden)) continue;
        const bool shown = !App_IsTrial(app) && App_SeedsKnown(app) >= kSeedsNeeded;
        mark.colour.alpha = shown ? kFull : 0;
        mark.lineChange = shown ? 0 : -17;
    }
}
}  // namespace

void Almanac_DrawIndex(AlmanacScreen* almanac, Graphics* g) {
    Graphics_DrawImage(g, PictureAt(0x72F200), 0, 0);
    DrawAbout(g, GameText(0x6EB4A0), PictureAt(0x72F2EC), 400, 60, {220, 220, 220, kFull});
    if (almanac->shownPlant) DrawPlantAt(g, almanac->shownPlant);
    if (almanac->shownZombie) DrawZombieAt(g, almanac->shownZombie);
}
REPLACE_VOID(0x403DA0, 8, Almanac_DrawIndex, s0, s1)

void Almanac_DrawPlants(AlmanacScreen* almanac, Graphics* g) {
    Graphics_DrawImage(g, PictureAt(0x72F728), 0, 0);
    DrawAbout(g, GameText(0x6EB4BC), PictureAt(0x72F138), 400, 48, {213, 159, 43, kFull});
    const int pointed = Almanac_PlantAt(almanac, almanac->ownApp->windows->mouseX, almanac->ownApp->windows->mouseY);
    for (int kind = 0; kind < kPlantPlaces; ++kind) {
        const Shift at = PlantCard(kind);
        if (!HasPlant(almanac->ownApp, kind)) continue;
        if (kind == static_cast<int>(PlantKind::Imitater)) {
            if (pointed == kind) Graphics_DrawImage(g, PictureAt(0x72F230), at.x, at.y);  // twice: lighter
            Graphics_DrawImage(g, PictureAt(0x72F230), at.x, at.y);
            continue;
        }
        SeedPacket_Draw(g, static_cast<float>(at.x), static_cast<float>(at.y), static_cast<PlantKind>(kind), PlantKind::None, 0, kFull, true, false);
        if (pointed == kind) Graphics_DrawImage(g, PictureAt(0x72F868), at.x, at.y);
    }
    DrawGround(almanac, g);
    if (almanac->shownPlant) DrawPlantAt(g, almanac->shownPlant);
    Graphics_DrawImage(g, PictureAt(0x72EF88), 459, 86);
    AlmanacCardWords& card = WordsOf(almanac);
    DrawAbout(g, &card.name, PictureAt(0x72F6FC), 617, 288, g_white);
    void*& font = GameVariable<void*>(0x72F440);
    Text_DrawWrapped(&card.heading, &card.headingPlace, &kInk, g, font, 0, false);
    if (almanac->plant != PlantKind::Imitater) {
        Text_DrawWrapped(&card.cost, &card.costPlace, &g_white, g, font, 0, false);
        Text_DrawWrapped(&card.recharge, &card.rechargePlace, &g_white, g, font, card.rechargeHow, false);
    }
    DrawMoved(almanac, g, [&](Graphics* page) { Text_DrawWrapped(&card.description, &card.words, &kInk, page, font, 0, true); });
}
REPLACE_VOID(0x403F90, 8, Almanac_DrawPlants, s0, s1)

void Almanac_DrawZombies(AlmanacScreen* almanac, Graphics* g) {
    Graphics_DrawImage(g, PictureAt(0x72F278), 0, 0);
    DrawAbout(g, GameText(0x6EB4D8), PictureAt(0x72F760), 400, 54, {0, 196, 0, kFull});
    const int pointed = Almanac_ZombieAt(almanac, almanac->ownApp->windows->mouseX, almanac->ownApp->windows->mouseY);
    for (int kind = 0; kind < kZombiePlaces; ++kind) DrawZombiePlace(almanac, g, kind, pointed == kind);
    Graphics_DrawImage(g, PictureAt(IsOneOf(almanac->shownZombie->type, ZombieKind::IceMachine, ZombieKind::BobsledTeam) ? 0x72F040 : 0x72F4A4), kZombieGroundX, kZombieGroundY);
    if (almanac->shownZombie && !(almanac->shownZombie->type == ZombieKind::Yeti && IsYetiSecret(almanac->ownApp->player))) DrawShownZombie(g, almanac);
    Graphics_DrawImage(g, PictureAt(0x72F878), 455, 78);
    AlmanacCardWords& card = WordsOf(almanac);
    DrawAbout(g, &card.name, PictureAt(0x72F830), 613, 362, {190, kFull, 135, kFull});
    HideMarkedWords(almanac->ownApp);
    void*& font = GameVariable<void*>(0x72F440);
    Text_DrawWrapped(&card.heading, &card.headingPlace, &kInk, g, font, card.how, false);
    DrawMoved(almanac, g, [&](Graphics* page) { card.height = Text_DrawWrapped(&card.description, &card.words, &kInk, page, font, card.how, true); });
}
REPLACE_VOID(0x4046D0, 8, Almanac_DrawZombies, s0, s1)

void AlmanacScreen_Draw(AlmanacScreen* almanac, Graphics* g) {
    Graphics_SetLinearBlend(g, true);
    if (almanac->page == kIndex) Almanac_DrawIndex(almanac, g);
    else if (almanac->page == kPlants) {
        if (!almanac->card.placed) Almanac_DrawPlantCard(almanac, g);
        Almanac_DrawPlants(almanac, g);
    } else if (almanac->page == kZombies) {
        if (!almanac->card.placed) Almanac_DrawZombieCard(almanac, g);
        Almanac_DrawZombies(almanac, g);
    }
    for (Zombie* zombie : almanac->moreZombies) {
        if (!zombie) break;
        DrawZombieAt(g, zombie);
    }
    Button_Draw(almanac->close, g);
    Button_Draw(almanac->index, g);
    Button_Draw(almanac->plants, g);
    Button_Draw(almanac->zombies, g);
}
REPLACE_VOID(0x4051A0, 4, AlmanacScreen_Draw, ecx, s0)
}  // namespace pvzre

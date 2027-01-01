// The almanac: which cards are there, what the pointer is over, the plant and zombie shown (re/almanac.md).
#include "framework/tables/widget_tables.h"
#include "framework/widgets/widget_records.h"
#include "framework/library.h"
#include "game/app/app_originals.h"

namespace pvzre {
bool App_CloseAlmanac(App* app);
bool App_HasSeed(App* app, PlantKind plant);
void Almanac_MakePlantPicture(AlmanacScreen* almanac);
void Almanac_MakeZombiePicture(AlmanacScreen* almanac);

namespace {
enum Page { kIndex = 0, kPlants = 1, kZombies = 2 };
constexpr int kPlantCards = 49, kZombieCards = 26, kNone = -1, kShownWave = -3;
struct Place { int x, y, width, height; };
bool Inside(const Place& place, int x, int y) { return x >= place.x && y >= place.y && x < place.x + place.width && y < place.y + place.height; }
Place PlantCard(int kind) {
    if (kind == static_cast<int>(PlantKind::Imitater)) return {20, 23, 36, 46};
    return {kind % 8 * 52 + 26, kind / 8 * 78 + 92, 50, 70};
}
Place ZombieCard(int kind) {
    if (kind == static_cast<int>(ZombieKind::Boss)) return {192, 486, 76, 76};
    return {kind % 5 * 85 + 22, kind / 5 * 80 + 86, 76, 76};
}
bool HasPlant(App* app, int kind) { return kind == static_cast<int>(PlantKind::GatlingPea) ? app->player->bought[wares::kFirstPlant] > 0 : App_HasSeed(app, static_cast<PlantKind>(kind)); }
bool Clicked(const Button* button) { return button->pointed && !button->disabled && !button->hidden; }
void Resize(void* widget, int x, int y, int width, int height) { CallVirtual(widget, &WidgetTable::Resize, x, y, width, height); }
void SlideTo(AlmanacSlider* slider, double value) { CallVirtual(slider, &ScrollbarTable::SetValue, value); }
constexpr int kLoosePlant = sizeof(Plant) - sizeof(int), kLooseZombie = sizeof(Zombie) - sizeof(int);  // without the number that only a record in a list has behind it
void FreeZombie(Zombie*& zombie) {
    Zombie_Remove(zombie);
    Zombie_FreeWithAttachment(zombie);
    Library_Delete(zombie);
    zombie = nullptr;
}
void NewPlant(AlmanacScreen* almanac, PlantKind kind, int x, int y) {
    Plant* const plant = almanac->shownPlant = Plant_ConstructEmpty(static_cast<Plant*>(Library_New(kLoosePlant)));
    plant->board = nullptr;
    plant->onBoard = false;
    Plant_Initialise(plant, 0, 0, kind, PlantKind::None);
    plant->place.x = x;
    plant->place.y = y;
}
void NewZombie(AlmanacScreen* almanac, ZombieKind kind, float x, float y) {
    Zombie* const zombie = almanac->shownZombie = Zombie_Construct(static_cast<Zombie*>(Library_New(kLooseZombie)));
    zombie->board = nullptr;
    Zombie_Initialise(zombie, 0, kind, false, nullptr, kShownWave);
    zombie->x = x;
    zombie->y = y;
}
bool SeenEnough(const Player* player, ZombieKind kind) { return player->level > g_zombieRows[static_cast<int>(kind)].firstLevel; }
}  // namespace

// Whether a zombie's card has its name and words.
bool Almanac_ZombieReadable(AlmanacScreen* almanac, ZombieKind kind) {
    const Player* const player = almanac->ownApp->player;
    const int from = g_zombieRows[static_cast<int>(kind)].firstLevel;
    if (kind == ZombieKind::Yeti) {
        if (!HasFinished(player) || (player->finished < 2 && player->level < g_zombieRows[static_cast<int>(ZombieKind::Yeti)].firstLevel)) return false;
        if (player->finished >= 2) return true;
    } else if (HasFinished(player)) return true;
    return player->level != from ? player->level > from : g_zombiesMet[static_cast<int>(kind)];
}
REPLACE(0x4054C0, 0, Almanac_ZombieReadable, eax, ecx)

// Whether a zombie has a card at all.
bool Almanac_ZombieKnown(AlmanacScreen* almanac, ZombieKind kind) {
    App* const app = almanac->ownApp;
    const Player* const player = app->player;
    if (App_IsTrial(app) && kind > ZombieKind::Snorkel) return false;
    if (kind == ZombieKind::Yeti) return HasFinished(player) || SeenEnough(player, kind);
    if (kind > ZombieKind::Boss) return false;
    if (HasFinished(player) || SeenEnough(player, kind)) return true;
    if (player->level < g_zombieRows[static_cast<int>(kind)].firstLevel) return false;
    return !IsOneOf(kind, ZombieKind::Imp, ZombieKind::BobsledTeam, ZombieKind::BackupDancer) || g_zombiesMet[static_cast<int>(kind)];
}
REPLACE(0x4053C0, 0, Almanac_ZombieKnown, eax, edi)

int Almanac_PlantAt(AlmanacScreen* almanac, int x, int y) {
    if (!almanac->takesMouse || almanac->page != kPlants) return kNone;
    for (int kind = 0; kind < kPlantCards; ++kind) if (HasPlant(almanac->ownApp, kind) && Inside(PlantCard(kind), x, y)) return kind;
    return kNone;
}
REPLACE(0x4052F0, 8, Almanac_PlantAt, ebx, s0, s1)

int Almanac_ZombieAt(AlmanacScreen* almanac, int x, int y) {
    if (!almanac->takesMouse || almanac->page != kZombies) return kNone;
    for (int kind = 0; kind < kZombieCards; ++kind) if (Almanac_ZombieKnown(almanac, static_cast<ZombieKind>(kind)) && Inside(ZombieCard(kind), x, y)) return kind;
    return kNone;
}
REPLACE(0x405540, 4, Almanac_ZombieAt, s0, ebx, esi)

void Almanac_FreePictures(AlmanacScreen* almanac) {
    if (almanac->shownPlant) {
        Plant_Remove(almanac->shownPlant);
        Library_Delete(almanac->shownPlant);
        almanac->shownPlant = nullptr;
    }
    if (almanac->shownZombie) FreeZombie(almanac->shownZombie);
    for (Zombie*& zombie : almanac->moreZombies) {
        if (!zombie) break;
        FreeZombie(zombie);
    }
}
REPLACE_VOID(0x4026E0, 0, Almanac_FreePictures, eax)

void Almanac_MakePlantPicture(AlmanacScreen* almanac) {
    Almanac_FreePictures(almanac);
    const PlantKind kind = almanac->plant;
    int y = 140;
    if (kind == PlantKind::TallNut) y = 158;
    if (kind == PlantKind::FlowerPot) y -= 20;
    if (kind == PlantKind::CoffeeBean) y += 20;
    if (kind == PlantKind::GraveBuster) y += 55;
    NewPlant(almanac, kind, kind == PlantKind::CobCannon ? 538 : 578, y);
    almanac->card.placed = false;
}
REPLACE_VOID(0x4027E0, 0, Almanac_MakePlantPicture, esi)

void Almanac_MakeZombiePicture(AlmanacScreen* almanac) {
    Almanac_FreePictures(almanac);
    NewZombie(almanac, almanac->zombie, 559, 175);
    almanac->card.placed = false;
}
REPLACE_VOID(0x4035A0, 0, Almanac_MakeZombiePicture, esi)

// To another page. The index shows a sunflower and an ordinary zombie.
void Almanac_MakePictures(AlmanacScreen* almanac, int page) {
    almanac->page = page;
    Almanac_FreePictures(almanac);
    if (almanac->page == kIndex) {
        NewPlant(almanac, PlantKind::Sunflower, 167, 225);
        NewZombie(almanac, ZombieKind::Ordinary, 535, 215);
        almanac->index->hidden = true;
        almanac->plants->hidden = false;
        almanac->zombies->hidden = false;
        CallVirtual(almanac->slider, &WidgetTable::SetVisible, false);  // not shown
        SlideTo(almanac->slider, 0);
        almanac->card.scroll = 0;
        return;
    }
    if (almanac->page == kPlants) Almanac_MakePlantPicture(almanac);
    else if (almanac->page == kZombies) Almanac_MakeZombiePicture(almanac);
    else return;
    almanac->index->hidden = false;
    almanac->plants->hidden = true;
    almanac->zombies->hidden = true;
}
REPLACE_VOID(0x403AE0, 0, Almanac_MakePictures, ecx, eax)

void AlmanacScreen_Added(AlmanacScreen* almanac, void* manager) {
    WidgetContainer_AddedToManager(AsWidget(almanac), AsManager(manager));
    CallVirtual(almanac, &ContainerTable::AddWidget, almanac->slider);
}
REPLACE_VOID(0x402780, 4, AlmanacScreen_Added, ecx, s0)

void AlmanacScreen_Removed(AlmanacScreen* almanac, void* manager) {
    BaseDialog_Removed(almanac, manager);
    Almanac_FreePictures(almanac);
    CallVirtual(almanac, &ContainerTable::RemoveWidget, almanac->slider);
}
REPLACE_VOID(0x4027B0, 4, AlmanacScreen_Removed, ecx, s0)

void AlmanacScreen_MouseUp(AlmanacScreen* almanac, int x, int y, int clicks) {
    static_cast<void>(x);
    static_cast<void>(y);
    static_cast<void>(clicks);
    if (Clicked(almanac->plants)) Almanac_MakePictures(almanac, kPlants);
    else if (Clicked(almanac->zombies)) Almanac_MakePictures(almanac, kZombies);
    else if (Clicked(almanac->close)) App_CloseAlmanac(almanac->ownApp);
    else if (Clicked(almanac->index)) Almanac_MakePictures(almanac, kIndex);
}
REPLACE_VOID(0x4055E0, 12, AlmanacScreen_MouseUp, ecx, s0, s1, s2)

void AlmanacScreen_MouseDown(AlmanacScreen* almanac, int x, int y, int clicks) {
    static_cast<void>(clicks);
    if (Clicked(almanac->plants) || Clicked(almanac->close) || Clicked(almanac->index)) PlaySample(almanac->ownApp, g_soundTap);
    if (Clicked(almanac->zombies)) PlaySample(almanac->ownApp, g_soundAlmanacZombies);
    const int plant = Almanac_PlantAt(almanac, x, y);
    if (plant != kNone && plant != static_cast<int>(almanac->plant)) {
        almanac->plant = static_cast<PlantKind>(plant);
        Almanac_MakePlantPicture(almanac);
        PlaySample(almanac->ownApp, g_soundTap);
    }
    const int zombie = Almanac_ZombieAt(almanac, x, y);
    if (zombie != kNone && zombie != static_cast<int>(almanac->zombie)) {
        almanac->zombie = static_cast<ZombieKind>(zombie);
        Almanac_MakeZombiePicture(almanac);
        PlaySample(almanac->ownApp, g_soundTap);
    }
}
REPLACE_VOID(0x4056A0, 12, AlmanacScreen_MouseDown, ecx, s0, s1, s2)

void AlmanacScreen_MouseWheel(AlmanacScreen* almanac, int turned) {
    const WidgetManager* const keys = almanac->ownApp->windows;
    AlmanacSlider* const slider = almanac->slider;
    const Rect& words = almanac->card.words;
    if (!slider->visible || !Inside({words.x, words.y, words.width, words.height}, keys->mouseX, keys->mouseY)) return;
    if (turned > 0) SlideTo(slider, slider->value - 5);
    else if (turned < 0) SlideTo(slider, slider->value + 5);
}
REPLACE_VOID(0x4057D0, 4, AlmanacScreen_MouseWheel, ecx, s0)

void AlmanacScreen_Update(AlmanacScreen* almanac) {
    App* const app = almanac->ownApp;
    Button* const buttons[] = {almanac->close, almanac->index, almanac->plants, almanac->zombies};
    for (Button* const button : buttons) Button_UpdateMouse(button);
    if (almanac->shownPlant) Plant_Update(almanac->shownPlant);
    if (almanac->shownZombie) Zombie_Update(almanac->shownZombie);
    for (Zombie* const zombie : almanac->moreZombies) {
        if (!zombie) break;
        Zombie_Update(zombie);
    }
    const int x = app->windows->mouseX, y = app->windows->mouseY;
    const int plant = Almanac_PlantAt(almanac, x, y), zombie = Almanac_ZombieAt(almanac, x, y);
    bool hand = plant != kNone || zombie != kNone;
    for (Button* const button : buttons) hand = hand || Clicked(button);
    App_SetCursor(app, hand);
    ++app->poolSurface->counter;
    CallVirtual(almanac, &ContainerTable::MarkDirty);  // to be drawn
}
REPLACE_VOID(0x403C50, 0, AlmanacScreen_Update, ecx)

int AlmanacSlider_TrackLength(AlmanacSlider* slider) {
    const int length = slider->lying ? slider->place.width : slider->place.height;
    if (slider->buttonLength > 0) return length - 2 * slider->buttonLength;
    return slider->less ? length - 2 * slider->less->place.width : length;
}
REPLACE(0x43D5D0, 0, AlmanacSlider_TrackLength, ecx)

// The two buttons go to the ends, square unless a length is given.
void AlmanacSlider_Resize(AlmanacSlider* slider, int x, int y, int width, int height) {
    Resize(slider, x, y, width, height);
    const int button = slider->buttonLength > 0 ? slider->buttonLength : slider->lying ? height : width;
    if (slider->lying) {
        Resize(slider->less, 0, 0, button, height);
        Resize(slider->more, width - button, 0, button, height);
        return;
    }
    if (slider->less) Resize(slider->less, 0, 0, width, button);
    if (slider->more) Resize(slider->more, 0, height - button, width, button);
}
REPLACE_VOID(0x43D3F0, 16, AlmanacSlider_Resize, ecx, s0, s1, s2, s3)

// Keeps the value in its range; the slider is off when everything is seen at once.
void AlmanacSlider_ClampValue(AlmanacSlider* slider) {
    const double before = slider->value;
    if (slider->most - slider->seen < slider->value) slider->value = slider->most - slider->seen;
    if (slider->value < 0) slider->value = 0;
    const bool needed = slider->most > slider->seen;
    CallVirtual(slider, &WidgetTable::SetDisabled, !needed);
    if (slider->less) CallVirtual(slider->less, &WidgetTable::SetDisabled, !needed);
    if (slider->more) CallVirtual(slider->more, &WidgetTable::SetDisabled, !needed);
    if (slider->hidesUnneeded) {
        CallVirtual(slider, &WidgetTable::SetVisible, needed);
        if (slider->less) CallVirtual(slider->more, &WidgetTable::SetVisible, needed);  // the original asks for one and shows the other
        if (slider->more) CallVirtual(slider->less, &WidgetTable::SetVisible, needed);
    }
    if (slider->value != before) CallVirtual(slider->listener, &ScrollListenerTable::ScrollPosition, slider->number, slider->value);
}
REPLACE_VOID(0x43D4A0, 0, AlmanacSlider_ClampValue, ecx)
}  // namespace pvzre

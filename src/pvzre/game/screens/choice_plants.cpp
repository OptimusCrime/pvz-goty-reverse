// The choice of plants before a level: what the neighbour chooses, the look at the lawn, clicks and the words at the pointer (re/seed_choice.md, re/intro.md).
#include "framework/tables/game_tables.h"
#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"
#include "framework/widgets/widget_records.h"
#include "framework/library.h"
#include "game/intro/intro_shared.h"

namespace pvzre {
bool App_HasSeed(App* app, PlantKind plant);
bool App_KnowsAlmanac(App* app);
void App_LeaveToMenu(App* app);
void Board_ClearAdvice(int which, Board* board);
bool Board_HasFog(Board* board);
Zombie* Board_ZombieUnderMouse(Board* board, int x, int y);
bool Button_IsUsable(Button* button);
void Message_Show(Message* message, const Text* text, int style);
void Music_PlayIfOther(Music* music, int tune);
Text* Plant_ToolTipText(Text* result, PlantKind type);
bool SeedChooser_LockedInTrial(SeedChooser* chooser, PlantKind plant);
void SeedChooser_PlaceInChoice(SeedChooser* chooser, PlantKind plant, int* x, int* y);
int SeedChooser_PlantFits(SeedChooser* chooser, PlantKind plant);
void SeedChooser_ReturnPacket(SeedChooser* chooser, SeedPacket* packet);
PlantKind SeedChooser_SeedAt(SeedChooser* chooser, int x, int y);
void SeedChooser_Settle(SeedChooser* chooser, SeedPacket* packet);
void SeedChooser_SlotPlace(SeedChooser* chooser, int slot, int* x, int* y);
void SeedChooser_TakePacket(SeedChooser* chooser, SeedPacket* packet);
bool Seed_NotForNow(PlantKind plant);
void ToolTip_SetBody(ToolTip* tip, const Text* text);
void ToolTip_SetHeading(ToolTip* tip, const Text* text);
void ToolTip_SetWarning(ToolTip* tip, const Text* text);
struct Generator { char state[2500]; };  // a generator of random numbers with a start of its own
struct Random; Random* Random_ConstructSeeded(Random* random, std::uint32_t seed);
inline void Random_ConstructSeeded(Generator* generator, int seed) { return Same<void>(static_cast<Random* (*)(Random*, std::uint32_t)>(pvzre::Random_ConstructSeeded), generator, seed); }
struct Random; int Random_NextBelowPublic(Random* random, std::uint32_t limit);
inline int Random_Below(Generator* generator, int limit) { return Same<int>(Random_NextBelowPublic, generator, limit); }
void* CopySeedDialog_Construct(void* place);
void Widget_MouseDownCounted(Widget* widget, int x, int y, int clicks);

namespace {
constexpr int kPlants = 49, kDavesPlants = 3, kSlotTop = 8, kStreetView = 1180, kBelow = 516, kLooksAtLawn = 1, kPacketWidth = 50, kPacketHeight = 70, kScreenWidth = 800, kScreenHeight = 600;
constexpr int kLookThere = 100, kLookBack = 250, kLookOver = 350, kAdviceClick = 62, kStyleStays = 8, kWarnBlinks = 70, kSleepsByDay = 1, kTuneChoice = 6, kOnlyShown = -2, kYes = 1000;
enum { kRandomButton = 101, kLawnButton = 102 };

bool Owns(App* app, PlantKind plant) { return plant == PlantKind::GatlingPea ? app->player->bought[wares::kFirstPlant] > 0 : App_HasSeed(app, plant); }
// Upgrades, and what is only good for some levels.
bool DaveNeverTakes(PlantKind plant) { return (plant >= PlantKind::GatlingPea && plant <= PlantKind::Imitater) || IsOneOf(plant, PlantKind::UmbrellaLeaf, PlantKind::Blover); }
bool ForbiddenNow(const SeedChooser* chooser, PlantKind plant) { return chooser->app->mode == Mode::LastStand && Seed_NotForNow(plant); }

int SeedOfChoice(const Board* board) {
    const App& app = *board->app;
    const int own = app.player->number + board->seed;
    if (app.mode == Mode::Adventure) return own + app.player->finished * 101 + board->level;
    return own + board->challenge->rounds * 101 + static_cast<int>(app.mode);
}
void Tap(SeedChooser* chooser) { PlaySample(chooser->app, g_soundTap); }

void OpenCopying(SeedChooser* chooser) {
    App* const app = chooser->app;
    if (chooser->chosen == chooser->board->bank->count) return;
    Tap(chooser);
    void* const place = Library_New(sizeof(CopySeedDialog));
    void* const dialog = place ? CopySeedDialog_Construct(place) : nullptr;
    CallVirtual(app, &ProgramTable::AddDialogWithId, static_cast<Dialog*>(dialog)->id, dialog);
    const int width = static_cast<Dialog*>(dialog)->place.width, height = static_cast<Dialog*>(dialog)->place.height;
    CallVirtual(dialog, &WidgetTable::Resize, (kScreenWidth - width) / 2, (kScreenHeight - height) / 2, width, height);
    GiveFocus(app, dialog);
}

// An enemy in the street opens its page of the almanac.
bool ClickStreet(SeedChooser* chooser, int x, int y) {
    App* const app = chooser->app;
    Board* const board = chooser->board;
    const Rect& bank = board->bank->place;
    if (x >= bank.x && x < bank.x + bank.width && y >= bank.y && y < bank.y + bank.height) return false;
    if (Button_IsUsable(app->seedChooser->almanac) || Button_IsUsable(app->seedChooser->store) || !App_KnowsAlmanac(app)) return false;
    const Zombie* const zombie = Board_ZombieUnderMouse(board, x - board->place.x, y - board->place.y);
    if (!zombie || zombie->wave != kOnlyShown || zombie->type == ZombieKind::RedEyedGiant) return false;
    Tap(chooser);
    ShowDialog(GameApp_ShowAlmanacScreen(app, zombie->type));
    Music_PlayIfOther(app->music, kTuneChoice);
    return true;
}

void ClickPacket(SeedChooser* chooser, PlantKind plant) {
    App* const app = chooser->app;
    if (plant == PlantKind::None || ForbiddenNow(chooser, plant)) return;
    if (SeedChooser_LockedInTrial(chooser, plant)) {
        Tap(chooser);
        if (App_AskDialog(app, 48, g_askStoreHeading, g_askFullChoice, g_askFullYes, g_askFullNo, 1) != kYes) return;
        App_ReportIngame(app);
        App_LeaveToMenu(app);
        return;
    }
    SeedPacket& packet = chooser->packets[static_cast<int>(plant)];
    if (packet.state == static_cast<int>(PacketPlace::InBank)) {
        if (packet.davesChoice) {
            PlaySample(app, g_soundBuzzer);
            chooser->toolTip->blinks = kWarnBlinks;
        } else SeedChooser_ReturnPacket(chooser, &packet);
    } else if (packet.state == static_cast<int>(PacketPlace::InChoice)) SeedChooser_TakePacket(chooser, &packet);
}

void HideTip(SeedChooser* chooser) {
    chooser->toolTip->shown = false;
    chooser->pointed = PlantKind::None;
}
const char* WarningAbout(SeedChooser* chooser, PlantKind plant) {
    const SeedPacket& packet = chooser->packets[static_cast<int>(plant)];
    const int reasons = SeedChooser_PlantFits(chooser, plant);
    if (ForbiddenNow(chooser, plant)) return g_tipNotNow;
    if (SeedChooser_LockedInTrial(chooser, plant)) return g_tipFullOnly;
    if (packet.state == static_cast<int>(PacketPlace::InBank) && packet.davesChoice) return g_tipDaveWants;
    if (reasons == 0) return g_textNothing;
    return reasons & kSleepsByDay ? g_tipSleeps : g_tipNotUseful;
}
void SetTip(ToolTip* tip, PlantKind plant, PlantKind copied, PlantKind described) {
    { MadeText name; ToolTip_SetHeading(tip, Plant_Name(&name, plant, copied)); }
    { MadeText words; ToolTip_SetBody(tip, Plant_ToolTipText(&words, described)); }
}
}  // namespace

// In a later adventure he chooses three, the same ones each time this level is tried.
void SeedChooser_DaveChooses(SeedChooser* chooser) {
    App* const app = chooser->app;
    Board* const board = chooser->board;
    int weights[kPlants];
    for (int kind = 0; kind < kPlants; ++kind) {
        const PlantKind plant = static_cast<PlantKind>(kind);
        const int reasons = SeedChooser_PlantFits(chooser, plant);
        weights[kind] = Owns(app, plant) && reasons == 0 && !ForbiddenNow(chooser, plant) && !DaveNeverTakes(plant);
    }
    const auto comes = [&](ZombieKind kind) { return board->allowed[static_cast<int>(kind)]; };
    if (comes(ZombieKind::Catapult) || comes(ZombieKind::Bungee)) weights[static_cast<int>(PlantKind::UmbrellaLeaf)] = 1;
    if (comes(ZombieKind::Balloon) || Board_HasFog(board)) weights[static_cast<int>(PlantKind::Blover)] = 1;
    if (IsOneOf(board->scene, Scene::Roof, Scene::RoofNight)) weights[static_cast<int>(PlantKind::Torchwood)] = 0;
    Generator random;
    Random_ConstructSeeded(&random, SeedOfChoice(board));
    int drawn = 0;
    for (int slot = 0; slot < kDavesPlants; ++slot) {
        int sum = 0;
        for (const int weight : weights) sum += weight;
        int left = Random_Below(&random, sum);
        for (int kind = 0; kind < kPlants; ++kind) {
            left -= weights[kind];
            if (left < 0) { drawn = kind; break; }
        }
        weights[drawn] = 0;
        SeedPacket& packet = chooser->packets[drawn];
        packet.y = packet.fromY = packet.toY = kSlotTop;
        packet.x = packet.fromX = packet.toX = Board_SeedSlotX(board, slot);
        packet.slot = slot;
        packet.state = static_cast<int>(PacketPlace::InBank);
        packet.davesChoice = true;
        ++chooser->chosen;
    }
}
REPLACE_VOID(0x492690, 4, SeedChooser_DaveChooses, s0)

// The view goes to the lawn, stays until a click, and comes back; the choice steps aside meanwhile.
void SeedChooser_UpdateViewLawn(SeedChooser* chooser) {
    if (chooser->state != kLooksAtLawn) return;
    Board* const board = chooser->board;
    const int time = ++chooser->stateTime;
    const auto street = [&] { return kStreetView - chooser->app->width; };
    if (time == kLookThere) {
        const OwnText words(g_textClickGoesOn);
        board->adviceShown[kAdviceClick] = true;
        Message_Show(board->message, &words, kStyleStays);
        board->advice = kAdviceClick;
    } else if (time == kLookBack + 1) chooser->stateTime = kLookBack;  // waits for a click
    const int now = chooser->stateTime;
    const auto above = [] { return kBelow - HeightOf(static_cast<const Picture*>(g_pictureChooser)); };
    if (now <= kLookThere) {
        MoveTo(board, -Curve_WholeNumber(0, kLookThere, now, street(), 0, kSmoothCurve), 0);
        MoveTo(chooser, 0, Curve_WholeNumber(0, 40, now, above(), kBelow, kSmoothCurve));
    } else if (now <= kLookBack) {
        MoveTo(board, 0, 0);
        MoveTo(chooser, 0, kBelow);
    } else if (now <= kLookOver) {
        Board_ClearAdvice(kAdviceClick, board);
        MoveTo(board, -Curve_WholeNumber(kLookBack, kLookOver, now, 0, street(), kSmoothCurve), 0);
        MoveTo(chooser, 0, Curve_WholeNumber(kLookOver - 40, kLookOver, now, kBelow, above(), kSmoothCurve));
    } else {
        chooser->state = 0;
        chooser->stateTime = 0;
        chooser->menu->disabled = false;
    }
}
REPLACE_VOID(0x4932D0, 4, SeedChooser_UpdateViewLawn, s0)

void SeedChooser_MouseDown(SeedChooser* chooser, int x, int y, int clicks) {
    Widget_MouseDownCounted(AsWidget(chooser), x, y, clicks);
    if (chooser->inFlight > 0) for (SeedPacket& packet : chooser->packets) SeedChooser_Settle(chooser, &packet);
    if (chooser->state == kLooksAtLawn) {
        if (chooser->stateTime > kLookThere && chooser->stateTime <= kLookBack) chooser->stateTime = kLookBack + 1;
        return;
    }
    const auto over = [](const Button* button) { return button->pointed && !button->disabled && !button->hidden; };
    for (const int number : {kRandomButton, kLawnButton}) {  // these two act at once
        if (!over(number == kRandomButton ? chooser->random : chooser->showLawn)) continue;
        Tap(chooser);
        CallVirtual(chooser, &SeedChooserTable::ButtonReleased, number);
        return;
    }
    if (over(chooser->menu)) PlaySample(chooser->app, g_soundGraveButton);
    for (const Button* const button : {chooser->start, chooser->almanac, chooser->store}) if (over(button)) Tap(chooser);
    if (over(chooser->copying)) {
        OpenCopying(chooser);
        return;
    }
    if (!ClickStreet(chooser, x, y)) ClickPacket(chooser, SeedChooser_SeedAt(chooser, x, y));
}
REPLACE_VOID(0x494DC0, 12, SeedChooser_MouseDown, ecx, s0, s1, s2)

void SeedChooser_UpdateToolTip(SeedChooser* chooser) {
    App* const app = chooser->app;
    ToolTip* const tip = chooser->toolTip;
    if (!app->windows->mouseInside || !app->active || CallVirtual(app, &ProgramTable::GetDialogCount) > 0 || chooser->state == kLooksAtLawn) return HideTip(chooser);
    if (chooser->inFlight > 0) return;
    if (Button_IsUsable(chooser->copying) && chooser->takesMouse) {
        { MadeText words; ToolTip_SetBody(tip, Plant_ToolTipText(&words, PlantKind::Imitater)); }
        { MadeText name; ToolTip_SetHeading(tip, Plant_Name(&name, PlantKind::Imitater, PlantKind::None)); }
        { const OwnText nothing(g_textNothing); ToolTip_SetWarning(tip, &nothing); }
        tip->x = (kPacketWidth - tip->width) / 2 + chooser->copying->place.x;
        tip->y = chooser->copying->place.y - tip->height;
        tip->shown = true;
        return;
    }
    const PlantKind plant = SeedChooser_SeedAt(chooser, chooser->pointerX, chooser->pointerY);
    if (plant == PlantKind::None) return HideTip(chooser);
    if (plant == chooser->pointed) return;
    HideTip(chooser);
    { const OwnText warning(WarningAbout(chooser, plant)); ToolTip_SetWarning(tip, &warning); }
    const SeedPacket& packet = chooser->packets[static_cast<int>(plant)];
    if (plant == PlantKind::Imitater) SetTip(tip, plant, packet.copied, packet.copied);
    else SetTip(tip, plant, PlantKind::None, plant);
    int x, y;
    if (packet.state == static_cast<int>(PacketPlace::InBank)) SeedChooser_SlotPlace(chooser, packet.slot, &x, &y);
    else SeedChooser_PlaceInChoice(chooser, plant, &x, &y);
    const int middle = (kPacketWidth - tip->width) / 2 + x, most = kScreenWidth - tip->width;
    tip->x = middle <= 0 ? 0 : middle < most ? middle : most;
    tip->y = y + kPacketHeight;
    tip->shown = true;
    chooser->pointed = plant;
}
REPLACE_VOID(0x4947B0, 4, SeedChooser_UpdateToolTip, s0)
}  // namespace pvzre

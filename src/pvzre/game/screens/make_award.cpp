// The screen after a level, with what was won or a note from the zombies: made and ended (re/screens.md).
#include "framework/containers/container_functions.h"
#include "framework/library.h"
#include "game/screens/make_shared.h"

namespace pvzre {
struct RisingPart { int which, from, until, stops, starts, now; };  // an achievement comes up from below between two times
bool Achievements_Unlock(const int* which, App* app, const bool* show);
bool App_AllTrophies(App* app);
bool AwardScreen_IsNote(AwardScreen* screen);
void Sound_PlayByNumber(SoundVoices* sounds, int kind);
namespace {
struct RisingParts { void* proxy; int unused[2]; RisingPart *first, *end, *room; };  // the original's growing list
inline void RisingParts_Construct(RisingParts* parts) { return Same<void>(containers::AddressVector_ConstructEmpty, parts); }
inline void RisingParts_Add(RisingParts* parts, const RisingPart* part) { return Same<void>(containers::EntryVector_AddLast, parts, part); }
VARIABLE(Picture*, g_creditsPlay, 0x72ED80)

enum AwardKind { kUsual = 0, kCreditsNote = 1, kHelpNote = 2 };
enum AwardButton { kGoOn = 100, kToMenu = 101 };
constexpr int kAchievements = 21, kFadeIn = 180, kSoundPaper = 0x56, kAdventureWon = 0, kAllTrophies = 1;  // the last two: achievements

StoneButton* Stone(Button* button) { return reinterpret_cast<StoneButton*>(button); }
RisingParts& PartsOf(AwardScreen* screen) { return FieldAt<RisingParts>(screen, 0xC0); }

// Those not seen yet come up one after the other and stop below each other around the middle.
void AddAchievements(AwardScreen* screen) {
    Player* const player = screen->app->player;
    RisingParts& parts = PartsOf(screen);
    const auto count = [&] { return static_cast<int>(parts.end - parts.first); };
    constexpr int kFirstStarts = 150, kEachTakes = 100, kBelow = 750, kMiddle = 284, kApart = 76;
    bool* const reached = player->achievements;
    bool* const seen = player->achievementsNew;
    for (int which = 0; which < kAchievements; ++which) {
        if (!reached[which] || seen[which]) continue;
        seen[which] = true;
        const int from = kFirstStarts + kEachTakes * count();
        const RisingPart part{which, from, from + kEachTakes, 0, kBelow, kBelow};
        RisingParts_Add(&parts, &part);
    }
    if (count() == 0) {
        screen->showsAchievements = false;
        return;
    }
    int y = kMiddle - kApart * count() / 2;
    for (RisingPart* part = parts.first; part != parts.end; ++part, y += kApart) part->stops = y;
    if (player) Player_Save(player);
}

// A note lies on the ground of one of the lawns.
struct NotePictures { std::uint32_t ground, note; };
constexpr std::uint32_t kPaper = 0x6EB68C, kDay = 0x6EB6B8, kNight = 0x6EB704;
void LoadNote(const NotePictures& pictures) {
    LoadPictures(GameText(pictures.ground));
    LoadPictures(GameText(kPaper));
    LoadPictures(GameText(pictures.note));
}
void LoadGroups(const AwardScreen* screen, int level) {
    LoadPictures(GameText(0x6EB65C));
    if (screen->kind == kCreditsNote) return LoadNote({0x6EB674, 0x6EB6A4});
    if (screen->kind == kHelpNote) return LoadNote({kDay, 0x6EB6D0});
    if (screen->app->mode != Mode::Adventure) return;
    switch (level) {
        case 10: return LoadNote({kDay, 0x6EB6EC});
        case 20: return LoadNote({kNight, 0x6EB71C});
        case 30: return LoadNote({kDay, 0x6EB734});
        case 40: return LoadNote({kNight, 0x6EB74C});
        case 50: return LoadNote({kDay, 0x6EB764});
        default: return;
    }
}

StoneButton* NewLarge(AwardScreen* screen, int y) {
    StoneButton* const button = NewStoneButton(kGoOn);
    DressAsStart(button, g_fontStone15, kGold, kGold);
    Put(button, 324, y, 156, 42);
    button->textY = -1;
    button->parent = AsWidget(screen);
    return button;
}
StoneButton* NewToMenu(AwardScreen* screen) {
    StoneButton* const button = NewStoneButton(kToMenu);
    SetLabel(button, GameText(0x6EB780));
    DressAsSmall(button);
    Put(button, 677, 16, 111, 26);
    button->parent = AsWidget(screen);
    button->textY = 1;
    return button;
}
void DressForCredits(StoneButton* button) {
    SetLabel(button, GameText(0x6EB79C));
    button->pictureDisabled = button->bright = nullptr;
    Dress(button, {g_creditsPlay, nullptr, nullptr}, g_fontHouse20, kWhite, kGold);
    Put(button, 325, 505, 190, 73);
    button->textX = 33;
    button->textY = button->pictureX = -2;
    button->pictureY = 8;
}
// What the large button says; the small one goes where the large one leads to the menu anyway.
void NameButtons(AwardScreen* screen, int level, bool achievements) {
    constexpr std::uint32_t kMenu = 0x6EB7AC, kContinue = 0x6EB7C0, kSeeAlmanac = 0x6EB7D4, kNextLevel = 0x6EB7EC;
    StoneButton* const goOn = Stone(screen->start);
    App* const app = screen->app;
    if (screen->kind == kCreditsNote) return DressForCredits(goOn);
    if (screen->kind == kHelpNote || app->mode != Mode::Adventure) {
        SetLabel(goOn, GameText(kMenu));
        return Hide(Stone(screen->menu));
    }
    if (level == 1 && HasFinished(app->player)) {
        const int which = kAdventureWon;
        Achievements_Unlock(&which, app, &achievements);
        SetLabel(goOn, GameText(kContinue));
        return Hide(Stone(screen->menu));
    }
    SetLabel(goOn, GameText(level == 15 ? kSeeAlmanac : IsOneOf(level, 25, 35, 45) ? kContinue : kNextLevel));
}
}  // namespace

void* AwardScreen_Construct(void* place, App* app, int kind, bool achievements) {
    AwardScreen* const screen = static_cast<AwardScreen*>(place);
    Widget_Construct(AsWidget(screen));
    SetTable(screen, table::kAward);
    RisingParts_Construct(&PartsOf(screen));
    screen->app = app;
    AsWidget(screen)->cutsToSize = false;
    screen->fade = kFadeIn;
    screen->kind = kind;
    screen->showsAchievements = achievements;
    screen->time = 0;
    if (achievements) {
        LoadPictures(GameText(0x6EB640));
        AddAchievements(screen);
    }
    const int level = app->player->level;
    LoadGroups(screen, level);

    screen->start = reinterpret_cast<Button*>(NewLarge(screen, 500));
    StoneButton* const next = NewLarge(screen, 515);  // under the achievements
    screen->next = reinterpret_cast<Button*>(next);
    Hide(next);
    StoneButton* const toMenu = NewToMenu(screen);
    screen->menu = reinterpret_cast<Button*>(toMenu);
    const bool firstAdventure = app->mode == Mode::Adventure && !HasFinished(app->player);
    if (firstAdventure && level <= 3) Hide(toMenu);
    NameButtons(screen, level, achievements);
    if (app->mode != Mode::Adventure && App_AllTrophies(app)) Achievements_Unlock(&kAllTrophies, app, &achievements);
    if (firstAdventure && level == 25 && App_IsTrial(app) && !app->player->storeKnown) Hide(toMenu);

    if (screen->showsAchievements) {
        screen->hasStart = !Stone(screen->start)->hidden;
        screen->hasMenu = !toMenu->hidden;
        Hide(Stone(screen->start));
        Hide(toMenu);
        SetLabel(next, GameText(0x6EB7C0));
    }
    if (AwardScreen_IsNote(screen)) {
        Music_Stop(app->music);
        Stone(screen->start)->place.y += 20;
        if (!app->mute) Sound_PlayByNumber(app->sounds, kSoundPaper);
    } else PlayUnlessOn(app->music, Tune::Garden);
    return screen;
}
REPLACE(0x407290, 16, AwardScreen_Construct, s0, s1, s2, s3)

void AwardScreen_Destruct(AwardScreen* screen) {
    SetTable(screen, table::kAward);
    for (Button* button : {screen->start, screen->menu, screen->next}) Delete(button);
    RisingParts& parts = PartsOf(screen);
    if (parts.first) Library_Delete(parts.first);
    parts.first = parts.end = parts.room = nullptr;
    Library_Delete(parts.proxy);
    Widget_Destruct(AsWidget(screen));
}
REPLACE_VOID(0x4084B0, 0, AwardScreen_Destruct, ecx)

AwardScreen* AwardScreen_Delete(AwardScreen* screen, int how) { return EndAndFree(screen, how, AwardScreen_Destruct); }
REPLACE(0x408490, 4, AwardScreen_Delete, ecx, s0)
}  // namespace pvzre

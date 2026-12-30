// Achievements: reached, shown over the lawn, and taken over from the service that also keeps them (re/rules.md, re/data_details.md).
// Also the award screen's updates and the music after the credits, small things of the screens.
#include "game/intro/intro_shared.h"
#include "game/object_calls.h"

namespace pvzre {
Text* Achievements_ServiceName(Text* result, int row);
void Message_Show(Message* message, const Text* text, int style);
void Music_PlayIfOther(Music* music, int tune);
int Tune_Handle(Music* music, int copy);
bool Music_LoadFile(const Text* file, Music* music, int copy);

// One of the achievements on the award screen: comes up from below between two times.
struct RisingPart { int which, from, until, stops, starts, now; };

namespace {
constexpr int kNone = -1, kAchievements = 21, kStyleAchieved = 18, kAllGames = 16, kGames = 20, kFirstGameRow = 15, kTuneShop = 7, kMainMusic = 1;

// Null when the game does not run with it.
void* Service(const App* app) { return g_serviceRuns && app->keepsAchievements ? g_achievementService() : nullptr; }

// All small games, survival with five and ten rounds; the endless ones never count.
bool HasWon(const Player* player, Mode mode) {
    if (Between(mode, Mode::SurvivalFirst, Mode::SurvivalNormalLast)) return player->best[static_cast<int>(mode)] >= 5;
    if (Between(mode, Mode::SurvivalHardFirst, Mode::SurvivalHardLast)) return player->best[static_cast<int>(mode)] >= 10;
    if (Between(mode, Mode::SurvivalEndlessFirst, Mode::SurvivalLast) || IsOneOf(mode, Mode::VaseLast, Mode::ZombiePuzzleLast)) return false;
    return player->best[static_cast<int>(mode)] > 0;
}
bool HasWonAllGames(const Player* player) {
    if (!player) return false;
    for (int row = kFirstGameRow; row < kFirstGameRow + kGames; ++row) if (!HasWon(player, g_modeRows[row].mode)) return false;
    return true;
}
}  // namespace

// True when it is a new one.
bool Achievements_Unlock(const int* which, App* app, const bool* show) {
    {
        MadeText name;
        Achievements_ServiceName(&name, *which);
        if (void* const service = Service(app)) {
            CallVirtual<void>(service, kStatisticsReach, Letters(&name));
            CallVirtual<void>(service, kStatisticsKeep);
        }
    }
    Player* const player = app->player;
    if (*which == kNone || !player || player->achievements[*which]) return false;
    player->achievements[*which] = true;
    if (!*show || !app->board) return true;
    player->achievementsNew[*which] = true;
    MadeText words;
    {
        MadeText name, pattern;
        Text_Translate(&name, g_achievementTexts[*which].name);
        Text_Translate(&pattern, g_textAchieved);
        Text_ReplaceName(&words, &pattern, g_wordAchievement, &name);
    }
    Message_Show(app->board->message, &words, kStyleAchieved);
    app->board->advice = kNone;
    PlaySample(app, g_soundAchievement);
    return true;
}
REPLACE(0x45BC00, 8, Achievements_Unlock, ecx, s0, s1)

void Achievements_TakeFromService(Player* player) {
    App* const app = g_newRecordsApp;
    if (!g_serviceRuns || !app->keepsAchievements) return;
    for (int which = 0; which < kAchievements; ++which) {
        MadeText name;
        Achievements_ServiceName(&name, which);
        bool reached = false;
        if (void* const service = Service(app)) CallVirtual<int>(service, kStatisticsIsReached, Letters(&name), &reached);
        if (!player->achievements[which] && reached) player->achievements[which] = player->achievementsNew[which] = true;
    }
    if (HasWonAllGames(app->player)) {
        const int which = kAllGames;
        const bool show = false;
        Achievements_Unlock(&which, app, &show);
    }
    player->achievementsTaken = true;
}
REPLACE_VOID(0x470B40, 4, Achievements_TakeFromService, s0)

void AwardScreen_Update(AwardScreen* screen) {
    Widget_Update(screen);
    App* const app = screen->app;
    if (screen->showsAchievements) {
        ++screen->time;
        for (RisingPart* part = screen->parts; part < screen->partsEnd; ++part)
            if (screen->time >= part->from) part->now = Curve_WholeNumber(part->from, part->until, screen->time, part->starts, part->stops, kSmoothCurve);
        const RisingPart& last = screen->partsEnd[-1];
        if (last.now == last.stops) {
            screen->next->hidden = false;
            screen->next->disabled = false;
        }
    }
    if (CallVirtual<int>(app, kAppDialogCount) > 0) return;  // a dialog is open
    for (Button* const button : {screen->start, screen->menu, screen->next}) Button_UpdateMouse(button);
    const auto over = [](const Button* button) { return button->pointed && !button->disabled && !button->hidden; };
    App_SetCursor(app, over(screen->start) || over(screen->menu));
    CallVirtual<void>(screen, kWidgetMark);  // to be drawn
    if (screen->fade > 0) --screen->fade;
}
REPLACE_VOID(0x409DC0, 0, AwardScreen_Update, ecx)

// The music of the levels again, after the credits had taken its place.
void Music_Reload(Music* music) {
    {
        const OwnText file(g_fileMainMusic);
        if (!Music_LoadFile(&file, music, kMainMusic)) music->off = true;
        else CallLibrary<void>(g_scorePlayer, 0xA8, Tune_Handle(music, kMainMusic), 2, 4);
    }
    Music_PlayIfOther(music, kTuneShop);
}
REPLACE_VOID(0x460B20, 0, Music_Reload, ecx)
}  // namespace pvzre

// The course of the introduction once it runs: the view to the street and back, the bank, new grass, mowers, fog and the starting words (re/intro.md).
#include "framework/tables/widget_tables.h"
#include "game/intro/intro_shared.h"

namespace pvzre {
bool App_IsVasePuzzle(App* app);
Animation* App_AddReanim(App* app, float x, float y, int order, int kind);
Particles* App_AddParticles(App* app, float x, float y, int order, int kind);
Animation* App_GetReanim(App* app, std::uint32_t id);
bool Intro_StartsAtHouse(Intro* intro);
bool Intro_SkipsStreet(Intro* intro);
void Intro_GraveEffects(Intro* intro);
void Intro_AddLevelThings(Intro* intro);
void Intro_PlaceStreetZombies(Intro* intro);
void Intro_GiveShovel(Intro* intro);
void Intro_Finished(Intro* intro, bool skipping);
void CrazyDave_Enter(App* app);
void CrazyDave_Say(App* app, int line);
void CrazyDave_Free(App* app);
void Challenge_PlaceBoss(Challenge* challenge);
void Music_PlayForLevel(Music* music);

namespace {
constexpr int kNoLine = -1, kHouse = 220, kStreetView = 1180, kChoiceBelow = 516, kSodOrder = 400000, kSodSound = 33, kNameStyle = 14, kStep = 10;
constexpr int kPanTime = 1500, kLevelFlash = 6, kFlashTime = 310, kMowerTime = 250, kFogLeft = 200, kReadyWords = 9, kSodDust = 19, kSodRoll = 2;
enum Part { kGrass = 0, kGraves = 1, kWords = 2, kFog = 3, kBoss = 4, kNeighbour = 5, kMowers = 6 };

// Between two times: after the first, up to the second.
struct Span {
    int from, to;
    bool Has(int time) const { return time > from && time <= to; }
    int At(int time, int first, int last, CurveKind curve = kSmoothCurve) const { return Curve_WholeNumber(from, to, time, first, last, curve); }
};

bool HasNoBank(App* app) {
    return IsOneOf(app->mode, Mode::Rain, Mode::Advert, Mode::Credits) || IsHammerLevel(*app) || (app->board && app->mode == Mode::HiddenAnimals) || App_IsVasePuzzle(app)
        || IsOneOf(app->mode, Mode::Garden, Mode::Tree);
}

// In the advert he comes up from below, a little aside.
void NeighbourComes(Intro* intro) {
    App* const app = intro->app;
    CrazyDave_Enter(app);
    if (app->mode != Mode::Advert) return;
    Animation* const body = App_GetReanim(app, app->neighbourAnimation);
    body->rate = 12;
    body->at = 0;
    body->lastTime = -1;
    body->loop = 3;
    body->loops = 0;
    Reanim_SetTrackRange(body, g_partDaveUp, &body->firstFrame, &body->frameCount);
    body->moveX = 150;
    body->moveY = 70;
}

// Level 1 gets one row, level 2 two more, level 4 the last two.
void RollOutGrass(Intro* intro) {
    App* const app = intro->app;
    const auto roll = [&](float x, float y) { App_AddReanim(app, x, y, kSodOrder, kSodRoll); };
    const auto dust = [&](float x, float y) { App_AddParticles(app, x, y, kSodOrder + 1, kSodDust); };
    switch (intro->board->level) {
        case 1: roll(0, 0); dust(35, 348); break;
        case 2: roll(0, -102); roll(0, 111); dust(35, 246); dust(35, 459); break;
        case 4: roll(-3, -198); roll(-3, 203); dust(32, 150); dust(32, 551); break;
        default: break;
    }
}

void MoveView(Intro* intro) {
    App* const app = intro->app;
    Board* const board = intro->board;
    const int time = intro->time, start = intro->extraTime + kPanTime, house = Intro_StartsAtHouse(intro) ? kHouse : 0, street = kStreetView - app->width;
    if (time <= start) MoveTo(board, house, 0);
    const Span there{start, intro->extraTime + g_introPause};
    if (there.Has(intro->time)) MoveTo(board, -there.At(intro->time, -house, street), 0);
    if (Board_PlantsAreChosen(board)) {
        const Span up{intro->extraTime + g_introChoiceUp, intro->extraTime + g_introChoice};
        if (up.Has(intro->time)) {
            MoveTo(app->seedChooser, 0, up.At(intro->time, kChoiceBelow, 0));
            app->seedChooser->menu->place.y = up.At(intro->time, -50, -10);
            app->seedChooser->menu->hidden = false;
        }
        const Span down{intro->extraTime + g_introChoiceDown, intro->extraTime + g_introChoiceGone};
        if (down.Has(intro->time)) {
            MoveTo(app->seedChooser, 0, down.At(intro->time, 0, kChoiceBelow));
            app->seedChooser->menu->disabled = true;
        }
    }
    const Span back{intro->extraTime + g_introBack, intro->extraTime + g_introAtLawn};
    if (intro->time > back.from) MoveTo(board, -back.At(intro->time, street, 0), 0);
}

// Returns when the bank begins to come.
int MoveBank(Intro* intro) {
    Board* const board = intro->board;
    const int* const lasting = intro->lasting;
    int later = 0;
    if (!Board_PlantsAreChosen(board)) later = lasting[kBoss] + lasting[kFog] + lasting[kGraves] + lasting[kGrass] - g_introChoiceUp + g_introAtLawn;
    const Span down{g_introBankDown + later + intro->extraTime, g_introBankThere + later + intro->extraTime};
    if (!HasNoBank(intro->app) && down.Has(intro->time)) {
        const int y = down.At(intro->time, -Image_GetHeight(g_pictureBank), 0);
        board->bank->place.x = g_bankStartX;
        board->bank->place.y = y;
    }
    const Span aside{g_introBankAside + intro->extraTime, g_introBankPlaced + intro->extraTime};
    if (intro->time > aside.from) {
        const int x = aside.At(intro->time, g_bankStartX, 10);
        board->bank->brightness = aside.At(intro->time, 255, 128, 3);
        board->bank->place.x = x;
    }
    return down.from;
}

// The lowest row first.
void MoveMowers(Intro* intro) {
    App* const app = intro->app;
    if (IsSurvival(app->mode) && intro->board->challenge->rounds > 0 && app->state == AppState::Intro) return;
    for (int row = 0; row < 6; ++row) {
        const int start = g_introMowers[row] + intro->lasting[kGraves] + intro->lasting[kGrass] + intro->extraTime;
        if (intro->time <= start) continue;
        for (Mower& mower : Each<Mower>(intro->board)) {
            if (mower.row != row) continue;
            mower.visible = true;
            mower.x = static_cast<float>(Curve_WholeNumber(start, start + kMowerTime, intro->time, -80, -21, kSmoothCurve));
            break;
        }
    }
}
}  // namespace

void Intro_UpdateLawn(Intro* intro) {
    App* const app = intro->app;
    Board* const board = intro->board;
    const int neighbour = intro->extraTime;
    if (neighbour > 0) {
        if (intro->time == g_introNeighbourComes) NeighbourComes(intro);
        if (intro->time == g_introNeighbourTalks && intro->talk != kNoLine) {
            CrazyDave_Say(app, intro->talk);
            intro->talk = kNoLine;
        }
        if (intro->time == g_introNeighbourDone && Intro_SkipsStreet(intro)) intro->time = g_introAtLawn + neighbour;
    }
    MoveView(intro);
    const int bankComes = MoveBank(intro);
    const int* const lasting = intro->lasting;

    if (lasting[kGrass] > 0) {
        const Span grass{g_introSods + intro->extraTime, g_introSodsDone + intro->extraTime};
        board->unused556c = grass.At(intro->time, 0, 1000, 1);
        if (intro->time == grass.from) {
            PlayGroup(*app, kSodSound);
            RollOutGrass(intro);
        }
        if (intro->time == grass.to) Sound_Release(app->sounds, kSodSound);
    }
    if (lasting[kGraves] > 0 && intro->time == lasting[kGrass] + g_introGraves + intro->extraTime) {
        board->gravesRise = true;
        Intro_GraveEffects(intro);
    }
    if (intro->time == g_introBack + neighbour) Intro_AddLevelThings(intro);
    MoveMowers(intro);
    if (board->fogBlownFor > 0 && intro->time > lasting[kGraves] + lasting[kGrass] + g_introFog + intro->extraTime) {
        if (board->fogBlownFor > kFogLeft) board->fogBlownFor = kFogLeft;
        --board->fogBlownFor;
    }
    // A storm lights up the street once, and the lawn again.
    if (IsStormLevel(*app) && (intro->time == neighbour + g_introPause - 1000 || intro->time == neighbour + g_introAtLawn)) {
        board->challenge->state = kLevelFlash;
        board->challenge->stateTime = kFlashTime;
    }
    if (lasting[kBoss] > 0 && intro->time == lasting[kMowers] + g_introReady + intro->extraTime) Challenge_PlaceBoss(board->challenge);
    if (IsBossLevel(*app) && intro->time == bankComes) Music_PlayForLevel(app->music);

    const int words = lasting[kMowers] + lasting[kFog] + lasting[kBoss] + lasting[kGraves] + lasting[kGrass] + g_introReady + intro->extraTime;
    if (lasting[kWords] > 0) {
        if (intro->time == words) {
            App_AddReanim(app, 400, 324, 900000, kReadyWords);
            PlaySample(app, g_soundReady);
            if (!IsBossLevel(*app)) FadeMusic(app, 150);
        }
    } else if (lasting[kWords] == 0 && intro->time == words - 2000 && !IsBossLevel(*app)) FadeMusic(app, 200);
    CallVirtual(app->seedChooser->parent, &ContainerTable::BringToFront, app->seedChooser);  // the choice stays in front of everything
}
REPLACE_VOID(0x43FD50, 4, Intro_UpdateLawn, s0)

// The player does not want to wait: what is still to come happens at once; with plants to choose, only up to the choice.
void Intro_Finish(Intro* intro) {
    App* const app = intro->app;
    Board* const board = intro->board;
    Intro_LoadStep(intro);
    Intro_PlaceStreetZombies(intro);
    if (intro->time < intro->extraTime + g_introPause) {
        intro->time = intro->extraTime + g_introChoice - 2 * kStep;
        if (!Intro_SkipsStreet(intro)) MoveTo(board, app->width - kStreetView, 0);
        Message* const message = board->message;
        if (message->style == kNameStyle) {
            if (message->flyingLetters != -1) {
                const int out = message->letterTime + 101;
                if (message->timeLeft >= out) message->timeLeft = out;
            } else message->timeLeft = 0;
            board->advice = -1;
        }
        if (intro->talk != kNoLine) {
            if (app->neighbour == 0) CrazyDave_Enter(app);
            app->neighbourLine = intro->talk;
        }
        while (app->neighbourLine != kNoLine) Intro_Finished(intro, true);
        if (board->level == 5) {
            for (Plant& plant : Each<Plant>(board)) Plant_Remove(&plant);
            board->challenge->redLine = true;
        }
    }
    CrazyDave_Free(app);
    if (intro->time <= intro->extraTime + g_introBack && Board_PlantsAreChosen(board)) return;
    int end = g_introEnd;
    for (const int part : intro->lasting) end += part;
    intro->time = end - 2 * kStep;
    Intro_AddLevelThings(intro);
    if (IsStormLevel(*app)) board->challenge->stateTime = 0;
    if (IsBossLevel(*app)) Challenge_PlaceBoss(board->challenge);
    if (!HasNoBank(app)) {
        board->bank->place.x = 10;
        board->bank->place.y = 0;
    }
    board->gravesRise = true;
    Intro_GiveShovel(intro);
    if (IsBossLevel(*app)) Music_PlayForLevel(app->music);
    if (board->fogBlownFor > 0) {
        board->fogBlownFor = 0;
        board->fogShift = 0;
    }
    if (board->lesson != Lesson::TakeCan) board->menuButton->hidden = false;
    Sound_Release(app->sounds, kSodSound);
}
REPLACE_VOID(0x43F950, 4, Intro_Finish, s0)
}  // namespace pvzre

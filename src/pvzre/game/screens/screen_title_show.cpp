// The title as it is drawn, and how it goes on (re/startup.md).
#include "replay/seams.h"
#include <cmath>

#include "game/drawing/draw_screens.h"
#include "game/screens/title_shared.h"

namespace pvzre {
float Curve_BetweenF(CurveKind curve, float start, float end, float now, float from, float to);
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);
void Matrix_FromScaleAngle(float* matrix, float x, float y, float angle, float scaleX, float scaleY);
void Image_DrawTransformed(void* picture, Graphics* g, const Rect* part, const float* matrix, const int* clip, const Colour* colour, int mode);
bool Pool_NextAnimation(Pool<Animation>* pool, Animation** at);
void Effects_Update(Effects* effects);
void Music_Reload(Music* music);
Animation* App_AddReanim(App* app, float x, float y, int order, int kind);
void App_CloseMainMenu(App* app);
void App_LeaveTitleToMode(App* app, Mode mode);
void GameApp_ShowCreditScreen(App* app);
struct Program; void SexyAppBase_StartLoadingThread(Program* program);
inline void App_StartLoadingThread(App* app) { return Same<void>(static_cast<void (*)(Program*)>(pvzre::SexyAppBase_StartLoadingThread), app); }

namespace {
VARIABLE(Picture*, g_partnerSign, 0x72F544)
VARIABLE(Picture*, g_makerSign, 0x72F850)
VARIABLE(Picture*, g_titleBehind, 0x72EFC0)
VARIABLE(Picture*, g_gameSign, 0x72F2F8)
VARIABLE(Picture*, g_barEarth, 0x72F6A0)
VARIABLE(Picture*, g_barGrass, 0x72F5E4)
VARIABLE(Picture*, g_shadow, 0x72F574)
VARIABLE(Picture*, g_rolledGrass, 0x72EFD0)
VARIABLE(void*, g_soundFlower, 0x72F274)
VARIABLE(void*, g_soundZombie, 0x72F318)
VARIABLE(void*, g_fontBar, 0x72EC00)
constexpr CurveKind kLinear = 1, kEaseIn = 2, kBounce = 9;
constexpr int kBarX = 240, kBarWidth = 650, kBarHeight = 50;
constexpr int kSignAlone = 200, kSignBefore = 150, kTitleComes = 100;  // updates
constexpr int kDarkens = 50, kChanges = 35;
constexpr int kFast = 100;  // when a letter leads elsewhere

float Narrow(double value) { return static_cast<float>(value); }

struct Tinted {  // the pictures drawn meanwhile are as transparent as this
    explicit Tinted(Graphics* g) : g_(g) { Graphics_SetColorizeImages(g, true); }
    ~Tinted() { Graphics_SetColorizeImages(g_, false); }
    void Show(int alpha) const {
        const Colour colour{kFull, kFull, kFull, alpha};
        Graphics_SetColor(g_, &colour);
    }
private:
    Graphics* g_;
};
void FillBlack(const TitleScreen* title, Graphics* g) {
    Graphics_SetColor(g, &g_black);
    Graphics_FillRect(g, 0, 0, title->place.width, title->place.height);
}
void DrawSign(const TitleScreen* title, Graphics* g, Picture* sign) {
    Graphics_DrawImage(g, sign, (title->place.width - WidthOf(sign)) / 2, (title->place.height - HeightOf(sign)) / 2);
}
Picture* FirstSign() {
    OwnText name(GameText(0x6F997C));
    return App_GetBoolean(g_newRecordsApp, &name, false) ? g_partnerSign : g_makerSign;
}
Picture* SecondSign() { return FirstSign() == g_partnerSign ? g_makerSign : g_partnerSign; }

void DrawFirstSign(const TitleScreen* title, Graphics* g) {
    FillBlack(title, g);
    int alpha = kFull;
    const int whole = title->timeWhole, left = title->timeLeft;
    if (left >= whole - kDarkens) alpha = Curve_WholeNumber(whole, whole - kDarkens, left, 0, kFull, kLinear);
    else if (!title->hasPartner) alpha = Curve_WholeNumber(kDarkens, 0, left, kFull, 0, kLinear);
    const Tinted tinted(g);
    tinted.Show(alpha);
    DrawSign(title, g, FirstSign());
}
void DrawSecondSign(const TitleScreen* title, Graphics* g) {
    FillBlack(title, g);
    const Tinted tinted(g);
    const int whole = title->timeWhole, left = title->timeLeft;
    int alpha;
    if (left >= whole - kChanges) {
        alpha = Curve_WholeNumber(whole, whole - kChanges, left, 0, kFull, kLinear);
        tinted.Show(kFull - alpha);
        DrawSign(title, g, FirstSign());
    } else alpha = Curve_WholeNumber(kChanges, 0, left, kFull, 0, kLinear);
    tinted.Show(alpha);
    DrawSign(title, g, SecondSign());
}

// The grass is laid out by a roll that becomes thinner.
void DrawGrowingBar(const TitleScreen* title, Graphics* g, int top) {
    constexpr float kTurnsFor = 0.94f, kWholeTurn = 6.2831855f;
    constexpr double kRollHalf = 35;
    GraphicsCopy page(g);
    Graphics_ClipRect(&page, kBarX, top, static_cast<int>(title->barNow), HeightOf(g_barGrass));
    Graphics_DrawImage(&page, g_barGrass, kBarX, top);
    const float rolled = Narrow(static_cast<double>(title->barNow) * kTurnsFor);
    const float angle = Narrow(-static_cast<double>(rolled) / 180.0 * kWholeTurn);
    const float scale = Curve_BetweenF(kLinear, 0, title->barFull, title->barNow, 1, 0.5f);
    float matrix[9];
    Matrix_FromScaleAngle(matrix, Narrow(rolled + 251.0), Narrow(kRollHalf - scale * kRollHalf + (top - 3.0)), angle, scale, scale);
    const Rect part{0, 0, WidthOf(g_rolledGrass), HeightOf(g_rolledGrass)};
    Image_DrawTransformed(g_rolledGrass, g, &part, matrix, &g->look[kClipAt], &g_plainWhite, ModeOf(*g));
}
void DrawBar(const TitleScreen* title, Graphics* g) {
    const int top = title->start->place.y - 17;
    Graphics_DrawImage(g, g_barEarth, kBarX + 4, top + 18);
    if (title->barFull > title->barNow) return DrawGrowingBar(title, g, top);
    Graphics_DrawImage(g, g_barGrass, kBarX, top);
    if (title->ready) Graphics_DrawImageF(g, g_shadow, 1000, 0);  // outside the window
}
}  // namespace

void TitleScreen_Draw(TitleScreen* title, Graphics* g) {
    Graphics_SetLinearBlend(g, true);
    if (title->state == TitleState::Black) {
        FillBlack(title, g);
        title->drawn = true;
        return;
    }
    if (title->state == TitleState::FirstSign) return DrawFirstSign(title, g);
    if (title->state == TitleState::SecondSign) return DrawSecondSign(title, g);
    if (!title->picturesLoaded) return FillBlack(title, g);
    Graphics_DrawImage(g, g_titleBehind, 0, 0);
    if (title->needsWords) return;
    const int signY = title->timeLeft > 60 ? Curve_WholeNumber(100, 60, title->timeLeft, -150, 10, kEaseIn) : Curve_WholeNumber(60, 50, title->timeLeft, 10, 15, kBounce);
    Graphics_DrawImage(g, g_gameSign, 50, signY);
    DrawBar(title, g);
    for (Animation* at = nullptr; Pool_NextAnimation(title->app->effects->animations, &at);) Reanim_DrawAll(at, g);
}
REPLACE_VOID(0x49C460, 4, TitleScreen_Draw, ecx, s0)

namespace {
void Enter(TitleScreen* title, TitleState state, int time) {
    title->state = state;
    title->timeWhole = title->timeLeft = time;
}
// The bar begins to grow. How long the rest takes is guessed from what was loaded until now.
void ShowBar(TitleScreen* title, float progress) {
    constexpr float kNothing = 1e-6f, kMostBefore = 0.9f, kShortest = 100, kLongest = 3000;
    title->needsWords = false;
    Hyperlink* const start = title->start;
    Rename(start, GameText(0x6EEA0C));
    CallVirtual<void>(start, slot::SetFont, g_fontBar);
    Put(start, kBarX, kBarWidth, static_cast<int>(title->barFull), kBarHeight);
    start->visible = true;
    float whole = kLongest;
    if (progress > kNothing) whole = Narrow(static_cast<double>(title->updates) / progress);
    float rest = Narrow((1.0 - progress) * whole);
    if (rest <= kShortest) rest = kShortest;
    else if (rest >= kLongest) rest = kLongest;
    title->barSpeed = Narrow(static_cast<double>(title->barFull) / rest);
    title->barFrom = progress < kMostBefore ? progress : kMostBefore;
}
// The bar never stands still and never jumps: it hurries after what is loaded.
void SetSpeed(TitleScreen* title, float share) {
    float hurry = Curve_BetweenF(kLinear, 0, 1, share, 0.0001f, 0.00001f);
    const float behind = Narrow(static_cast<double>(Curve_BetweenF(kEaseIn, 0, 1, share, 0, title->barFull)) - title->barNow);
    if (title->ready) hurry = 0.0001f;
    float speed = Narrow(static_cast<double>(behind) * std::fabs(behind) * hurry + title->barSpeed);
    float least = Curve_BetweenF(kLinear, 0, 1, share, 0.2f, 0.01f), most = 2;
    if (title->app->developer) {
        least = 0;
        most = 100;
    }
    if (least > speed) speed = least;
    else if (speed > most) speed = most;
    title->barSpeed = speed;
    title->progress = share;
}
// Everything is loaded. A letter pressed on the way leads to one of the modes, else a click starts the menu.
void GetReady(TitleScreen* title) {
    App* const app = title->app;
    title->ready = true;
    CallVirtual<void>(title->start, slot::SetDisabled, 0);
    const auto withMenu = [&] {
        constexpr int kTitleDone = 0x1A8;
        CallVirtual<void>(app, kTitleDone);
    };
    const auto pastMenu = [&] { withMenu(); App_CloseMainMenu(app); };
    switch (title->key) {
    case 'Z': return App_LeaveTitleToMode(app, Mode::Garden);
    case 'M': return withMenu();
    case 'S': pastMenu(); return GameApp_ShowChallengeScreen(app, 0);
    case 'C': pastMenu(); return GameApp_ShowChallengeScreen(app, 1);
    case 'P': pastMenu(); return GameApp_ShowChallengeScreen(app, 3);
    case 'U': pastMenu(); return App_StartMode(app, Mode::Advert, false);
    case 'I': pastMenu(); return App_StartMode(app, Mode::Credits, false);
    case 'R': pastMenu(); return GameApp_ShowCreditScreen(app);
    }
    if (app->developer && app->player && title->key != 'T') return App_LeaveTitleToMode(app, Mode::Adventure);
    CallVirtual<void>(title->start, slot::SetVisible, 1);
}
// A flower shoots up where the roll has just passed, at the end a zombie.
void AddGrowth(TitleScreen* title, float before) {
    constexpr int kFlower = 0, kZombie = 1, kStays = 3, kLast = 4, kPlay = 0xD8;
    constexpr float kPlaces[] = {0.11f, 0.32f, 0.54f, 0.72f, 0.906f};
    enum { kScaleX = 0, kMoveX = 2, kScaleY = 4, kMoveY = 5 };
    App* const app = title->app;
    float marks[5];
    for (int i = 0; i < 5; ++i) marks[i] = Narrow(static_cast<double>(title->barFull) * kPlaces[i]);
    for (int i = 0; i < 5; ++i) {
        if (!(before < marks[i]) || title->barNow < marks[i]) continue;
        const float x = Narrow(marks[i] + 225.0);
        Animation* const grown = App_AddReanim(app, x, 511, 0, i == kLast ? kZombie : kFlower);
        grown->loop = kStays;
        grown->rate = 18;
        float* const matrix = grown->matrix;
        if (i == 1 || i == 3) {
            matrix[kScaleX] = -1;
            matrix[kScaleY] = 1;
        } else if (i == 2) {
            matrix[kMoveX] = x;
            matrix[kMoveY] = 506;
            matrix[kScaleX] = 1.1f;
            matrix[kScaleY] = 1.3f;
        } else if (i == kLast) {
            matrix[kMoveX] = Narrow(x - 20.0);
            matrix[kMoveY] = 511;
        }
        CallVirtual<void>(app, kPlay, g_soundFlower);
        if (i == kLast) CallVirtual<void>(app, kPlay, g_soundZombie);
    }
}
void UpdateBar(TitleScreen* title) {
    constexpr int kGetProgress = 0x100;
    App* const app = title->app;
    const float progress = Narrow(CallVirtual<double>(app, kGetProgress));
    if (title->needsWords) ShowBar(title, progress);
    const float share = Narrow((static_cast<double>(progress) - title->barFrom) / (1.0 - title->barFrom));
    Hyperlink* const start = title->start;
    const int left = title->timeLeft, y = left > 10 ? Curve_WholeNumber(60, 10, left, kBarWidth, 534, kEaseIn) : Curve_WholeNumber(10, 0, left, 534, 529, kBounce);
    Put(start, start->place.x, y, static_cast<int>(title->barFull), start->place.height);
    if (left > 0) return;

    Effects_Update(app->effects);
    const float before = title->barNow;
    title->barNow = Narrow(static_cast<double>(before) + title->barSpeed);
    if (!title->ready) {
        const double most = title->barFull * static_cast<double>(0.99f);  // the end only when everything is loaded
        if (title->barNow > most) title->barNow = Narrow(most);
    } else if (title->barNow > title->barFull) {
        Rename(start, GameText(0x6F9994));
        title->barNow = title->barFull;
    }
    if (title->progress + static_cast<double>(0.01f) < share || title->ready) SetSpeed(title, share);
    constexpr int kLoadingEnded = 0x56A;
    if (!title->ready && (g_loadingEnded ? *g_loadingEnded != 0 : FieldAt<bool>(app, kLoadingEnded))) GetReady(title);
    AddGrowth(title, before);
}
}  // namespace

void TitleScreen_Update(TitleScreen* title) {
    Widget_Update(title);
    App* const app = title->app;
    if (FieldAt<bool>(app, 0x365)) return;  // the program ends
    CallVirtual<void>(title, slot::Mark);
    if (!title->drawn) return;
    if (title->state == TitleState::Black) {
        Music_Reload(app->music);
        App_StartLoadingThread(app);
        Enter(title, TitleState::FirstSign, title->hasPartner ? kSignBefore : kSignAlone);
    }
    if (title->key && title->state != TitleState::Title) {
        title->state = TitleState::Title;
        title->timeWhole = 0;
        title->timeLeft = kFast;
    }
    ++title->updates;
    if (title->timeLeft > 0) --title->timeLeft;
    if (title->state == TitleState::FirstSign || title->state == TitleState::SecondSign) {
        if (title->timeLeft) return;
        if (title->state == TitleState::FirstSign && title->hasPartner) return Enter(title, TitleState::SecondSign, kSignAlone);
        return Enter(title, TitleState::Title, kTitleComes);
    }
    if (title->picturesLoaded) UpdateBar(title);
}
REPLACE_VOID(0x49CB20, 0, TitleScreen_Update, ecx)
}  // namespace pvzre

// What the title screen and the credits hear of buttons and keys (re/screens_detail.md).
#include "layout.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/app/app_originals.h"
#include "game/object_calls.h"
#include "game/screens/credits_shared.h"

namespace pvzre {
struct TitleScreen {
    char unknown0[0xa4];
    void* start;                              // 0xa4: the button over the bar
    char unknownA8[0x11];
    bool loaded;                              // 0xb9: a click or a key goes on
    char unknownBA[0x6];
    int lastKey;                              // 0xc0: letters while a player is there already
    char unknownC4[0x18];
    App* app;                                 // 0xdc
    char unknownE0[0x10];
};
static_assert(In32Bits(sizeof(TitleScreen) == 0xf0));
struct TitleButtons {
    char unknown0[0x18];
    bool chosen;                              // 0x18
    char unknown19[0x23];
    App* app;                                 // 0x3c
};
static_assert(In32Bits(sizeof(TitleButtons) == 0x40));  // the part that hears of buttons, 0xA0 into it
struct CreditButtons {
    char unknown0[0x8];
    App* app;                                 // 0x8
};
static_assert(In32Bits(sizeof(CreditButtons) == 0xc));                           // the same of the credits
void Widget_Destruct(Widget* widget);
void App_LeaveToMenu(App* app);
void GameApp_ShowCreditScreen(App* app);
Animation* Attachment_FirstReanim(std::uint32_t* attached);

namespace {
inline constexpr GameTextAt g_partTongue{0x6EE014};
constexpr int kAdd = 0xC, kRemove = 0x10, kTitleDone = 0x1A8, kSetVolume = 0xF0;  // places in tables of functions
constexpr int kReplay = 0, kMenu = 1, kReturn = 13, kEscape = 27, kSpace = 32;
constexpr int kSingerZombie = 0x7B, kTongueEvery = 4, kNotDrawn = -1;

const char* TrackName(const Animation* animation, int track) {
    struct Named { const char* name; void* frames; int count; };
    return static_cast<const Named*>(animation->data->tracks)[track].name;
}
void GoOn(TitleScreen* title) {
    PlaySample(title->app, g_soundTap3);
    CallVirtual<void>(title->app, kTitleDone);
}
void Forget(App* app) {
    void*& credits = FieldAt<void*>(app, 0x87C);
    if (!credits) return;
    CallVirtual<void>(app->keys, kRemove, credits);
    CallVirtual<void>(app, kAppDeleteLater, credits);  // deleted later
    credits = nullptr;
}
}  // namespace

void TitleScreen_Added(TitleScreen* title, WidgetManager* manager) {
    WidgetContainer_AddedToManager(AsWidget(title), AsManager(manager));
    CallVirtual<void>(manager, kAdd, title->start);
}
REPLACE_VOID(0x49D410, 4, TitleScreen_Added, ecx, s0)

void TitleScreen_Removed(TitleScreen* title, WidgetManager* manager) {
    WidgetContainer_RemovedFromManager(AsWidget(title), AsManager(manager));
    CallVirtual<void>(manager, kRemove, title->start);
}
REPLACE_VOID(0x49D440, 4, TitleScreen_Removed, ecx, s0)

void TitleScreen_Destruct(TitleScreen* title) {
    *reinterpret_cast<const void**>(title) = GameAddress(0x6F99A8);  // its own functions, and those that hear of its button
    FieldAt<const void*>(title, 0xA0) = GameAddress(0x6F9AC0);
    if (title->start) CallVirtual<void>(title->start, kDelete, 1);
    Widget_Destruct(AsWidget(title));
}
REPLACE_VOID(0x49C400, 0, TitleScreen_Destruct, ecx)

void* TitleScreen_Delete(TitleScreen* title, int how) {
    TitleScreen_Destruct(title);
    if (how & 1) Library_Delete(title);
    return title;
}
REPLACE(0x49C3E0, 4, TitleScreen_Delete, ecx, s0)

void TitleScreen_ButtonPress(TitleButtons* title, int) { PlaySample(title->app, g_soundTap3); }
REPLACE_VOID(0x49D470, 4, TitleScreen_ButtonPress, ecx, s0)

void TitleScreen_ButtonReleased(TitleButtons* title, int button) {
    if (button == 0) CallVirtual<void>(title->app, kTitleDone);
    else if (button == 1) title->chosen = true;
}
REPLACE_VOID(0x49D490, 4, TitleScreen_ButtonReleased, ecx, s0)

void TitleScreen_MouseDown(TitleScreen* title, int, int, int) { if (title->loaded) GoOn(title); }
REPLACE_VOID(0x49D4C0, 12, TitleScreen_MouseDown, ecx, s0, s1, s2)

void TitleScreen_KeyDown(TitleScreen* title, int key) {
    if (title->loaded) GoOn(title);
    else if (FieldAt<bool>(title->app, 0x915) && title->app->player) title->lastKey = key;
}
REPLACE_VOID(0x49D500, 4, TitleScreen_KeyDown, ecx, s0)

void CreditScreen_Added(CreditScreen* screen, WidgetManager* manager) {
    WidgetContainer_AddedToManager(AsWidget(screen), AsManager(manager));
    for (int i = 0; i < 3; ++i) CallVirtual<void>(screen, kAdd, screen->parts[i]);
}
REPLACE_VOID(0x438020, 4, CreditScreen_Added, ecx, s0)

void CreditScreen_Removed(CreditScreen* screen, WidgetManager* manager) {
    WidgetContainer_RemovedFromManager(AsWidget(screen), AsManager(manager));
    for (int i = 0; i < 3; ++i) CallVirtual<void>(screen, kRemove, screen->parts[i]);
    CallVirtual<void>(screen->app, kSetVolume, screen->volumeBefore);
}
REPLACE_VOID(0x438070, 4, CreditScreen_Removed, ecx, s0)

void CreditScreen_KeyDown(CreditScreen* screen, int key) { if (!screen->halted && (key == kSpace || key == kReturn || key == kEscape)) Credits_Pause(screen); }
REPLACE_VOID(0x43C320, 4, CreditScreen_KeyDown, ecx, s0)

void CreditScreen_ButtonPress(CreditButtons* screen, int button) {
    if (button == kMenu) PlaySample(screen->app, g_soundGraveButton);
    else if (button == kReplay) PlaySample(screen->app, g_soundTap);
}
REPLACE_VOID(0x43C350, 4, CreditScreen_ButtonPress, ecx, s0)

void CreditScreen_ButtonReleased(CreditButtons* screen, int button) {
    if (button != kMenu && button != kReplay) return;
    Forget(screen->app);
    if (button == kMenu) App_LeaveToMenu(screen->app);
    else GameApp_ShowCreditScreen(screen->app);
}
REPLACE_VOID(0x43C390, 4, CreditScreen_ButtonReleased, ecx, s0)

// The singer's tongue is only seen every fourth time; also in what hangs on an animation.
void Credits_UpdateTongue(CreditScreen* screen, Animation* animation, int time) {
    for (int i = 0; i < animation->data->trackCount; ++i) {
        AnimationTrack& track = animation->tracks[i];
        if (animation->kind == kSingerZombie && time % kTongueEvery != 1 && Library_CompareNoCase(TrackName(animation, i), g_partTongue) == 0) track.group = kNotDrawn;
        if (Animation* const hanging = Attachment_FirstReanim(&track.attached)) Credits_UpdateTongue(screen, hanging, i);  // the original gives the number of the track as the time
    }
}
REPLACE_VOID(0x43BD00, 8, Credits_UpdateTongue, ecx, s0, s1)
}  // namespace pvzre

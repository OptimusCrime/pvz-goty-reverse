// What the title screen and the credits hear of buttons and keys (re/screens_detail.md).
#include "framework/tables/program_table.h"
#include "framework/tables/virtual_call.h"
#include "framework/tables/widget_tables.h"
#include "layout.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/app/app_originals.h"
#include "game/screens/credits_shared.h"
#include "game/screens/title_shared.h"

namespace pvzre {
struct TitleButtons; struct CreditButtons;  // the parts that hear of buttons
void Widget_Destruct(Widget* widget);
void App_LeaveToMenu(App* app);
void GameApp_ShowCreditScreen(App* app);
Animation* Attachment_FirstReanim(std::uint32_t* attached);

namespace {
inline constexpr GameTextAt g_partTongue{0x6EE014};
constexpr int kReplay = 0, kMenu = 1, kReturn = 13, kEscape = 27, kSpace = 32;
constexpr int kSingerZombie = 0x7B, kTongueEvery = 4, kNotDrawn = -1;

TitleScreen* ScreenOf(TitleButtons* part) { return reinterpret_cast<TitleScreen*>(reinterpret_cast<char*>(part) - offsetof(TitleScreen, buttonListener)); }
CreditScreen* ScreenOf(CreditButtons* part) { return reinterpret_cast<CreditScreen*>(reinterpret_cast<char*>(part) - offsetof(CreditScreen, buttonListener)); }
const char* TrackName(const Animation* animation, int track) {
    return animation->data->tracks[track].name;
}
void GoOn(TitleScreen* title) {
    PlaySample(title->app, g_soundTap3);
    CallVirtual(title->app, &ProgramTable::LeaveTitle);
}
void Forget(App* app) {
    CreditScreen*& credits = app->credits;
    if (!credits) return;
    CallVirtual(app->windows, &ContainerTable::RemoveWidget, credits);
    CallVirtual(app, &ProgramTable::SafeDeleteWidget, credits);  // deleted later
    credits = nullptr;
}
}  // namespace

void TitleScreen_Added(TitleScreen* title, WidgetManager* manager) {
    WidgetContainer_AddedToManager(AsWidget(title), AsManager(manager));
    CallVirtual(manager, &ContainerTable::AddWidget, title->start);
}
REPLACE_VOID(0x49D410, 4, TitleScreen_Added, ecx, s0)

void TitleScreen_Removed(TitleScreen* title, WidgetManager* manager) {
    WidgetContainer_RemovedFromManager(AsWidget(title), AsManager(manager));
    CallVirtual(manager, &ContainerTable::RemoveWidget, title->start);
}
REPLACE_VOID(0x49D440, 4, TitleScreen_Removed, ecx, s0)

void TitleScreen_Destruct(TitleScreen* title) {
    *reinterpret_cast<const void**>(title) = GameAddress(0x6F99A8);  // its own functions, and those that hear of its button
    title->buttonListener = const_cast<void*>(static_cast<const void*>(GameAddress(0x6F9AC0)));
    if (title->start) CallVirtual(title->start, &DeletableTable::Delete, 1);
    Widget_Destruct(AsWidget(title));
}
REPLACE_VOID(0x49C400, 0, TitleScreen_Destruct, ecx)

void* TitleScreen_Delete(TitleScreen* title, int how) {
    TitleScreen_Destruct(title);
    if (how & 1) Library_Delete(title);
    return title;
}
REPLACE(0x49C3E0, 4, TitleScreen_Delete, ecx, s0)

void TitleScreen_ButtonPress(TitleButtons* part, int) { PlaySample(ScreenOf(part)->app, g_soundTap3); }
REPLACE_VOID(0x49D470, 4, TitleScreen_ButtonPress, ecx, s0)

void TitleScreen_ButtonReleased(TitleButtons* part, int button) {
    TitleScreen* const title = ScreenOf(part);
    if (button == 0) CallVirtual(title->app, &ProgramTable::LeaveTitle);
    else if (button == 1) title->chosen = true;
}
REPLACE_VOID(0x49D490, 4, TitleScreen_ButtonReleased, ecx, s0)

void TitleScreen_MouseDown(TitleScreen* title, int, int, int) { if (title->ready) GoOn(title); }
REPLACE_VOID(0x49D4C0, 12, TitleScreen_MouseDown, ecx, s0, s1, s2)

void TitleScreen_KeyDown(TitleScreen* title, int key) {
    if (title->ready) GoOn(title);
    else if (title->app->developer && title->app->player) title->key = key;
}
REPLACE_VOID(0x49D500, 4, TitleScreen_KeyDown, ecx, s0)

void CreditScreen_Added(CreditScreen* screen, WidgetManager* manager) {
    WidgetContainer_AddedToManager(AsWidget(screen), AsManager(manager));
    for (int i = 0; i < 3; ++i) CallVirtual(screen, &ContainerTable::AddWidget, screen->parts[i]);
}
REPLACE_VOID(0x438020, 4, CreditScreen_Added, ecx, s0)

void CreditScreen_Removed(CreditScreen* screen, WidgetManager* manager) {
    WidgetContainer_RemovedFromManager(AsWidget(screen), AsManager(manager));
    for (int i = 0; i < 3; ++i) CallVirtual(screen, &ContainerTable::RemoveWidget, screen->parts[i]);
    CallVirtual(screen->app, &ProgramTable::SetMusicVolume, screen->volumeBefore);
}
REPLACE_VOID(0x438070, 4, CreditScreen_Removed, ecx, s0)

void CreditScreen_KeyDown(CreditScreen* screen, int key) { if (!screen->halted && (key == kSpace || key == kReturn || key == kEscape)) Credits_Pause(screen); }
REPLACE_VOID(0x43C320, 4, CreditScreen_KeyDown, ecx, s0)

void CreditScreen_ButtonPress(CreditButtons* part, int button) {
    const CreditScreen* const screen = ScreenOf(part);
    if (button == kMenu) PlaySample(screen->app, g_soundGraveButton);
    else if (button == kReplay) PlaySample(screen->app, g_soundTap);
}
REPLACE_VOID(0x43C350, 4, CreditScreen_ButtonPress, ecx, s0)

void CreditScreen_ButtonReleased(CreditButtons* part, int button) {
    const CreditScreen* const screen = ScreenOf(part);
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

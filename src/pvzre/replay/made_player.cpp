// See made_player.h. Places of buttons: re/screens_detail.md, re/seed_choice.md.
#include "replay/made_player.h"

#include <windows.h>
#include <cstdio>
#include <cstring>
#include <deque>
#include <vector>
#include "framework/app/program_record.h"
#include "framework/tables/our_widget_tables.h"
#include "framework/widgets/dialog_record.h"
#include "game/tables/our_dialog_tables.h"
#include "replay/world.h"

namespace pvzre {
namespace {
char g_kind[16]; int g_number = 0, g_updates = 0; std::uint32_t g_random = 1;
int Below(int n) { g_random = g_random * 1664525u + 1013904223u; return static_cast<int>((g_random >> 8) % static_cast<unsigned>(n)); }
bool Chance(int percent) { return Below(100) < percent; }
struct Point { int x, y; };
std::deque<Point> g_clicks;  // still to do
int g_step = 0, g_wait = 0, g_between = 3;  // of the present click; updates until the next idea; updates after each click

// ---- buttons: the window system's lists of widgets
struct Found { Point middle; int number; };
bool IsButton(const Widget* widget) {
#ifdef _M_IX86
    if (widget->table == GameAddress(0x6EE8D0)) return true;  // another table of the original for the same kind
#endif
    return widget->table == kPictureButtonTable || widget->table == kGameButtonTable || widget->table == kCheckboxTable;
}
void Buttons(const WidgetContainer& parent, Point corner, std::vector<Found>& out) {
    const ChainNode<Widget*>* const end = parent.children.end;
    if (!end) return;
    for (const ChainNode<Widget*>* node = end->next; node != end; node = node->next) {
        const Widget& widget = *node->value; const Rect& place = widget.place; const Point p{corner.x + place.x, corner.y + place.y};
        if (!widget.visible) continue;
        if (IsButton(&widget)) out.push_back({{p.x + place.width / 2, p.y + place.height / 2}, static_cast<const ButtonWidget&>(widget).id});
        Buttons(widget, p, out);
    }
}
bool Press(const std::vector<Found>& all, int number) {
    for (auto f = all.rbegin(); f != all.rend(); ++f) if (f->number == number) { g_clicks.push_back(f->middle); return true; }
    return false;
}

// ---- ideas
Point OnLawn() { return {45 + Below(710), 85 + Below(490)}; }
void InMenu(const std::vector<Found>& buttons) {
    constexpr int kAdventure = 100, kGames = 110, kPuzzles = 101, kSurvival = 102;
    g_wait = 60;
    if (!strcmp(g_kind, "level")) Press(buttons, kAdventure);
    else if (!strcmp(g_kind, "menu")) Press(buttons, g_number);
    else Press(buttons, g_number <= 15 ? kGames : g_number <= 50 ? kPuzzles : kSurvival);
}
void InList() {
    const bool wide = g_number <= 15; const int at = g_number - (wide ? 1 : g_number <= 50 ? 16 : 51);
    g_clicks.push_back({38 + 155 * (at % 5) + 52, (wide ? 125 + 145 * (at / 5) : 93 + 119 * (at / 5)) + 57}); g_wait = 80;
}
void ChoosePlants(const Board* board) {
    const int scene = static_cast<int>(board->scene); const bool water = scene == 2 || scene == 3, roof = scene == 4 || scene == 5;
    std::vector<int> kinds{1, 0}; if (water) kinds.push_back(16); if (roof) kinds.push_back(33);  // what the place needs, else the game asks back
    for (int i = 0; i < 6; ++i) kinds.push_back(Chance(70) ? 2 + Below(6) : Below(40));
    for (int k : kinds) g_clicks.push_back({22 + 53 * (k % 8) + 25, 128 + 73 * (k / 8) + 35});
    g_clicks.push_back({154 + 78, 545 + 21}); g_between = 12; g_wait = 60;
}
void InLevel(const Board* board) {
    std::vector<Point> coins;
    for (std::uint32_t i = 0; i < board->coins.used; ++i) {
        const Coin& c = board->coins.block[i];
        if ((c.id >> 16) && !c.gone && !c.collected) coins.push_back({static_cast<int>(c.x) + 25, static_cast<int>(c.y) + 30});
    }
    const int what = Below(100); const Bank* bank = board->bank;
    if (!coins.empty() && what < 45) {
        for (int i = 0; i < 3 && i < static_cast<int>(coins.size()); ++i) { Point p = coins[Below(static_cast<int>(coins.size()))]; if (p.x > 4 && p.x < 791 && p.y > 4 && p.y < 591) g_clicks.push_back(p); }
        g_wait = 3; return;
    }
    if (what < 85 && bank && bank->count > 0) {
        const Packet& p = bank->packets[Below(bank->count)];
        g_clicks.push_back({bank->place.x + p.place.x + 25, bank->place.y + p.place.y + 35}); g_clicks.push_back(OnLawn()); g_wait = Chance(50) ? 10 : 60; return;
    }
    if (what >= 85 && what < 88) { g_clicks.push_back({560 + Below(80), 35}); g_clicks.push_back(OnLawn()); return; }  // the shovel
    if (what < 97) g_clicks.push_back(OnLawn());
    g_wait = !bank || bank->count == 0 ? 15 : Chance(50) ? 20 : 100;
}
void Idea(App* app) {
    constexpr int kYes = 1000;
    g_between = 3; g_wait = 20; std::vector<Found> buttons; Buttons(reinterpret_cast<const WidgetManager*>(app->windows)->root, {0, 0}, buttons);
    if (app->dialogRing.count > 0) {
        if (!(Chance(85) && Press(buttons, kYes)) && !buttons.empty()) g_clicks.push_back(buttons[Below(static_cast<int>(buttons.size()))].middle);
        g_wait = 30;
    } else if (app->title) { g_clicks.push_back({400, 560}); g_wait = 50; }
    else if (app->mainMenu) InMenu(buttons);
    else if (app->challengeScreen) InList();
    else if (app->seedChooser && app->board) ChoosePlants(app->board);
    else if (app->awardScreen) { g_clicks.push_back({402, 536}); g_wait = 40; }
    else if (app->board && (app->state == pvzre::AppState::Playing || !strcmp(g_kind, "menu"))) InLevel(app->board);
    else if (!app->board && !buttons.empty()) g_clicks.push_back(buttons[Below(static_cast<int>(buttons.size()))].middle);
    else g_wait = 40;
}

// ---- the small registry
constexpr LSTATUS kNotThere = ERROR_FILE_NOT_FOUND;
LSTATUS WINAPI ReadValue(HKEY, const char* name, DWORD*, DWORD* type, BYTE* data, DWORD* size) {
    const bool player = !_stricmp(name, "CurUser"); DWORD number = 0;
    if (!_stricmp(name, "SfxVolume") || !_stricmp(name, "MusicVolume")) number = 1;  // hundredths
    else if (_stricmp(name, "ScreenMode") && !player) return kNotThere;
    const void* from = player ? static_cast<const void*>("Made") : &number; const DWORD bytes = player ? 5 : 4;
    if (type) *type = player ? REG_SZ : REG_DWORD;
    if (data && size && *size < bytes) { *size = bytes; return ERROR_MORE_DATA; }
    if (data) memcpy(data, from, bytes);
    if (size) *size = bytes;
    return ERROR_SUCCESS;
}
LSTATUS WINAPI WriteValue(HKEY, const char*, DWORD, DWORD, const BYTE*, DWORD) { return ERROR_SUCCESS; }
LSTATUS WINAPI EraseValue(HKEY, const char*) { return ERROR_SUCCESS; }
}  // namespace

bool MadePlayer_Read(const std::wstring& file) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, file.c_str(), L"rb") || !f) return false;
    const bool good = fscanf_s(f, "%15s %d %d %u", g_kind, static_cast<unsigned>(sizeof g_kind), &g_number, &g_updates, &g_random) == 4; fclose(f);
    return good && (!strcmp(g_kind, "level") || !strcmp(g_kind, "mode") || !strcmp(g_kind, "menu"));
}
bool MadePlayer_Registry() {
    constexpr unsigned kWrite = 0x6D5000, kErase = 0x6D5010, kRead = 0x6D5018;
    return World_Lead(kWrite, reinterpret_cast<void*>(WriteValue)) && World_Lead(kErase, reinterpret_cast<void*>(EraseValue)) && World_Lead(kRead, reinterpret_cast<void*>(ReadValue));
}
void MadePlayer_Update(App* app) {
    const auto& program = *reinterpret_cast<const Program*>(app); const HWND window = static_cast<HWND>(program.window);
    if (!program.loaded || !window) return;
    if (app->updates >= g_updates) { if (g_updates) PostMessageA(window, WM_CLOSE, 0, 0); g_updates = 0; return; }
    if (!g_updates) return;
    if (g_clicks.empty()) { if (--g_wait <= 0) Idea(app); return; }
    // Only inside the window (the seed bank slides in from above): a recording keeps places in 12 bits without a sign, so -44 would come back as 4052.
    constexpr int kWide = 800, kHigh = 600;
    const Point p = g_clicks.front();
    if (g_step == 0 && (p.x < 0 || p.x >= kWide || p.y < 0 || p.y >= kHigh)) { g_clicks.pop_front(); return; }
    const LPARAM at = MAKELPARAM(p.x, p.y); ++g_step;
    if (g_step == 1) PostMessageA(window, WM_MOUSEMOVE, 0, at);
    else if (g_step == 2) PostMessageA(window, WM_LBUTTONDOWN, MK_LBUTTON, at);
    else if (g_step == 3) PostMessageA(window, WM_LBUTTONUP, 0, at);
    else if (g_step >= 3 + g_between) { g_step = 0; g_clicks.pop_front(); }
}
}  // namespace pvzre

// The screen on which the player makes a zombie's face: its parts, colours and steps (re/almanac.md).
#include "game/screens/face_shared.h"
#include "game/screens/face_screen.h"

namespace pvzre {
namespace {
VARIABLE(Picture*, g_itemFrame, 0x72F044)
VARIABLE(Picture*, g_finishPicture, 0x72EEE0)
Picture*& TabPicture(int tab) {
    static constexpr std::uint32_t kPictures[] = {0x72EC74, 0x72ED0C, 0x72F7AC, 0x72F858, 0x72F064, 0x72F054, 0x72F634, 0x72F338, 0x72F2DC};
    return *reinterpret_cast<Picture**>(kPictures[tab]);
}
// The text below the parts or the colours of one kind, with the colour the part has now.
void ShowColours(Zombatar* screen, int kind, int chosen) {
    screen->colours->kind = kind;
    ZombatarColours_SetKind(screen->colours, &chosen);
}
}  // namespace

FacePart* Zombatar_ChosenPart(const int* face, const int* choice) {
    constexpr std::uint32_t kTables[] = {0, 0x7249F0, 0x724540, 0x724BD0, 0x724180, 0x723F00, 0x724770, 0x724E28, 0x725058};
    constexpr int kRow = 40;
    int part = face[kChoices + *choice];
    if (part == kNothing || *choice < 1 || *choice > 8) return nullptr;
    if (part >= 17) part -= static_cast<unsigned>(part) / 17;  // the empty places of the pages do not count
    return reinterpret_cast<FacePart*>(kTables[*choice] + part * kRow);
}
REPLACE(0x533DC0, 0, Zombatar_ChosenPart, ecx, eax)

void Zombatar_SyncColours(Zombatar* screen) {
    constexpr int kNoItems = 3, kNoColours = 4, kPlain = 47;
    const int choice = screen->choice;
    if (!screen->items) return ShowColours(screen, 0, screen->face[choice]);
    if (screen->face[kChoices + choice] == kNothing) return ShowColours(screen, kNoItems, kPlain);
    const int kind = FieldAt<int>(Zombatar_ChosenPart(screen->face, &screen->choice), 0x18);
    if (kind == kNoColours) return ShowColours(screen, kNoColours, kPlain);
    ShowColours(screen, kind, screen->face[choice]);
}
REPLACE_VOID(0x533E90, 0, Zombatar_SyncColours, eax)

int Zombatar_ItemAt(Zombatar* screen, const int* x, const int* y) {
    const int first = (screen->page - 1) * screen->onPage;
    const int inset = screen->inset;
    for (int i = 0; i < screen->onPage && first + i < screen->items; ++i) {
        const ItemPlace& place = screen->places[first + i];
        if (*x >= place.x + inset && *x <= place.x - inset + Picture_Width(g_itemFrame) && *y >= place.y + inset && *y <= place.y - inset + Picture_Height(g_itemFrame)) return first + i;
    }
    return kNothing;
}
REPLACE(0x533CE0, 8, Zombatar_ItemAt, esi, s0, s1)

void Zombatar_NewFace(Zombatar* screen) {
    constexpr int kBackdrop = 8, kFirstBackdrop = 4, kPlain = 47;
    screen->choice = 0;
    screen->items = 0;
    screen->pointed = screen->chosenItem = kNothing;
    screen->page = screen->pages = 1;
    Zombatar_SyncColours(screen);
    screen->onPage = 0;
    for (int i = 0; i < kChoices; ++i) {
        screen->face[kChoices + i] = i == kBackdrop ? kFirstBackdrop : kNothing;
        screen->face[i] = i == kBackdrop ? kPlain : i ? kNothing : 0;
    }
    ShowColours(screen, 0, screen->face[0]);
    const int height = Picture_Height(g_finishPicture);
    StoneButton* const finish = screen->finish;
    constexpr int kResize = 0xC;
    CallVirtual<void>(finish, kResize, 420, 447, Picture_Width(g_finishPicture), height);
    screen->changed = true;
}
REPLACE_VOID(0x5349D0, 0, Zombatar_NewFace, esi)

void Zombatar_DeleteShown(void* faces) {
    Zombatar* const screen = static_cast<Zombatar*>(faces);
    Player* const player = screen->app->player;
    if (!player) return;
    Player_DeleteZombatar(player, &screen->shown);
    if (screen->app->player->madeFaces) {
        if (--screen->shown < 0) screen->shown = 0;
        screen->step = kShowFaces;
    } else {
        screen->step = kMakeFace;
    }
    Zombatar_SetStep(screen, screen->step);
}
REPLACE_VOID(0x535760, 0, Zombatar_DeleteShown, edi)

void Zombatar_MouseMove(Zombatar* screen, int x, int y) {
    if (screen->step == kMakeFace) {
        screen->pointed = Zombatar_ItemAt(screen, &x, &y);
        return App_SetCursor(screen->app, screen->pointed != kNothing);
    }
    if (screen->step != kShowFaces) return;
    const Rect& room = screen->nameRoom;
    screen->nameHeld = x >= room.x && x < room.x + room.width && y >= room.y && y < room.y + room.height;
}
REPLACE_VOID(0x533700, 8, Zombatar_MouseMove, ecx, s0, s1)

void Zombatar_Removed(Zombatar* screen, WidgetManager* manager) {
    WidgetContainer_RemovedFromManager(screen, manager);
    Remove(screen, screen->colours);
}
REPLACE_VOID(0x532F00, 4, Zombatar_Removed, ecx, s0)

void Zombatar_DrawTabs(Zombatar* screen, Graphics* g) {
    static constexpr int kTabOf[] = {0, 5, 3, 6, 2, 1, 4, 7, 8};  // the tabs stand in another order than the choices
    if (screen->choice < 0 || screen->choice >= kChoices) return;
    const int tab = kTabOf[screen->choice];
    const StoneButton* const button = screen->tabs[tab];
    Paper_Picture(g, TabPicture(tab), FieldAt<int>(const_cast<StoneButton*>(button), 0x10), FieldAt<int>(const_cast<StoneButton*>(button), 0x14));
}
REPLACE_VOID(0x533BB0, 0, Zombatar_DrawTabs, eax, ecx)
}  // namespace pvzre

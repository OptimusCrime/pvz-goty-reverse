// The small sign at the pointer (re/board_life.md, re/playing.md). Keys are addresses of the names of texts in the original.
#include "framework/tables/program_table.h"
#include "framework/widgets/widget_records.h"
#include "framework/misc/text_print.h"
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_CanInteract(Board* board);
bool Board_HitTest(Board* board, int x, int y, Hit* hit);
Zombie* Board_ZombieUnderMouse(Board* board, int x, int y);
Rect* Board_HasShovel(Board* board, Rect* place);
Rect* Board_FirstTool(Rect* place, Board* board, int tool);
int Board_PlantCostNow(Board* board, PlantKind type, PlantKind copied);
bool Board_CanPay(Board* board, int cost);
bool Board_HasBelt(Board* board);
bool SeedPacket_HasPlantToUpgrade(Board* board, PlantKind type);
int SeedBank_Under(Bank* bank, int x, int y);

namespace {
constexpr std::uint32_t kEmpty = 0x6EB2E8, kInBrackets = 0x6EB498;
using Setter = void(ToolTip* tip, const Text* text);
void Set(Setter* part, Board* board, std::uint32_t key) {
    Text text;
    String_FromC(&text, GameText(key));
    part(board->toolTip, &text);
    String_Free(&text);
}
void ShowBelow(Board* board, int x, int y) {
    ToolTip& tip = *board->toolTip;
    tip.x = x;
    tip.y = y;
    tip.centredOnX = tip.shown = true;
}
// The buttons of the choice of the plants.
Button* ButtonOf(SeedChooser* chooser, int at) { return *reinterpret_cast<Button**>(reinterpret_cast<char*>(chooser) + at); }
constexpr int kStoreButton = 0xA8, kAlmanacButton = 0xAC, kCopyButton = 0xB8;

// While the plants are chosen the enemies that walk about at the street tell their names.
void ShowZombie(Board* board, int x, int y) {
    App* app = board->app;
    ToolTip* tip = board->toolTip;
    SeedChooser* chooser = app->seedChooser;
    Zombie* zombie = nullptr;
    if (board->intro->choosing && !(SeedBank_Under(board->bank, board->place.x + x, board->place.y + y) & 0xFF) && !Button_IsUsable(ButtonOf(chooser, kAlmanacButton))
        && !Button_IsUsable(ButtonOf(chooser, kStoreButton)) && !Button_IsUsable(ButtonOf(chooser, kCopyButton))) zombie = Board_ZombieUnderMouse(board, x, y);
    if (!zombie || zombie->wave != -2) {
        tip->shown = false;
        return;
    }
    Text name;
    Text_Format(&name, GameText(kInBrackets), g_zombieRows[static_cast<int>(zombie->type)].name);
    ToolTip_SetHeading(tip, &name);
    Set(ToolTip_SetBody, board, App_KnowsAlmanac(app) && zombie->type != ZombieKind::RedEyedGiant ? 0x6EBE18 : kEmpty);
    Set(ToolTip_SetWarning, board, kEmpty);
    Rect body;
    Zombie_HitBox(&body, zombie);
    tip->x = body.width / 2 + body.x + 5;
    tip->y = zombie->type == ZombieKind::Bungee ? zombie->place.y : body.height + body.y - 10;
    tip->shown = tip->centredOnX = true;
    tip->least = Image_GetWidth(g_pictureChooser);
    tip->most = ButtonOf(chooser, kAlmanacButton)->hidden && ButtonOf(chooser, kStoreButton)->hidden ? 600 : 570;
    if (!ButtonOf(chooser, kCopyButton)->hidden) {
        ToolTip_CalculateSize(tip);
        if (tip->x - tip->width / 2 + board->place.x < 524) tip->most = 503;
    }
    String_Free(&name);
}

std::uint32_t KeyOfTool(int tool) {
    switch (tool) {
    case 6: return 0x6EBE54;
    case 7: return 0x6EBE6C;
    case 8: return 0x6EBE84;
    case 9: return 0x6EBE98;
    case 10: return 0x6EBEB0;
    case 11: return 0x6EBEC4;
    case 12: return 0x6EBED4;
    case 13: return 0x6EBEEC;
    default: return 0x6EBF04;
    }
}
// Packets that are no plants: the upgrades of match three, and the zombies one sets in the puzzles.
std::uint32_t KeyOfUpgrade(int type) {
    switch (type) {
    case 7: return 0x6EBF20;
    case 10: return 0x6EBF48;
    case 23: return 0x6EBF70;
    case 54: return 0x6EBF94;
    case 55: return 0x6EBFB0;
    default: return 0;
    }
}
std::uint32_t KeyOfZombie(int type) {
    constexpr std::uint32_t kKeys[] = {0x6EBFCC, 0x6EBFE8, 0x6EC008, 0x6EC028, 0x6EC048, 0x6EC054, 0x6EC068, 0x6EC080, 0x6EC094, 0x6EC0A4,
                                       0x6EC0B4, 0x6EC0C4, 0x6EC0D8, 0x6EC0EC, 0x6EC104, 0x6EC110, 0x6EC120, 0x6EC134, 0x6EC144};
    return type >= 56 && type <= 74 ? kKeys[type - 56] : 0;
}
std::uint32_t KeyOfMissing(PlantKind type) {
    switch (type) {
    case PlantKind::GatlingPea: return 0x6EC1C8;
    case PlantKind::WinterMelon: return 0x6EC1DC;
    case PlantKind::TwinSunflower: return 0x6EC1F4;
    case PlantKind::Spikerock: return 0x6EC20C;
    case PlantKind::CobCannon: return 0x6EC224;
    case PlantKind::GoldMagnet: return 0x6EC23C;
    case PlantKind::GloomShroom: return 0x6EC254;
    case PlantKind::Cattail: return 0x6EC26C;
    default: return 0;
    }
}
// Why the packet can not be taken now, 0 if it can.
std::uint32_t KeyOfWarning(Board* board, const Packet& packet, int cost) {
    const App& app = *board->app;
    if (app.freePlanting) return 0x6EC14C;
    if (!packet.ready) {
        if (!IsMatchThree(g_app->mode)) return 0x6EC1A0;
        return static_cast<int>(packet.type) == 55 ? 0x6EC164 : 0x6EC17C;
    }
    if (!Board_CanPay(board, cost) && !Board_HasBelt(board) && !(app.board && app.mode == Mode::SlotMachine)) return 0x6EC1B4;
    const PlantKind type = packet.type == PlantKind::Imitater && packet.copied != PlantKind::None ? packet.copied : packet.type;
    const std::uint32_t missing = KeyOfMissing(type);
    return missing && !SeedPacket_HasPlantToUpgrade(board, type) ? missing : 0;
}
void ShowPacket(Board* board, Packet* packet) {
    const int type = static_cast<int>(packet->type);
    if (IsMatchThree(g_app->mode)) {
        if (const std::uint32_t key = KeyOfUpgrade(type)) Set(ToolTip_SetBody, board, key);
    } else if (const std::uint32_t key = KeyOfZombie(type)) Set(ToolTip_SetBody, board, key);
    else {
        Text name;
        ToolTip_SetBody(board->toolTip, Plant_Name(&name, packet->type, packet->copied));
        String_Free(&name);
    }
    const int cost = Board_PlantCostNow(board, packet->type, packet->copied);
    if (const std::uint32_t key = KeyOfWarning(board, *packet, cost)) Set(ToolTip_SetWarning, board, key);
    ToolTip& tip = *board->toolTip;
    tip.x = (50 - tip.width) / 2 + board->bank->place.x + packet->beltWay + packet->place.x;
    tip.y = board->bank->place.y + packet->place.y + 70;
    tip.shown = true;
}

void ShowInPlay(Board* board, int x, int y) {
    ToolTip* tip = board->toolTip;
    tip->least = 0;
    tip->most = 600;
    Set(ToolTip_SetBody, board, kEmpty);
    Set(ToolTip_SetHeading, board, kEmpty);
    Set(ToolTip_SetWarning, board, kEmpty);
    tip->centredOnX = false;
    if (Challenge_ToolTip(board->challenge, x, y)) return;
    Hit hit;
    Board_HitTest(board, x, y, &hit);
    Rect place;
    if (hit.kind == 5) {
        Set(ToolTip_SetBody, board, 0x6EBE28);
        Board_HasShovel(board, &place);
        ShowBelow(board, place.x + 35, place.y + 72);
    } else if (hit.kind == 15) {
        Set(ToolTip_SetBody, board, 0x6EBE3C);
        Board_HasShovel(board, &place);
        ShowBelow(board, 599, place.y + 52);
    } else if (hit.kind >= 6 && hit.kind <= 14) {
        Set(ToolTip_SetBody, board, KeyOfTool(hit.kind));
        Board_FirstTool(Board_HasShovel(board, &place), board, hit.kind);
        ShowBelow(board, place.x + 35, place.y + 72);
    } else if (hit.kind == 4) ShowPacket(board, static_cast<Packet*>(hit.what));
    else tip->shown = false;
}
}  // namespace

void Board_UpdateToolTip(Board* board) {
    App& app = *board->app;
    const WidgetManager& keys = *app.windows;
    if (keys.mouseInside && app.active && board->frozenFor <= 0 && CallVirtual(&app, &ProgramTable::GetDialogCount) <= 0 && app.state != AppState::Lost) {
        const int x = keys.mouseX - board->place.x, y = keys.mouseY - board->place.y;
        if (app.state == AppState::Intro) return ShowZombie(board, x, y);
        if (Board_CanInteract(board)) return ShowInPlay(board, x, y);
    }
    board->toolTip->shown = false;
}
REPLACE_VOID(0x4123F0, 4, Board_UpdateToolTip, s0)
}  // namespace pvzre

// Packets in the bank: what they cost now, and when they light up (re/playing.md, re/tutorial.md, re/board_life.md).
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_HasBelt(Board* board);
int Board_CountPlants(Board* board, PlantKind type);
int Plant_Cost(PlantKind type, PlantKind copied);
int Board_SunOnTheWay(Board* board);
bool Board_CanPay(Board* board, int cost);
bool SeedPacket_HasPlantToUpgrade(Board* board, PlantKind type);
bool SeedPacket_CanBeTaken(Packet* packet);
void SeedPacket_RollSlot(Packet* packet);
void SeedBank_RemovePacket(Bank* bank, int slot);

namespace {
constexpr int kBeltStart = 515, kPacketWidth = 51, kPlayersTurn = 10;  // last stand: before the attack
constexpr PlantKind kSlotSun = static_cast<PlantKind>(56), kSlotDiamond = static_cast<PlantKind>(57);
bool IsSlotMachine(const App& app) { return app.board && app.mode == Mode::SlotMachine; }
bool IsZombiePacket(PlantKind type) { return static_cast<int>(type) >= 60 && static_cast<int>(type) <= 74; }
PlantKind RealKind(PlantKind type, PlantKind copied) { return type == PlantKind::Imitater && copied != PlantKind::None ? copied : type; }
int RechargeTime(PlantKind type, PlantKind copied) { return IsZombiePacket(type) ? 0 : g_plantRows[static_cast<int>(RealKind(type, copied))].recharge; }
void MakeReady(Packet& p) { p.waited = 0; p.waiting = false; p.ready = true; }
int WiderBy(int packets) { return packets <= 6 ? 0 : packets == 7 ? 60 : packets == 8 ? 76 : packets == 9 ? 112 : 153; }
}  // namespace

// In the endless survival levels each plant of an upgrade makes the next one 50 dearer.
int Board_PlantCostNow(Board* board, PlantKind type, PlantKind copied) {
    const int cost = Plant_Cost(type, copied);
    if (!IsUpgrade(type) || !IsEndlessSurvival(board->app->mode)) return cost;
    return cost + 50 * Board_CountPlants(board, type);
}
REPLACE(0x4216D0, 0, Board_PlantCostNow, edi, eax, edx)

void SeedPacket_FlashIfReady(Packet* packet) {
    if (!SeedPacket_CanBeTaken(packet) || packet->app->freePlanting) return;
    Board* board = packet->board;
    if (!Board_HasBelt(board)) {
        const Rect& bank = board->bank->place;
        const int x = bank.x + packet->place.x, y = bank.y + packet->place.y;
        Effects_AddParticles(packet->app->effects->particles, static_cast<float>(x), static_cast<float>(y), 100002, 52);
    }
    if (board->lesson == Lesson::FirstStands) Tutorial_SetState(board, Lesson::TakePacket);
    else if (board->lesson == Lesson::FlowersMore && packet->type == PlantKind::Sunflower) Tutorial_SetState(board, Lesson::Flowers);
    else if (board->lesson == Lesson::MorePlanted && packet->type == PlantKind::Sunflower) Tutorial_SetState(board, Lesson::MoreFlowers);
}
REPLACE_VOID(0x4957C0, 0, SeedPacket_FlashIfReady, edi)

bool SeedPacket_CanBeTaken(Packet* packet) {
    Board* board = packet->board;
    const App& app = *packet->app;
    if (board->paused || app.state != AppState::Playing || packet->type == PlantKind::None || IsSlotMachine(app)) return false;
    if (app.freePlanting) return true;
    if (!packet->ready) return false;
    if (!Board_CanPay(board, Board_PlantCostNow(board, packet->type, packet->copied)) && !Board_HasBelt(board)) return false;
    return SeedPacket_HasPlantToUpgrade(board, RealKind(packet->type, packet->copied));
}
REPLACE(0x496BA0, 0, SeedPacket_CanBeTaken, esi)

// Used: from the belt it goes, otherwise it has to recharge.
void SeedPacket_WasPlanted(Packet* packet) {
    Board* board = packet->board;
    if (Board_HasBelt(board)) return SeedBank_RemovePacket(board->bank, packet->slot);
    if (IsSlotMachine(*packet->app)) {
        packet->ready = packet->waiting = false;
        packet->waited = packet->wait = 0;
        return;
    }
    ++packet->used;
    if (packet->app->mode == Mode::LastStand && board->challenge->state != kPlayersTurn) {
        packet->ready = true;
        return SeedPacket_FlashIfReady(packet);
    }
    packet->waiting = true;
    packet->wait = RechargeTime(packet->type, packet->copied);
}
REPLACE_VOID(0x497560, 0, SeedPacket_WasPlanted, eax)

// Is this point, counted from the corner of the bank, on the packet?
bool SeedPacket_HitBox(Packet* packet, int x, int y, Hit* hit) {
    *hit = {};
    if (packet->turning > 0 || packet->type == PlantKind::None) return false;
    const Rect& p = packet->place;
    const int left = p.x + packet->beltWay;
    if (x < left || x >= left + p.width || y < p.y || y >= p.y + p.height) return false;
    *hit = {packet, 4};
    return true;
}
REPLACE(0x497630, 0, SeedPacket_HitBox, eax, esi, ebx, edi)

bool SeedPacket_HitTest(Bank* bank, int x, int y, Hit* hit) {
    *hit = {};
    if (x - bank->place.x > bank->place.width - 5) return false;
    for (int i = 0; i < bank->count; ++i) if (SeedPacket_HitBox(&bank->packets[i], x - bank->place.x, y - bank->place.y, hit)) return true;
    return false;
}
REPLACE(0x498010, 12, SeedPacket_HitTest, s0, s1, s2, eax)

int SeedBank_Under(Bank* bank, int x, int y) {
    const Rect& p = bank->place;
    return x >= p.x && x < p.x + p.width && y >= p.y && y < p.y + p.height;
}
REPLACE(0x4980B0, 0, SeedBank_Under, eax, edx, esi)

int SeedBank_PacketsUsed(Bank* bank) {
    int used = 0;
    while (used < bank->count && bank->packets[used].type != PlantKind::None) ++used;
    return used < bank->count ? used : bank->count;
}
REPLACE(0x4981B0, 0, SeedBank_PacketsUsed, ecx)

// A new packet comes in on the right, behind the last one.
void SeedBank_AddToBelt(Bank* bank, PlantKind type) {
    const int slot = SeedBank_PacketsUsed(bank);
    if (slot == bank->count) return;
    Packet& p = bank->packets[slot];
    p.type = type;
    p.wait = 0;
    MakeReady(p);
    p.beltWay = kBeltStart - kPacketWidth * slot;
    if (slot <= 0) return;
    const int before = bank->packets[slot - 1].beltWay;
    if (p.beltWay < before) p.beltWay = before + 40;
}
REPLACE_VOID(0x4980E0, 4, SeedBank_AddToBelt, eax, s0)

// Those behind it move up a slot, but stay where they are on the belt.
void SeedBank_RemovePacket(Bank* bank, int slot) {
    for (int i = slot; i < bank->count; ++i) {
        Packet& p = bank->packets[i];
        if (p.type == PlantKind::None) return;
        if (i == bank->count - 1) {
            p.type = PlantKind::None;
            p.beltWay = 0;
        } else {
            p.type = bank->packets[i + 1].type;
            p.beltWay = bank->packets[i + 1].beltWay + kPacketWidth;
        }
        p.wait = 0;
        MakeReady(p);
    }
}
REPLACE_VOID(0x498150, 0, SeedBank_RemovePacket, esi, edx)

// A plant for a slot at the start of a level: the strong ones have to charge first.
void SeedPacket_Set(Packet* packet, PlantKind type, PlantKind copied) {
    packet->type = type;
    packet->copied = copied;
    packet->wait = 0;
    MakeReady(*packet);
    const App& app = *packet->app;
    if (IsMatchThree(app.mode) || IsOneOf(app.mode, Mode::Aquarium, Mode::LastStand) || IsZombiePuzzle(app) || IsVaseLevel(app) || IsHammerLevel(app)) return;
    if (IsSurvival(app.mode) && packet->board->challenge->rounds > 0) return;
    const bool upgrade = IsUpgrade(RealKind(type, copied)), survival = upgrade && IsSurvival(g_app->mode);
    const int recharge = RechargeTime(type, copied);
    int wait = 0;
    if ((upgrade && !survival) || recharge == 5000) wait = 3500;
    else if (upgrade) wait = 8000;
    else if (recharge == 3000) wait = 2000;
    if (wait == 0) return;
    packet->wait = wait;
    packet->waiting = true;
    packet->ready = false;
}
REPLACE_VOID(0x4981D0, 0, SeedPacket_Set, esi, edi, edx)

void SeedBank_MoveBelt(Bank* bank) {
    if (++bank->beltTime % 4 != 0) return;
    for (int i = 0; i < bank->count; ++i) if (bank->packets[i].beltWay > 0) --bank->packets[i].beltWay;
    Board_UpdateToolTip(bank->board);
}
REPLACE_VOID(0x4982F0, 0, SeedBank_MoveBelt, esi)

int SeedBank_ExtraWidth(Board* board) { return WiderBy(board->bank->count); }
REPLACE(0x41FE40, 0, SeedBank_ExtraWidth, eax)

int Board_SeedSlotX(Board* board, int slot) {
    const int packets = board->bank->count;
    if (IsSlotMachine(*board->app)) return 59 * slot + 247;
    if (Board_HasBelt(board)) return 50 * slot + 91;
    if (packets <= 7) return 59 * slot + 85;
    if (packets == 8) return 54 * slot + 81;
    return packets == 9 ? 52 * slot + 80 : 51 * slot + 79;
}
REPLACE(0x41FDC0, 0, Board_SeedSlotX, eax, edi)

// How many packets the player can bring to this level.
int Board_SeedSlots(Board* board) {
    App& app = *board->app;
    const int mode = static_cast<int>(app.mode);
    if (IsVaseLevel(app)) return 1;
    if (IsHammerLevel(app)) return 3;
    if (IsOneOf(app.mode, Mode::Rain, Mode::Advert, Mode::Credits, Mode::Garden, Mode::Tree) || (app.board && app.mode == Mode::HiddenAnimals)) return 0;
    if (Board_HasBelt(board)) return 10;
    if (IsMatchThree(app.mode)) return 0;
    if (app.mode == Mode::Unfinished) return 6;
    if (app.mode == Mode::Aquarium) return 2;
    if (mode >= 61 && mode <= 64) return 3;  // the zombies of the puzzles
    if (mode >= 65 && mode <= 67) return 4;
    if (mode == 68) return 6;
    if (mode == 69) return 8;
    if (mode == 70) return 9;
    if (IsSlotMachine(app)) return 3;
    const int bought = app.player->bought[wares::kSlot] + 6, known = App_SeedsKnown(&app);
    return known < bought ? known : bought;
}
REPLACE(0x41FA90, 0, Board_SeedSlots, edi)

void SeedBank_Refresh(Bank* bank) {
    bank->count = Board_SeedSlots(bank->board);
    bank->place.width = Image_GetWidth(g_pictureBank) + SeedBank_ExtraWidth(bank->board);
    for (int i = 0; i < bank->count; ++i) bank->packets[i].place.x = Board_SeedSlotX(bank->board, i);
}
REPLACE_VOID(0x498340, 0, SeedBank_Refresh, esi)

void SeedBank_RefreshAll(Bank* bank) {
    for (int i = 0; i < bank->count && bank->packets[i].type != PlantKind::None; ++i) {
        Packet& p = bank->packets[i];
        if (!p.waiting) continue;
        MakeReady(p);
        SeedPacket_FlashIfReady(&p);
    }
}
REPLACE_VOID(0x4983C0, 4, SeedBank_RefreshAll, s0)

// Where the shovel lies, beside the bank.
Rect* Board_HasShovel(Board* board, Rect* place) {
    const App& app = *board->app;
    const bool right = app.board && IsOneOf(app.mode, Mode::SlotMachine, Mode::HiddenAnimals);
    *place = {right ? 600 : 456 + SeedBank_ExtraWidth(board), 0, 70, 72};
    return place;
}
REPLACE(0x40E2D0, 0, Board_HasShovel, edx, eax)

// What the slot machine shows next: few peashooters once there are some, more often what the first two show.
void SeedPacket_RollSlot(Packet* packet) {
    int peashooters = 0;
    for (Plant& p : Each<Plant>(packet->board)) peashooters += p.type == PlantKind::Peashooter;
    const PlantKind kinds[] = {PlantKind::Sunflower, PlantKind::Peashooter, PlantKind::SnowPea, PlantKind::WallNut, kSlotSun, kSlotDiamond};
    Weighted list[6];
    for (int i = 0; i < 6; ++i) {
        const PlantKind kind = kinds[i];
        int weight = kind == PlantKind::Peashooter ? Curve_WholeNumber(0, 5, peashooters, 200, 100, 1) : kind == kSlotDiamond ? 30 : 100;
        const Packet* shown = packet->board->bank->packets;
        if (packet->slot == 2 && kind != kSlotDiamond && (kind == shown[0].next || kind == shown[1].next)) weight += weight / 2;
        list[i] = {static_cast<std::uintptr_t>(kind), weight};
    }
    packet->next = static_cast<PlantKind>(WeightedPick(list, 6)->value);
}
REPLACE_VOID(0x4956C0, 4, SeedPacket_RollSlot, s0)

namespace {
// One update of the slot machine: it turns fast at first and slows down over 400 updates.
void Turn(Packet& p) {
    --p.turning;
    const float part = static_cast<float>((p.turning - 400) / -400.0);
    const float speed = part <= 0 ? 6.0f : part >= 1 ? 2.0f : static_cast<float>(part * -4.0_r + 6.0_r);
    p.turned = static_cast<float>(speed * static_cast<Real>(0.01f) + p.turned);
    if (p.turned < 1) {
        if (p.turning == 0) p.turning = 1;  // it stops on a whole plant only
        return;
    }
    p.type = p.next;
    if (p.turning == 0) {
        p.ready = true;
        p.turned = 0;
    } else {
        p.turned = static_cast<float>(p.turned - 1.0);
        SeedPacket_RollSlot(&p);
    }
}
}  // namespace

void SeedPacket_Update(Packet* packet) {
    if (packet->app->state != AppState::Playing || packet->type == PlantKind::None) return;
    if (packet->board->counter == 0) SeedPacket_FlashIfReady(packet);
    if (!packet->ready && packet->waiting && ++packet->waited > packet->wait) {
        MakeReady(*packet);
        SeedPacket_FlashIfReady(packet);
    }
    if (packet->turning > 0) Turn(*packet);
}
REPLACE_VOID(0x495880, 0, SeedPacket_Update, eax)
}  // namespace pvzre

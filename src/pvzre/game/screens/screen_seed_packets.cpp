// The packets of the choice of plants: where they lie and how they fly (re/seed_choice.md).
#include "framework/tables/widget_tables.h"
#include "framework/widgets/widget_records.h"
#include "game/app/app_originals.h"

namespace pvzre {
bool App_HasSeed(App* app, PlantKind plant);
int App_SeedsKnown(App* app);
void SeedChooser_ImitaterButton(SeedChooser* chooser);
void SeedChooser_FillSeedBank(SeedChooser* chooser);
void SeedChooser_UpdatePointer(SeedChooser* chooser);
bool SeedChooser_ShowsUpgradeRow(SeedChooser* chooser);

namespace {
constexpr int kKinds = 49, kFlight = 25, kMoveUp = 15, kWidth = 50, kHeight = 70, kCurve = 4;
// The first upgrade counts by the shop, unlike in App_HasSeed.
bool Owns(App* app, PlantKind plant) { return plant == PlantKind::GatlingPea ? app->player->bought[wares::kFirstPlant] > 0 : App_HasSeed(app, plant); }
Shift PlaceOfSlot(const SeedChooser* chooser, int slot) {
    Board* const board = chooser->board;
    const int x = Board_SeedSlotX(board, slot);
    return {x + board->bank->place.x - chooser->place.x, board->bank->place.y - chooser->place.y + 8};
}
void PutAt(SeedPacket& packet, Shift place) { packet.x = packet.fromX = packet.toX = place.x; packet.y = packet.fromY = packet.toY = place.y; }
void SetOff(const SeedChooser* chooser, SeedPacket& packet, int time) {
    packet.from = chooser->clock;
    packet.until = chooser->clock + time;
    packet.fromX = packet.x;
    packet.fromY = packet.y;
}
void AllowStart(SeedChooser* chooser, bool allowed) {
    chooser->start->disabled = !allowed;
    chooser->start->colours[0] = allowed ? g_white : Colour{64, 64, 64, 255};
}
}  // namespace

void SeedChooser_SlotPlace(SeedChooser* chooser, int slot, int* x, int* y) {
    const Shift place = PlaceOfSlot(chooser, slot);
    *x = place.x;
    *y = place.y;
}
REPLACE_VOID(0x492B90, 8, SeedChooser_SlotPlace, esi, edi, s0, s1)

// Eight across; closer together when the upgrades have a row of their own. The copying plant lies under its button.
void SeedChooser_PlaceInChoice(SeedChooser* chooser, PlantKind plant, int* x, int* y) {
    if (plant == PlantKind::Imitater) { *x = chooser->copying->place.x; *y = chooser->copying->place.y; return; }
    const int column = static_cast<int>(plant) % 8, row = static_cast<int>(plant) / 8;
    *x = 22 + 53 * column;
    *y = SeedChooser_ShowsUpgradeRow(chooser) ? 123 + 70 * row : 128 + 73 * row;
}
REPLACE_VOID(0x492B10, 4, SeedChooser_PlaceInChoice, eax, ecx, ebx, s0)

// A flight ends: the packet is where it goes to.
void SeedChooser_Settle(SeedChooser* chooser, SeedPacket* packet) {
    const auto arrive = [&](PacketPlace place) {
        packet->x = packet->toX;
        packet->y = packet->toY;
        packet->from = packet->until = 0;
        packet->state = static_cast<int>(place);
        --chooser->inFlight;
    };
    if (packet->state == static_cast<int>(PacketPlace::FliesUp)) arrive(PacketPlace::InBank);
    else if (packet->state == static_cast<int>(PacketPlace::FliesBack)) {
        arrive(PacketPlace::InChoice);
        if (packet->type != PlantKind::Imitater) return;
        packet->state = static_cast<int>(PacketPlace::UnderButton);
        packet->copied = PlantKind::None;
        SeedChooser_ImitaterButton(chooser);
    }
}
REPLACE_VOID(0x493670, 0, SeedChooser_Settle, ecx, eax)

PlantKind SeedChooser_SeedInSlot(SeedChooser* chooser, int slot) {
    for (int kind = 0; kind < kKinds; ++kind) {
        const SeedPacket& packet = chooser->packets[kind];
        if (Owns(chooser->app, static_cast<PlantKind>(kind)) && packet.state == static_cast<int>(PacketPlace::InBank) && packet.slot == slot) return static_cast<PlantKind>(kind);
    }
    return PlantKind::None;
}
REPLACE(0x494490, 4, SeedChooser_SeedInSlot, ebx, s0)

PlantKind SeedChooser_SeedAt(SeedChooser* chooser, int x, int y) {
    if (!chooser->takesMouse) return PlantKind::None;
    for (int kind = 0; kind < kKinds; ++kind) {
        const SeedPacket& packet = chooser->packets[kind];
        if (!Owns(chooser->app, static_cast<PlantKind>(kind)) || packet.state == static_cast<int>(PacketPlace::UnderButton)) continue;
        if (x >= packet.x && y >= packet.y && x < packet.x + kWidth && y < packet.y + kHeight) return static_cast<PlantKind>(kind);
    }
    return PlantKind::None;
}
REPLACE(0x4943F0, 8, SeedChooser_SeedAt, ebx, s0, s1)

// Up into the next free slot; the last one makes the start possible.
void SeedChooser_TakePacket(SeedChooser* chooser, SeedPacket* packet) {
    if (chooser->chosen == chooser->board->bank->count) return;
    SetOff(chooser, *packet, kFlight);
    const Shift to = PlaceOfSlot(chooser, chooser->chosen);
    packet->toX = to.x;
    packet->toY = to.y;
    packet->state = static_cast<int>(PacketPlace::FliesUp);
    packet->slot = chooser->chosen;
    ++chooser->inFlight;
    ++chooser->chosen;
    chooser->toolTip->shown = false;
    chooser->pointed = PlantKind::None;
    PlaySample(chooser->app, g_soundTap);
    if (chooser->chosen == chooser->board->bank->count) AllowStart(chooser, true);
}
REPLACE_VOID(0x494690, 4, SeedChooser_TakePacket, eax, s0)

// Back into the choice; those after it move up by one slot.
void SeedChooser_ReturnPacket(SeedChooser* chooser, SeedPacket* packet) {
    for (int slot = packet->slot + 1; slot < chooser->board->bank->count; ++slot) {
        const PlantKind kind = SeedChooser_SeedInSlot(chooser, slot);
        if (kind == PlantKind::None) continue;
        SeedPacket& next = chooser->packets[static_cast<int>(kind)];
        SetOff(chooser, next, kMoveUp);
        const Shift to = PlaceOfSlot(chooser, slot - 1);
        next.toX = to.x;
        next.toY = to.y;
        next.state = static_cast<int>(PacketPlace::FliesUp);
        next.slot = slot - 1;
        ++chooser->inFlight;
    }
    SetOff(chooser, *packet, kFlight);
    SeedChooser_PlaceInChoice(chooser, packet->type, &packet->toX, &packet->toY);
    packet->state = static_cast<int>(PacketPlace::FliesBack);
    packet->slot = 0;
    ++chooser->inFlight;
    --chooser->chosen;
    chooser->toolTip->shown = false;
    chooser->pointed = PlantKind::None;
    AllowStart(chooser, false);
    PlaySample(chooser->app, g_soundTap);
}
REPLACE_VOID(0x4944F0, 4, SeedChooser_ReturnPacket, eax, s0)

// A slot was bought meanwhile: everything is laid out again.
void SeedChooser_SlotsChanged(SeedChooser* chooser) {
    for (int kind = 0; kind < kKinds; ++kind) {
        SeedPacket& packet = chooser->packets[kind];
        if (packet.state == static_cast<int>(PacketPlace::InBank)) PutAt(packet, PlaceOfSlot(chooser, packet.slot));
        else if (packet.state == static_cast<int>(PacketPlace::InChoice)) {
            Shift place;
            SeedChooser_PlaceInChoice(chooser, static_cast<PlantKind>(kind), &place.x, &place.y);
            PutAt(packet, place);
        }
    }
    AllowStart(chooser, chooser->chosen == chooser->board->bank->count);
    SeedChooser_ImitaterButton(chooser);
}
REPLACE_VOID(0x495570, 4, SeedChooser_SlotsChanged, s0)

// The random choice, a cheat: any plant of the player's but the copying one, and off it goes.
void SeedChooser_FillRandom(SeedChooser* chooser) {
    for (int slot = chooser->chosen; slot < chooser->board->bank->count; ++slot) {
        SeedPacket* packet = nullptr;
        while (!packet) {
            const int kind = RandomBelow(App_SeedsKnown(chooser->app));
            if (Owns(chooser->app, static_cast<PlantKind>(kind)) && kind != static_cast<int>(PlantKind::Imitater) && chooser->packets[kind].state == static_cast<int>(PacketPlace::InChoice)) packet = &chooser->packets[kind];
        }
        packet->from = packet->until = 0;
        packet->fromX = packet->x;
        packet->fromY = packet->y;
        const Shift to = PlaceOfSlot(chooser, slot);
        packet->toX = to.x;
        packet->toY = to.y;
        packet->state = static_cast<int>(PacketPlace::InBank);
        packet->slot = slot;
        ++chooser->chosen;
    }
    for (SeedPacket& packet : chooser->packets) SeedChooser_Settle(chooser, &packet);
    SeedChooser_FillSeedBank(chooser);
}
REPLACE_VOID(0x494020, 4, SeedChooser_FillRandom, s0)

// The start: the bank gets the packets in the order of their slots, what is left of their recharging with them, and the intro goes on.
void SeedChooser_FillSeedBank(SeedChooser* chooser) {
    for (int slot = 0; slot < chooser->board->bank->count; ++slot) {
        const PlantKind kind = SeedChooser_SeedInSlot(chooser, slot);
        const SeedPacket& chosen = chooser->packets[static_cast<int>(kind)];
        Packet& packet = chooser->board->bank->packets[slot];
        SeedPacket_Set(&packet, kind, chosen.copied);
        if (!chosen.recharging) continue;
        packet.waited = chosen.recharged;
        const PlantKind like = packet.type == PlantKind::Imitater && packet.copied != PlantKind::None ? packet.copied : packet.type;
        packet.wait = g_plantRows[static_cast<int>(like)].recharge;
        packet.waiting = true;
        packet.ready = false;
    }
    Intro* const intro = chooser->board->intro;
    intro->app->seedChooser->takesMouse = false;
    intro->choosing = false;
    intro->time = intro->extraTime + g_introChoice + 10;
    GiveFocus(intro->app, intro->board);
}
REPLACE_VOID(0x495370, 4, SeedChooser_FillSeedBank, s0)

void SeedChooser_Update(SeedChooser* chooser) {
    Widget_Update(chooser);
    chooser->pointerX = chooser->app->windows->mouseX;
    ++chooser->clock;
    chooser->pointerY = chooser->app->windows->mouseY;
    if (chooser->toolTip->blinks > 0) --chooser->toolTip->blinks;
    for (int kind = 0; kind < kKinds; ++kind) {
        if (!Owns(chooser->app, static_cast<PlantKind>(kind))) continue;
        SeedPacket& packet = chooser->packets[kind];
        const auto flies = [&] { return packet.state == static_cast<int>(PacketPlace::FliesUp) || packet.state == static_cast<int>(PacketPlace::FliesBack); };
        if (!flies()) continue;
        packet.x = Curve_WholeNumber(packet.from, packet.until, chooser->clock, packet.fromX, packet.toX, kCurve);
        packet.y = Curve_WholeNumber(packet.from, packet.until, chooser->clock, packet.fromY, packet.toY, kCurve);
        if (chooser->clock >= packet.until) SeedChooser_Settle(chooser, &packet);
    }
    SeedChooser_UpdateToolTip(chooser);
    for (Button* const button : {chooser->start, chooser->random, chooser->showLawn, chooser->almanac, chooser->copying, chooser->store, chooser->menu}) Button_UpdateMouse(button);
    SeedChooser_UpdateViewLawn(chooser);
    SeedChooser_UpdatePointer(chooser);
    CallVirtual(chooser, &ContainerTable::MarkDirty);  // to be drawn
}
REPLACE_VOID(0x493830, 0, SeedChooser_Update, ecx)
}  // namespace pvzre

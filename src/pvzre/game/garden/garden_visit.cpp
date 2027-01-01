// Clicks with a tool in the hand, and the lesson of the first visit (re/garden_life.md).
#include <initializer_list>

#include "framework/tables/game_tables.h"
#include "game/garden/garden_shared.h"

namespace pvzre {
PottedPlant* ZenGarden_InWheelbarrow(Garden* garden);
void ZenGarden_IntoWheelbarrow(Garden* garden, Plant* plant);

void ZenGarden_UseHeldTool(Garden* garden, Holds tool, int x, int y) {
    if (tool == Holds::Wheelbarrow && ZenGarden_InWheelbarrow(garden)) {
        ZenGarden_PlacePottedPlant(garden, x, y);
        Board_ClearPointer(garden->board);
        return;
    }
    if (tool >= Holds::WateringCan && tool <= Holds::Chocolate) { ZenGarden_UseTool(garden, x, y, tool); return; }
    constexpr int kHitPlant = 1, kSoundNothing = 9;
    Hit hit;
    Board_HitTest(garden->board, x, y, &hit);
    Plant* plant = hit.kind == kHitPlant ? Hit_AsPlant(&hit, garden->board) : nullptr;
    if (!plant || plant->pot == -1) {
        PlaySound(garden->app, kSoundNothing);
        Board_ClearPointer(garden->board);
    } else if (tool == Holds::MoneySign) {
        ZenGarden_SellPlant(garden, plant);
    } else if (tool == Holds::Wheelbarrow) {
        ZenGarden_IntoWheelbarrow(garden, plant);
        Board_ClearPointer(garden->board);
    } else if (tool == Holds::Glove) {
        Hand& hand = *garden->board->hand;
        hand.type = plant->type;
        hand.copied = plant->copied;
        hand.holds = Holds::GardenPlant;
        hand.gardenPlant = plant->id;
        PlaySample(garden->app, g_soundTap);
    }
}
REPLACE_VOID(0x52DFF0, 8, ZenGarden_UseHeldTool, ecx, eax, s0, s1)

// The neighbour comes and talks; the buttons wait.
void ZenGarden_StartLesson(Garden* garden) {
    constexpr int kFirstLine = 2100;
    {
        NamedText text(names::gardenLeave);
        CallVirtual(garden->board->menuButton, &StoneButtonTable::SetLabel, &text);
    }
    for (Button* button : {garden->board->startButton, garden->board->menuButton}) button->disabled = button->hidden = true;
    CrazyDave_Enter(garden->app);
    CrazyDave_Say(garden->app, kFirstLine);
}
REPLACE_VOID(0x530DB0, 0, ZenGarden_StartLesson, ecx)
}  // namespace pvzre

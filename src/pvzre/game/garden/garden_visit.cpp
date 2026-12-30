// Clicks with a tool in the hand, and the lesson of the first visit (re/garden_life.md).
#include <initializer_list>

#include "game/garden/garden_shared.h"

namespace pvzre {
PottedPlant* ZenGarden_InWheelbarrow(Garden* garden);
void ZenGarden_IntoWheelbarrow(Garden* garden, Plant* plant);

namespace {
enum Tool { kFirstUsed = 9, kLastUsed = 13, kGlove = 14, kSell = 15, kWheelbarrow = 16 };  // Hand::holds
}

void ZenGarden_UseHeldTool(Garden* garden, int tool, int x, int y) {
    if (tool == kWheelbarrow && ZenGarden_InWheelbarrow(garden)) {
        ZenGarden_PlacePottedPlant(garden, x, y);
        Board_ClearPointer(garden->board);
        return;
    }
    if (tool >= kFirstUsed && tool <= kLastUsed) { ZenGarden_UseTool(garden, x, y, tool); return; }
    constexpr int kHitPlant = 1, kHoldsPlant = 3, kSoundNothing = 9;
    Hit hit;
    Board_HitTest(garden->board, x, y, &hit);
    Plant* plant = hit.kind == kHitPlant ? Hit_AsPlant(&hit, garden->board) : nullptr;
    if (!plant || plant->pot == -1) {
        PlaySound(garden->app, kSoundNothing);
        Board_ClearPointer(garden->board);
    } else if (tool == kSell) {
        ZenGarden_SellPlant(garden, plant);
    } else if (tool == kWheelbarrow) {
        ZenGarden_IntoWheelbarrow(garden, plant);
        Board_ClearPointer(garden->board);
    } else if (tool == kGlove) {
        Hand& hand = *garden->board->hand;
        hand.type = plant->type;
        hand.copied = plant->copied;
        hand.holds = kHoldsPlant;
        hand.gardenPlant = plant->id;
        PlaySample(garden->app, g_soundTap);
    }
}
REPLACE_VOID(0x52DFF0, 8, ZenGarden_UseHeldTool, ecx, eax, s0, s1)

// The neighbour comes and talks; the buttons wait.
void ZenGarden_StartLesson(Garden* garden) {
    constexpr int kSetLabel = 0x10, kFirstLine = 2100;
    {
        NamedText text(names::gardenLeave);
        CallVirtual<void>(garden->board->menuButton, kSetLabel, &text);
    }
    for (Button* button : {garden->board->startButton, garden->board->menuButton}) button->disabled = button->hidden = true;
    CrazyDave_Enter(garden->app);
    CrazyDave_Say(garden->app, kFirstLine);
}
REPLACE_VOID(0x530DB0, 0, ZenGarden_StartLesson, ecx)
}  // namespace pvzre

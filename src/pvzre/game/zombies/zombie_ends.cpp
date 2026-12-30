// Zombies: groups and carried things that go with one (re/zombie_life.md, "Ends").
#include "game/zombies/zombie_originals.h"

namespace pvzre {
namespace {
// Leader first, then the three others. Not asked whether they are still there.
template <class Do> void ForSledTeam(Zombie* zombie, Do&& act) {
    Zombie* block = zombie->board->zombies.block;
    Zombie* leader = zombie->leader ? &block[zombie->leader & 0xFFFF] : zombie;
    act(leader);
    for (int i = 0; i < 3; ++i) act(&zombie->board->zombies.block[leader->followers[i] & 0xFFFF]);
}
}

void Zombie_RemoveBobsledTeam(Zombie* zombie) {
    if (Zombie_BobsledPosition(zombie) == -1 || !Zombie_IsOnBoard(zombie)) return;
    ForSledTeam(zombie, [](Zombie* z) { if (!z->gone) Zombie_Remove(z); });
}
REPLACE_VOID(0x544DC0, 0, Zombie_RemoveBobsledTeam, edi)

void Zombie_BurnBobsledTeam(Zombie* zombie) {
    if (Zombie_BobsledPosition(zombie) == -1) return;
    ForSledTeam(zombie, [](Zombie* z) { Zombie_Burn(z); });
}
REPLACE_VOID(0x544E50, 0, Zombie_BurnBobsledTeam, edi)

// A bungee stopped on its way: the plant it only holds stays, the one already in the air is lost.
void Zombie_DropCarriedPlant(Zombie* zombie) {
    if (zombie->state != ZombieState::BungeeGrabs) return;
    Plant* plant = zombie->board->plants.Find(zombie->targetPlant);
    if (!plant) return;
    if (plant->carried == 1) plant->carried = 0;
    else if (plant->carried == 2) Plant_Remove(plant);
    zombie->targetPlant = 0;
}
REPLACE_VOID(0x544EC0, 0, Zombie_DropCarriedPlant, esi)

void Zombie_RemoveCarried(Zombie* zombie) {
    Zombie_DropCarriedPlant(zombie);
    if (Plant* plant = zombie->board->plants.Find(zombie->targetPlant)) {
        ++zombie->board->plantsCrushed;
        Plant_Remove(plant);
    }
    if (Zombie* other = zombie->board->zombies.Find(zombie->leader); other && !other->gone) Zombie_Remove(other);
}
REPLACE_VOID(0x544F30, 0, Zombie_RemoveCarried, eax)

void Zombie_DieWithLoot(Zombie* zombie) {
    Zombie_Remove(zombie);
    Zombie_DropLoot(zombie);
}
REPLACE_VOID(0x544DA0, 0, Zombie_DieWithLoot, ecx)

void Zombie_FreeWithAttachment(Zombie* zombie) {
    if (zombie->attached) {
        Attachment* hanging = g_effects->attachments->Find(zombie->attached);
        zombie->attached = 0;
        if (hanging) Attachment_Free(hanging);
    }
    Zombie_Release(zombie);
}
REPLACE_VOID(0x546410, 0, Zombie_FreeWithAttachment, esi)
}  // namespace pvzre

// Fixed items of the lawn: graves, craters, ladders, gates, vases, the rake, brains (re/objects_life.md).
#include "framework/widgets/widget_records.h"
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
int Board_ColumnToPixelX(Board* board, int column, int row);
int Board_ColumnToPixelY(Board* board, int column, int row);
int Zombie_BobsledPosition(Zombie* zombie);

namespace {
constexpr int kGateCloses = 2, kRakeWaits = 26, kRakeLies = 27, kRakeSwings = 28, kBrainEaten = 29;

Particles* FindParticles(const App& app, std::uint32_t id) { return app.effects->particles->systems.Find(id); }
// The item's own animation, without asking whether it is still there.
Animation& OwnAnimation(const GridItem& item) { return item.app->effects->animations->block[item.animation & 0xFFFF]; }
void Play(Animation& a, const char* part, int loop, float rate) {
    a.rate = rate;
    a.at = 0;
    a.lastTime = -1;
    a.loop = loop;
    a.loops = 0;
    Reanim_SetTrackRange(&a, part, &a.firstFrame, &a.frameCount);
}
void EndParticles(GridItem& item) {
    if (Particles* system = FindParticles(*item.app, item.particles)) {
        ParticleSystem_End(system);
        item.particles = 0;
    }
}
}  // namespace

GridItem* GridItem_Construct(GridItem* item) {
    item->app = g_newRecordsApp;
    item->board = item->app->board;
    item->type = ItemKind::None;
    item->column = item->row = item->count = item->drawOrder = 0;
    item->gone = false;
    item->x = item->y = item->goalX = item->goalY = 0;
    item->animation = item->particles = 0;
    item->zombieInside = static_cast<ZombieKind>(-1);
    item->plantInside = PlantKind::None;
    item->inside = 0;
    item->lit = false;
    item->light = item->sunInside = item->trailLength = 0;
    return item;
}
REPLACE(0x451B70, 0, GridItem_Construct, eax)

void GridItem_Remove(GridItem* item) {
    item->gone = true;
    if (Animation* a = FindAnimation(*item->app, item->animation)) {
        Reanim_Free(a);
        item->animation = 0;
    }
    EndParticles(*item);
}
REPLACE_VOID(0x451BD0, 0, GridItem_Remove, esi)

void GridItem_ClosePortal(GridItem* gate) {
    if (Animation* a = FindAnimation(*gate->app, gate->animation)) Play(*a, "anim_dissapear", 3, 12);
    EndParticles(*gate);
    gate->look = kGateCloses;
}
REPLACE_VOID(0x452F50, 0, GridItem_ClosePortal, esi)

// Once it is open it pulses, with a glow over it; once it has closed it goes.
void GridItem_UpdatePortal(GridItem* gate) {
    Animation& a = OwnAnimation(*gate);
    if (gate->look == kGateCloses) {
        if (a.loops > 0) GridItem_Remove(gate);
        return;
    }
    if (a.loop != 3 || a.loops <= 0) return;
    Play(a, "anim_pulse", 0, 12);
    const bool square = gate->type == ItemKind::SquareGate;
    float x = static_cast<float>(gate->column * 80.0_r + 13.0_r), y = static_cast<float>(Board_ColumnToPixelY(gate->board, 0, gate->row) - 39.0_r);
    if (square) {
        x = static_cast<float>(x - 8.0);
        y = static_cast<float>(y + 15.0);
    }
    gate->particles = Effects_AddParticles(gate->app->effects->particles, x, y, 0, square ? 84 : 83)->id;
}
REPLACE_VOID(0x453000, 0, GridItem_UpdatePortal, edi)

// The first zombie of the row that touches the rake.
Zombie* GridItem_RakeFindZombie(GridItem* rake) {
    const int x = Whole(rake->x), end = x + 63;
    for (Zombie& z : Each<Zombie>(rake->board)) {
        if (z.gone || IsDying(z) || Zombie_BobsledPosition(&z) != -1 || z.row != rake->row || !Zombie_CanBeTarget(&z, 1)) continue;
        Rect body;
        Zombie_HitBox(&body, &z);
        if (Overlap(x, end, body.x, body.x + body.width) >= 0) return &z;
    }
    return nullptr;
}
REPLACE(0x4532A0, 4, GridItem_RakeFindZombie, s0)

void GridItem_UpdateRake(GridItem* rake) {
    if (rake->look == kRakeSwings) {
        if (Reanim_PassedTime(&OwnAnimation(*rake), 0.8f)) {
            if (Zombie* z = GridItem_RakeFindZombie(rake)) {
                Zombie_TakeDamage(z, 0, 1800);
                App_PlaySoundGroup(rake->app, 48);
            }
        }
        if (--rake->count == 0) GridItem_Remove(rake);
    } else if (IsOneOf(rake->look, kRakeWaits, kRakeLies) && GridItem_RakeFindZombie(rake)) {
        OwnAnimation(*rake).rate = 20;
        rake->count = 200;
        rake->look = kRakeSwings;
        PlayGroup(*rake->app, 47);
    }
}
REPLACE_VOID(0x453380, 0, GridItem_UpdateRake, eax)

// A lantern plant within one square lets see what is in a vase.
void GridItem_UpdateVaseLight(GridItem* vase) {
    const App& app = *vase->app;
    bool shine = app.developer && app.windows->keys[kKeyShift];
    if (!shine) {
        for (const Plant& p : Each<Plant>(vase->board)) {
            if (p.type != PlantKind::Plantern || IsAbsent(p)) continue;
            const int across = p.column - vase->column, down = p.row - vase->row;
            if (across >= -1 && across <= 1 && down >= -1 && down <= 1) { shine = true; break; }
        }
    }
    if (shine && vase->light < 50) ++vase->light;
    if (!shine && vase->light > 0) --vase->light;
}
REPLACE_VOID(0x453120, 0, GridItem_UpdateVaseLight, edi)

void GridItem_Update(GridItem* item) {
    if (Animation* a = FindAnimation(*item->app, item->animation)) Reanim_Update(a);
    if (Particles* system = FindParticles(*item->app, item->particles)) Particles_UpdateSystem(system);
    if (IsOneOf(item->type, ItemKind::RoundGate, ItemKind::SquareGate)) GridItem_UpdatePortal(item);
    if (item->type == ItemKind::Vase) GridItem_UpdateVaseLight(item);
    if (item->type == ItemKind::Rake) GridItem_UpdateRake(item);
    if (item->type != ItemKind::Brain) return;
    if (item->look == kBrainEaten && --item->count <= 0) GridItem_Remove(item);
    if (item->light > 0) --item->light;  // it flashes when bitten
}
REPLACE_VOID(0x4531E0, 0, GridItem_Update, eax)

// Earth thrown up and a sound, as a grave comes out of the ground.
void GridItem_GraveEffects(GridItem* grave) {
    Board* board = grave->board;
    const Shift shift = board->squareShift[grave->column][grave->row];
    const int left = Board_ColumnToPixelX(board, grave->column, grave->row), top = Board_ColumnToPixelY(board, grave->column, grave->row);
    Effects_AddParticles(grave->app->effects->particles, static_cast<float>(left + shift.x + 14), static_cast<float>(top + shift.y + 78), grave->drawOrder + 1, 20);
    PlayGroup(*grave->app, 80);
}
REPLACE_VOID(0x452C80, 4, GridItem_GraveEffects, s0)
}  // namespace pvzre

// The animation above the upper edge of a dialog (re/dialogs.md).
#include "game/dialogs/dialog_shared.h"

namespace pvzre {
namespace {
constexpr std::uint32_t kCoverTable = 0x6F1E70;
constexpr int kLyingZombie = 30;  // the animation
const char* const kPart = reinterpret_cast<const char*>(0x6EDFD8);
void FreeAnimation(DialogCover* cover) {
    if (!cover->animation) return;
    Reanim_RemoveFromPool(cover->app->effects->animations, cover->animation);
    cover->animation = nullptr;
}
}  // namespace

DialogCover* DialogCover_Construct(DialogCover* cover) {
    Widget_Construct(cover);
    cover->app = g_program;
    cover->x = cover->y = 0;
    cover->animation = nullptr;
    cover->owner = nullptr;
    cover->takesMouse = cover->cutsToSize = false;
    cover->seeThrough = true;
    SetTable(cover, kCoverTable);
    return cover;
}
REPLACE(0x45DBD0, 0, DialogCover_Construct, esi)

void DialogCover_Destruct(DialogCover* cover) {
    SetTable(cover, kCoverTable);
    FreeAnimation(cover);
    Widget_Destruct(cover);
}
REPLACE_VOID(0x45DC40, 4, DialogCover_Destruct, s0)

void DialogCover_SetAnimation(DialogCover* cover, float x, float y) {
    cover->x = x;
    cover->y = y;
    Pool<Animation>* const pool = cover->app->effects->animations;
    Animation* const animation = Effects_AddReanim(pool);
    animation->pool = pool;
    animation->drawOrder = 0;
    Reanim_EnsureLoaded(kLyingZombie, 0);
    animation->kind = kLyingZombie;
    Reanim_Initialise(animation, &g_animationData[kLyingZombie], x, y);
    cover->animation = animation;
    animation->loop = 0;
    cover->animation->hanging = true;
    if (Reanim_HasTrack(cover->animation, kPart)) Reanim_SetPart(cover->animation, kPart);
    constexpr int kSize = 10;
    const int down = Truncated(y);
    Put(cover, Truncated(x), down, kSize, kSize);
}
REPLACE_VOID(0x45DCB0, 12, DialogCover_SetAnimation, s0, s1, s2)

void DialogCover_Draw(DialogCover* cover, Graphics* g) {
    if (cover->animation) Reanim_DrawAll(cover->animation, g);
}
REPLACE_VOID(0x45DDB0, 4, DialogCover_Draw, ecx, s0)

void DialogCover_Update(DialogCover* cover) {
    if (!cover->animation) return;
    Reanim_Update(cover->animation);
    Tell(cover->parent, slot::Mark);
}
REPLACE_VOID(0x45DDD0, 0, DialogCover_Update, ecx)

DialogCover* DialogCover_Delete(DialogCover* object, int how) { return EndAndFree(object, how, DialogCover_Destruct); }
REPLACE(0x45DC20, 4, DialogCover_Delete, ecx, s0)
}  // namespace pvzre

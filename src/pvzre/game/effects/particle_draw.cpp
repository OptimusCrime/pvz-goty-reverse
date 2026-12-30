// Drawing particle systems: emitters in their order, in each the newest particle first (re/particles.md, "Drawing").
#include "game/modes/mode_drawing.h"
#include "game/effects/particle_shared.h"
#include "game/effects/triangles_shared.h"

namespace pvzre {
void Triangles_AddPicture(const int* clip, Triangles* triangles, Graphics* g, void* picture, const float* matrix, const Colour* colour, int mode, const Rect* part);

namespace effects {
// A picture as far as cells matter.
struct CellPicture { char head[0x2C]; int rows, columns; };
ORIGINAL(0x5A1320, int, Image_CellWidth, (const CellPicture* picture), REG(ecx, 0))
ORIGINAL(0x5A1300, int, Image_CellHeight, (const CellPicture* picture), REG(ecx, 0))
ORIGINAL(0x59EAA0, const Colour*, Graphics_GetColor, (Graphics* g), REG(ecx, 0))
ORIGINAL(0x5F6B40, void, Matrix3_ConstructEmpty, (float* matrix), REG(ecx, 0))
void TriangleGroup_Clear(Triangles* triangles);

namespace {
constexpr int kAddedToWhatIsBelow = 1, kNoFixedFrame = -1, kBrightest = 255;

int& ModeOf(Graphics* g) { return reinterpret_cast<int*>(g)[0x44 / 4]; }
int PartOfFrames(float part, int frames) {
    const int frame = Whole(static_cast<double>(part) * frames);
    return frame <= 0 ? 0 : frame < frames - 1 ? frame : frames - 1;
}
int FrameNow(const Particle& p, const Emitter& e) {
    const EmitterKind& kind = KindOf(e);
    if (e.fixedFrame != kNoFixedFrame) return e.fixedFrame;
    if (IsGiven(kind.frameRate)) return PartOfFrames(p.frameShare, kind.frames);
    return kind.animated ? PartOfFrames(p.time, kind.frames) : p.frame;
}
// The cell of the picture without what is cut off at its edges. The rest is drawn half the cut further on: the place is that of the middle.
Rect PartToDraw(const Particle& p, const Emitter& e, const CellPicture& picture, ParticleLook* look) {
    const EmitterKind& kind = KindOf(e);
    const int width = Image_CellWidth(&picture), height = Image_CellHeight(&picture);
    int column = FrameNow(p, e) + kind.column, row = kind.row;
    if (column >= picture.columns) column = picture.columns - 1;
    if (row >= picture.rows) row = picture.rows - 1;
    const float top = ValueOf(kind.cutTop, p.time, p.cutTopChance), bottom = ValueOf(kind.cutBottom, p.time, p.cutBottomChance);
    const float left = ValueOf(kind.cutLeft, p.time, p.cutLeftChance), right = ValueOf(kind.cutRight, p.time, p.cutRightChance);
    const double fromLeft = static_cast<double>(width) * left, fromTop = static_cast<double>(height) * top;
    look->x = static_cast<float>(look->x + fromLeft);
    look->y = static_cast<float>(look->y + fromTop);
    Rect part;
    part.x = column * width + Rounded(static_cast<float>(fromLeft));
    part.y = row * height + Rounded(static_cast<float>(fromTop));
    part.width = width - Rounded(static_cast<float>((static_cast<double>(left) + right) * width));
    part.height = height - Rounded(static_cast<float>((static_cast<double>(top) + bottom) * height));
    return part;
}
// The whole page in the particle's colour, wherever the page has been moved to.
void FillPage(Graphics* g, const Colour* colour, int mode) {
    const Colour before = *Graphics_GetColor(g);
    const int modeBefore = ModeOf(g);
    Graphics_SetColor(g, colour);
    ModeOf(g) = mode;
    Graphics_FillRect(g, Whole(-g->x), Whole(-g->y), kPageWidth, kPageHeight);
    Graphics_SetColor(g, &before);
    ModeOf(g) = modeBefore;
}
int ColourPart(float value) {
    const int whole = Rounded(value);
    return whole <= 0 ? 0 : whole < kBrightest ? whole : kBrightest;
}
}  // namespace

void Particle_DrawImage(ParticleLook* look, const Particle* particle, Graphics* g, const Colour* colour, Triangles* triangles) {
    const Emitter& e = *particle->emitter;
    const EmitterKind& kind = KindOf(e);
    const CellPicture* const picture = static_cast<const CellPicture*>(e.picture ? e.picture : kind.picture);
    if (!picture) return;
    const Rect part = PartToDraw(*particle, e, *picture, look);
    if (kind.flags & kWholePixels) {
        look->x = static_cast<float>(Rounded(look->x));
        look->y = static_cast<float>(Rounded(look->y));
    }
    const int mode = kind.flags & kAddsLight ? kAddedToWhatIsBelow : ModeOf(g);
    if (kind.flags & kFillsScreen) {
        Triangles_DrawAll(triangles, g);
        FillPage(g, colour, mode);
        return;
    }
    float matrix[9];
    Matrix3_ConstructEmpty(matrix);
    Matrix_FromScaleAngle(matrix, look->x, look->y, look->angle, look->scale, static_cast<float>(static_cast<double>(look->stretch) * look->scale));
    const auto add = [&](int how) { Triangles_AddPicture(g->look, triangles, g, const_cast<CellPicture*>(picture), matrix, colour, how, &part); };
    add(mode);
    if (e.extraLight) add(kAddedToWhatIsBelow);
}
REPLACE_VOID(0x526590, 0, Particle_DrawImage, eax, ecx, s0, s1, s2)

// One that another is taking the place of is not drawn: the other one shows both.
void Particle_Draw(Emitter* emitter, Particle* particle, Graphics* g, Triangles* triangles) {
    ParticleLook look;
    if (particle->fadeTime > 0 || !Particle_ValuesNow(particle, &look)) return;
    const Colour colour{ColourPart(look.colour[0]), ColourPart(look.colour[1]), ColourPart(look.colour[2]), ColourPart(look.colour[3])};
    if (colour.alpha == 0) return;
    look.x = static_cast<float>(static_cast<double>(g->x) + look.x);
    look.y = static_cast<float>(static_cast<double>(g->y) + look.y);
    const Particle* shown = particle;  // without a picture of its own it has that of the one it comes from
    if (!emitter->picture && !KindOf(*emitter).picture) shown = PoolsOf(*emitter).particles.Find(particle->fadesFrom);
    if (shown) Particle_DrawImage(&look, shown, g, &colour, triangles);
}
REPLACE_VOID(0x526980, 8, Particle_Draw, ebx, edi, s0, s1)

void Emitter_Draw(Emitter* emitter, Graphics* g) {
    const int flags = KindOf(*emitter).flags;
    if (flags & kOnlyWithout3D && App_Is3D(g_newRecordsApp)) return;
    if (flags & kOnlyWith3D && !App_Is3D(g_newRecordsApp)) return;
    Triangles triangles;
    TriangleGroup_Clear(&triangles);
    EachParticle(emitter, [&](Particle& p) { Particle_Draw(emitter, &p, g, &triangles); });
    Triangles_DrawAll(&triangles, g);
}
REPLACE_VOID(0x526B10, 4, Emitter_Draw, ecx, s0)

void ParticleSystem_Draw(Particles* system, Graphics* g) { EachEmitter(system, [&](Emitter& e) { Emitter_Draw(&e, g); }); }
REPLACE_VOID(0x526AE0, 0, ParticleSystem_Draw, edi, ebx)
}  // namespace effects
}  // namespace pvzre

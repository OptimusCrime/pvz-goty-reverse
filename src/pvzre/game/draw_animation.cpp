// One part of a running animation: where its picture lies, and drawing it (re/animation.md, re/drawing_details.md).
#include "game/animation_shared.h"
#include "game/mode_drawing.h"
#include "game/draw_shared.h"

namespace pvzre {
struct Triangles;  // pieces of one picture, collected to be drawn at once
struct ImageFont;
void Text_DrawWithTransform(const Text* text, Graphics* g, ImageFont* font, const float* matrix, const Colour* colour);
void Reanim_TrackState(Animation* animation, int track, AnimationFrame* out);
void Reanim_InterpolateTrack(const AnimationFrame* frame, float* matrix);
ORIGINAL(0x59EAC0, void, Graphics_SetDrawMode, (Graphics* g, int mode), STACK(1) REG(ecx, 0))
ORIGINAL(0x59F2C0, void, Graphics_DrawImagePart, (Graphics* g, void* picture, int x, int y, const Rect* part), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59F850, void, Graphics_DrawImagePartStretched, (Graphics* g, void* picture, const Rect* to, const Rect* part), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5A1320, int, Image_CellWidth, (void* picture), REG(ecx, 0))
ORIGINAL(0x5A1300, int, Image_CellHeight, (void* picture), REG(ecx, 0))
ORIGINAL(0x44A8A0, void, Triangles_DrawAll, (Triangles* triangles, Graphics* g), STACK(1) REG(esi, 0))
ORIGINAL(0x44A9C0, void, Triangles_AddPicture, (const int* clip, Triangles* triangles, Graphics* g, void* picture, const float* matrix, const Colour* colour, int mode, const Rect* part),
    STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) REG(eax, 0) REG(edi, 1))
ORIGINAL(0x44BA30, void*, Filter_GetPicture, (int kind, void* picture), STACK(1) REG(eax, 0))

namespace {
constexpr double kHalf = 0.5;
constexpr int kWhitened = 2, kNoFilter = -1;
// Where the pictures of one animation lie in the picture they were gathered in. A frame then has a number instead of a picture.
struct AtlasCell { Rect part; void* picture; };
struct Atlas { AtlasCell cells[64]; int count; void* picture; };
static_assert(sizeof(AtlasCell) == 0x14);
struct FileOfKind { const char* name; int unused; int flags; };

AtlasCell* CellOfNumber(void* atlas, void* number) {
    constexpr int kHighestNumber = 1000;
    const int n = static_cast<int>(reinterpret_cast<std::intptr_t>(number));
    return atlas && n != 0 && n <= kHighestNumber ? &static_cast<Atlas*>(atlas)->cells[n - 1] : nullptr;
}
AnimationFrame NothingSet() { return {kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, nullptr, nullptr, names::emptyText}; }
void AddTo(float& to, double value) { to = static_cast<float>(value + to); }
int AscentOf(void* font) { return static_cast<const int*>(font)[1]; }
bool HasText(const AnimationFrame& frame) { return frame.font && *frame.text; }
}  // namespace

// From the middle of the part's picture to the page the animation is drawn on.
void Reanim_TrackPictureMatrix(Animation* animation, int number, float* out) {
    AnimationFrame frame = NothingSet();
    Reanim_TrackState(animation, number, &frame);
    const int shown = Rounded(frame.shown);
    const AtlasCell* cell = CellOfNumber(animation->data->atlas, frame.picture);
    void* const picture = cell ? cell->picture : frame.picture;
    SetIdentity(out);
    if (picture && shown >= 0) {
        const int width = Image_CellWidth(picture), height = Image_CellHeight(picture);
        AddTo(out[2], static_cast<float>(width * kHalf));
        AddTo(out[5], static_cast<float>(height * kHalf));
    } else if (HasText(frame)) AddTo(out[5], static_cast<float>(AscentOf(frame.font)));
    float now[9];
    Reanim_InterpolateTrack(&frame, now);
    Matrix_Multiply(out, now, out);
    Matrix_Multiply(out, animation->matrix, out);
    const AnimationTrack& track = animation->tracks[number];
    AddTo(out[2], static_cast<float>(track.shakenX - kHalf));
    AddTo(out[5], static_cast<float>(track.shakenY - kHalf));
}
REPLACE_VOID(0x47ABA0, 8, Reanim_TrackPictureMatrix, s0, eax, s1)

// One picture through a matrix. Without a graphics card some animations are only copied where nothing is turned or coloured, which is faster.
void Animation_DrawPicture(Animation* animation, const Rect* part, const float* matrix, Graphics* g, void* picture, const Rect* clip, const Colour* colour, int mode) {
    constexpr int kCopiedWhenPlain = 2;
    const FileOfKind& file = static_cast<const FileOfKind*>(g_animationFiles)[animation->kind];
    const bool plain = !App_Is3D(g_newRecordsApp) && (file.flags & kCopiedWhenPlain) && AlmostEqual(matrix[1], 0) && AlmostEqual(matrix[3], 0) && 0 < matrix[0] && 0 < matrix[4] && SameColour(*colour, g_white);
    if (!plain) return Image_DrawTransformed(picture, g, part, matrix, reinterpret_cast<const int*>(clip), colour, mode);
    const float scaleX = matrix[0], scaleY = matrix[4];
    const int x = Rounded(static_cast<float>(matrix[2] - static_cast<double>(part->width) * scaleX * kHalf));
    const int y = Rounded(static_cast<float>(matrix[5] - static_cast<double>(part->height) * scaleY * kHalf));
    const int modeBefore = Graphics_GetDrawMode(g);
    Graphics_SetDrawMode(g, mode);
    const Rect clipBefore = ClipOf(*g);
    Graphics_SetClipRectOf(g, clip);
    if (AlmostEqual(scaleX, 1) && AlmostEqual(scaleY, 1)) Graphics_DrawImagePart(g, picture, x, y, part);
    else {
        const Rect to{x, y, Rounded(static_cast<float>(static_cast<double>(part->width) * scaleX)), Rounded(static_cast<float>(static_cast<double>(part->height) * scaleY))};
        Graphics_DrawImagePartStretched(g, picture, &to, part);
    }
    Graphics_SetDrawMode(g, modeBefore);
    Graphics_SetClipRectOf(g, &clipBefore);
}
REPLACE_VOID(0x47A0E0, 16, Animation_DrawPicture, eax, ecx, edx, esi, s0, s1, s2, s3)

// One part: plain, then once more added to itself where the animation glows, then white over it. False: it is not to be seen.
bool Animation_DrawTrack(Animation* animation, Graphics* g, int number, Triangles* triangles) {
    const AnimationTrack& track = animation->tracks[number];
    AnimationFrame frame = NothingSet();
    Reanim_TrackState(animation, number, &frame);
    int cellNumber = Rounded(frame.shown);
    if (cellNumber < 0) return false;

    Colour colour{track.colour[0], track.colour[1], track.colour[2], track.colour[3]};
    if (!track.ownColour) colour = Mixed(*reinterpret_cast<const Colour*>(animation->tint), colour);
    if (IsTinted(*g)) colour = Mixed(ColourOf(*g), colour);
    const int alpha = ToByte(Rounded(static_cast<float>(static_cast<double>(colour.alpha) * frame.alpha)));
    if (alpha <= 0) return false;
    colour.alpha = alpha;
    Colour added{0, 0, 0, kFull}, overlay{0, 0, 0, kFull};
    if (animation->hasAdded) added = {animation->added[0], animation->added[1], animation->added[2], ShareOf(animation->added[3], alpha)};
    if (animation->hasOverlay) overlay = {animation->overlay[0], animation->overlay[1], animation->overlay[2], ShareOf(animation->overlay[3], alpha)};
    const Rect clip = track.drawnAsWater ? Rect{0, 0, 800, 600} : ClipOf(*g);

    void* const atlas = animation->data->atlas;
    const AtlasCell* cell = CellOfNumber(atlas, frame.picture);
    void* picture = cell ? cell->picture : frame.picture;
    if (track.picture) cell = nullptr;

    float matrix[9];
    SetIdentity(matrix);
    bool wholeScreen = false;
    if (picture) {
        const int width = Image_CellWidth(picture), height = Image_CellHeight(picture);
        AddTo(matrix[2], static_cast<float>(width * kHalf));
        AddTo(matrix[5], static_cast<float>(height * kHalf));
    } else if (HasText(frame)) {
        constexpr int kWidth = 0x1C;
        Words words(frame.text);
        const int width = CallVirtual<int>(frame.font, kWidth, static_cast<Text*>(&words));
        AddTo(matrix[2], -static_cast<float>(width * kHalf));
        AddTo(matrix[5], static_cast<float>(AscentOf(frame.font)));
    } else {
        if (!SameName(TrackOf(animation, number).name, "fullscreen")) return false;
        wholeScreen = true;
    }
    if (atlas && !cell) Triangles_DrawAll(triangles, g);  // what was collected lies under this part

    float now[9];
    Reanim_InterpolateTrack(&frame, now);
    Matrix_Multiply(matrix, now, matrix);
    Matrix_Multiply(matrix, animation->matrix, matrix);
    const float moveX = static_cast<float>(static_cast<double>(track.shakenX) + g->x - kHalf), moveY = static_cast<float>(static_cast<double>(track.shakenY) + g->y - kHalf);
    AddTo(matrix[2], moveX);
    AddTo(matrix[5], moveY);

    const int filter = static_cast<int>(animation->colour);
    if (cell) {
        const Rect part = cell->part;
        const int* const within = reinterpret_cast<const int*>(&clip);
        void* whole = static_cast<Atlas*>(atlas)->picture;
        if (filter != kNoFilter) whole = Filter_GetPicture(filter, whole);
        Triangles_AddPicture(within, triangles, g, whole, matrix, &colour, ModeOf(*g), &part);
        if (animation->hasAdded && !track.plain) Triangles_AddPicture(within, triangles, g, whole, matrix, &added, kAdded, &part);
        if (animation->hasOverlay) Triangles_AddPicture(within, triangles, g, Filter_GetPicture(kWhitened, whole), matrix, &overlay, kLaidOver, &part);
    } else if (picture) {
        if (track.picture) picture = track.picture;
        if (filter != kNoFilter) picture = Filter_GetPicture(filter, picture);
        for (const int columns = CellsOf(picture).columns; cellNumber >= columns;) cellNumber = static_cast<int>(static_cast<std::uint32_t>(cellNumber) - columns);  // a picture has at least one
        const int width = Image_CellWidth(picture), height = Image_CellHeight(picture);
        const Rect part{width * cellNumber, 0, width, height};
        Animation_DrawPicture(animation, &part, matrix, g, picture, &clip, &colour, ModeOf(*g));
        if (animation->hasAdded) Animation_DrawPicture(animation, &part, matrix, g, picture, &clip, &added, kAdded);
        if (animation->hasOverlay) Animation_DrawPicture(animation, &part, matrix, g, Filter_GetPicture(kWhitened, picture), &clip, &overlay, kLaidOver);
    } else if (HasText(frame)) {
        { Words words(frame.text); Text_DrawWithTransform(&words, g, static_cast<ImageFont*>(frame.font), matrix, &colour); }
        if (animation->hasAdded) {
            const int modeBefore = ModeOf(*g);
            Graphics_SetDrawMode(g, kAdded);
            { Words words(frame.text); Text_DrawWithTransform(&words, g, static_cast<ImageFont*>(frame.font), matrix, &added); }
            Graphics_SetDrawMode(g, modeBefore);
        }
    } else if (wholeScreen) {
        const Colour colourBefore = *Graphics_GetColor(g);
        Graphics_SetColor(g, &colour);
        Graphics_FillRect(g, Whole(-g->x), Whole(-g->y), 800, 600);
        Graphics_SetColor(g, &colourBefore);
    }
    return true;
}
REPLACE(0x47A310, 16, Animation_DrawTrack, s0, s1, s2, s3)
}  // namespace pvzre

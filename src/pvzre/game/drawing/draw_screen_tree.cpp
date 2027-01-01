// The tree that talks (re/board_small_parts.md).
#include "framework/tables/font_tables.h"
#include "framework/widgets/widget_records.h"
#include "framework/misc/text_print.h"
#include "framework/graphics/graphics_shared.h"
#include "game/drawing/draw_screens.h"

namespace pvzre {
namespace graphics { struct ImageFont; }
bool Board_HitTest(Board* board, int x, int y, struct Hit* hit);
void Reanim_Draw(Animation* animation, Graphics* g, int group);
float Curve_Triangle(float at);
void Text_DrawWithTransform(const Text* text, Graphics* g, graphics::ImageFont* font, const float* matrix, const Colour* colour);

namespace {
enum State { kGrows = 11, kSays = 12, kSaysAgain = 14 };
enum Layer { kBehind = 1, kLeaves = 2, kFace = 3, kFront = 4 };
constexpr std::uintptr_t kFigureFont = 0x72EF94;
struct HitThing { void* what; int kind; };

// With the food in hand over it.
bool IsPointed(Challenge* tree) {
    constexpr int kTree = 21, kFood = 17;
    const WidgetManager* const keys = tree->app->windows;
    HitThing hit;
    Board_HitTest(tree->board, keys->mouseX - tree->board->place.x, keys->mouseY - tree->board->place.y, reinterpret_cast<struct Hit*>(&hit));
    return hit.kind == kTree && static_cast<int>(tree->board->hand->holds) == kFood;
}
void Lighten(Animation* animation, int light) {
    animation->added[0] = animation->added[1] = animation->added[2] = kFull;
    animation->added[3] = light;
    animation->hasAdded = true;
}
void DrawWords(Challenge* tree, Graphics* g, int height) {
    constexpr int kMiddle = 5;
    const Shift at = height < 7 ? Shift{400, 152} : height < 12 ? Shift{395, 60} : Shift{390, 52};
    Graphics_DrawImage(g, PictureAt(0x72F6F0), at.x, at.y);
    MadeText words;
    Text_Format(&words, GameText(0x6ED2AC), tree->line);
    const Rect frame{at.x + 25, at.y + 6, 233, 144};
    Text_DrawWrapped(&words, &frame, &g_black, g, PictureAt(0x72EC00), kMiddle, false);
}
// The number swells while the tree grows.
float NumberSize(int time) {
    const float part = static_cast<float>((time - 55) / -35.0);
    if (part <= 0 || part >= 1) return 1;
    return static_cast<float>(Curve_Triangle(part) * 0.20000004768371582_r + 1.0_r);
}
void DrawHeight(Graphics* g, int height, float size) {
    MadeText line;
    {
        const OwnText pattern(GameText(0x6ED2CC));
        Text_ReplaceNumber(&line, &pattern, GameText(0x6ED2C0), height);
    }
    const int letters = CallVirtual(PictureAt(kFigureFont), &FontTable::StringWidth, &line);
    const float width = static_cast<float>(static_cast<Real>(letters) * size), tall = static_cast<float>(static_cast<Real>(size) * static_cast<const graphics::Font*>(PictureAt(kFigureFont))->ascent);
    const float matrix[9] = {size, 0, static_cast<float>(400.0_r - width * 0.5_r), 0, size, static_cast<float>(tall * 0.5_r + 20.0_r), 0, 0, 1};
    const Colour white{kFull, kFull, kFull, kFull};
    Text_DrawWithTransform(&line, g, static_cast<graphics::ImageFont*>(PictureAt(kFigureFont)), matrix, &white);
}
}  // namespace

void TreeOfWisdom_Draw(Challenge* tree, Graphics* g) {
    constexpr int kShowsHeight = 50, kGrownAt = 30, kHigh = 18;
    const bool pointed = IsPointed(tree);
    Animation* const animation = &tree->app->effects->animations->block[tree->animation & 0xFFFF];
    animation->hasAdded = false;
    Reanim_Draw(animation, g, kBehind);
    for (const std::uint32_t& cloud : tree->clouds) Reanim_DrawAll(&tree->app->effects->animations->block[cloud & 0xFFFF], g);
    int height = tree->app->player->best[static_cast<int>(tree->app->mode)];
    if (pointed) Lighten(animation, height < kHigh ? 128 : 48);
    else animation->hasAdded = false;
    Reanim_Draw(animation, g, kLeaves);
    animation->hasAdded = false;
    Reanim_Draw(animation, g, kFace);
    if (pointed) Lighten(animation, 32);
    else animation->hasAdded = false;
    Reanim_Draw(animation, g, kFront);
    if (tree->state == kSays || tree->state == kSaysAgain) DrawWords(tree, g, height);
    float size = 1;
    if (tree->state == kGrows) {
        if (tree->stateTime > kGrownAt) --height;
        size = NumberSize(tree->stateTime);
    }
    if (height >= kShowsHeight) DrawHeight(g, height, size);
}
REPLACE_VOID(0x4307A0, 4, TreeOfWisdom_Draw, s0, ecx)
}  // namespace pvzre

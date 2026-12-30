// A box of any size drawn from nine parts of a picture: corners as they are, edges and middle repeated (re/framework_fonts.md).
#include "framework/graphics/graphics_shared.h"

namespace pvzre::graphics {
namespace {
constexpr int Pieces(int length, int piece) { return (length + piece - 1) / piece; }
}

void Graphics_DrawImageBoxPart(Graphics* g, const Rect* from, const Rect* to, Image* image) {
    if (from->width <= 0 || from->height <= 0) return;
    const int cornerWidth = from->width / 3, cornerHeight = from->height / 3;
    const int middleWidth = from->width - 2 * cornerWidth, middleHeight = from->height - 2 * cornerHeight;
    const int sourceX[] = {from->x, from->x + cornerWidth, from->x + cornerWidth + middleWidth}, sourceY[] = {from->y, from->y + cornerHeight, from->y + cornerHeight + middleHeight};
    const int left = to->x, top = to->y, right = to->x + to->width - cornerWidth, bottom = to->y + to->height - cornerHeight;
    const int insideX = left + cornerWidth, insideY = top + cornerHeight, insideWidth = to->width - 2 * cornerWidth, insideHeight = to->height - 2 * cornerHeight;
    const auto draw = [&](Graphics& on, int x, int y, int column, int row) {
        const Rect part{sourceX[column], sourceY[row], column == 1 ? middleWidth : cornerWidth, row == 1 ? middleHeight : cornerHeight};
        Graphics_DrawImagePart(&on, image, x, y, &part);
    };
    draw(*g, left, top, 0, 0);
    draw(*g, right, top, 2, 0);
    draw(*g, left, bottom, 0, 2);
    draw(*g, right, bottom, 2, 2);

    OwnGraphics between(g);  // left and right are cut
    Graphics_ClipRect(&between, insideX, top, insideWidth, to->height);
    for (int i = 0; i < Pieces(insideWidth, middleWidth); ++i) {
        draw(between, insideX + i * middleWidth, top, 1, 0);
        draw(between, insideX + i * middleWidth, bottom, 1, 2);
    }
    OwnGraphics beside(g);  // top and bottom are cut
    Graphics_ClipRect(&beside, left, insideY, to->width, insideHeight);
    for (int i = 0; i < Pieces(insideHeight, middleHeight); ++i) {
        draw(beside, left, insideY + i * middleHeight, 0, 1);
        draw(beside, right, insideY + i * middleHeight, 2, 1);
    }
    OwnGraphics middle(g);
    Graphics_ClipRect(&middle, insideX, insideY, insideWidth, insideHeight);
    for (int column = 0; column < Pieces(insideWidth, middleWidth); ++column)
        for (int row = 0; row < Pieces(insideHeight, middleHeight); ++row) draw(middle, insideX + column * middleWidth, insideY + row * middleHeight, 1, 1);
}
REPLACE_VOID(0x59FD40, 12, Graphics_DrawImageBoxPart, ecx, s0, s1, s2)

void Graphics_DrawImageBox(Graphics* g, const Rect* to, Image* image) {
    const Rect whole{0, 0, image->width, image->height};
    Graphics_DrawImageBoxPart(g, &whole, to, image);
}
REPLACE_VOID(0x59FD00, 8, Graphics_DrawImageBox, ecx, s0, s1)
}  // namespace pvzre::graphics

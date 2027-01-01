// Which textures a picture gets: their sizes, their format, when they are made anew (re/framework_textures.md, "The texture record").
#include "framework/tables/picture_tables.h"
#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/graphics/direct3d_shared.h"

namespace pvzre::graphics {
namespace {
constexpr int kUsualPiece = 64, kMostSide = 1024, kColours = 256, kPaletteBytes = kColours * 4;
inline bool& g_bestSidesKnown = GameVariable<bool>(0x7E3E80);
inline int (&g_bestSides)[kMostSide] = GameVariable<int[kMostSide]>(0x7E3F18);

inline void Pieces_Construct(Row<TexturePiece>* row) { return Same<void>(containers::PieceVector_Construct, row); }
inline void Pieces_Free(Row<TexturePiece>* row) { return Same<void>(containers::PieceVector_Free, row); }
inline void Pieces_Resize(Row<TexturePiece>* row, int count) { containers::PieceVector_Resize(reinterpret_cast<containers::PieceVector*>(row), static_cast<containers::Size>(count), {nullptr, 0, 0}); }
struct PiecePlace { void* owner; TexturePiece* piece; };
inline void Pieces_Erase(Row<TexturePiece>* row, PiecePlace* after, void* owner, TexturePiece* from, void* owner2, TexturePiece* to) { pvzre::containers::PieceVector_Erase(reinterpret_cast<containers::PieceVector*>(row), reinterpret_cast<containers::PiecePlace*>(after), containers::PlaceAt<containers::PiecePlace>(owner, from), containers::PlaceAt<containers::PiecePlace>(owner2, to)); }

int BytesOf(int format) { return format == kNumbered ? 1 : format == k565 || format == k4444 ? 2 : 4; }
}  // namespace

int D3DInterface_NextPowerOfTwo(int value) {
    int power = 1;
    while (power < value) power <<= 1;
    return power;
}
REPLACE(0x5699A0, 0, D3DInterface_NextPowerOfTwo, s0)

bool D3DInterface_IsPowerOfTwo(int value) {
    int ones = 0;
    for (; value > 0; value >>= 1) ones += value & 1;
    return ones == 1;
}
REPLACE(0x5699D0, 0, D3DInterface_IsPowerOfTwo, s0)

namespace {
// The side of the pieces for each length: the next power of two. If too much of it would stay empty it is halved, until the rest is small or fills a texture.
void FindBestSides() {
    int power = 1;
    for (int length = 0; length < kMostSide; ++length) {
        if (length > power) power <<= 1;
        int side = power;
        if (side - length > kUsualPiece) {
            const auto fits = [&] { const int rest = length % side; return rest < kUsualPiece || D3DInterface_IsPowerOfTwo(rest); };
            do side >>= 1;
            while (!fits());
        }
        g_bestSides[length] = side;
    }
}
}  // namespace

// From the size of a picture, or of the rest at its edge, to that of a texture.
void D3DInterface_GetBestTextureSize(int* width, int* height, bool isRest, bool powersOfTwo, int switches) {
    if (switches & kSmallPieces) {
        *width = *height = kUsualPiece;
        return;
    }
    if (!g_bestSidesKnown) {
        g_bestSidesKnown = true;
        FindBestSides();
    }
    int w = *width, h = *height;
    if (powersOfTwo) {
        const bool wholes = isRest || switches & kFewPieces;
        const auto side = [&](int length, int largest) { return length >= largest ? largest : wholes ? D3DInterface_NextPowerOfTwo(length) : g_bestSides[length]; };
        w = side(w, g_largestTextureWidth);
        h = side(h, g_largestTextureHeight);
    }
    if (w < g_smallestTextureWidth) w = g_smallestTextureWidth;
    if (h < g_smallestTextureHeight) h = g_smallestTextureHeight;
    if (w > h)
        while (w > g_largestTextureRatio * h) h <<= 1;
    else if (h > w)
        while (h > g_largestTextureRatio * w) w <<= 1;
    *width = w;
    *height = h;
}
REPLACE_VOID(0x569A10, 0, D3DInterface_GetBestTextureSize, s0, s1, s2, s3, s4)

TextureData* TextureData_Construct(TextureData* data) {
    Pieces_Construct(&data->pieces);
    data->width = data->height = data->across = data->down = 0;
    data->changes = data->bytes = 0;
    data->pieceWidth = data->pieceHeight = kUsualPiece;
    data->palette = nullptr;
    data->format = kNoFormat;
    data->switches = 0;
    return data;
}
REPLACE(0x569C40, 0, TextureData_Construct, ecx)

void TextureData_ReleaseTextures(TextureData* data) {
    for (const TexturePiece* piece = data->pieces.first; piece < data->pieces.behind; ++piece)
        if (piece->texture) CallDirectX(piece->texture, kRelease);
    PiecePlace after;
    Pieces_Erase(&data->pieces, &after, data->pieces.owner, data->pieces.first, data->pieces.owner, data->pieces.behind);
    data->bytes = 0;
    if (data->palette) CallDirectX(data->palette, kRelease);
    data->palette = nullptr;
}
REPLACE_VOID(0x569D70, 0, TextureData_ReleaseTextures, ecx)

void TextureData_Destruct(TextureData* data) {
    TextureData_ReleaseTextures(data);
    Pieces_Free(&data->pieces);
    Free_Block(data->pieces.owner);
}
REPLACE_VOID(0x569D00, 0, TextureData_Destruct, ecx)

// All pieces are alike but the last column, the last row and the corner, which take what is left.
void TextureData_SetDimensions(TextureData* data, const PixelImage* image) {
    const int width = image->width, height = image->height;
    const auto best = [&](int* w, int* h, bool isRest) { D3DInterface_GetBestTextureSize(w, h, isRest, true, data->switches); };
    data->pieceWidth = width;
    data->pieceHeight = height;
    best(&data->pieceWidth, &data->pieceHeight, false);

    int columnWidth = width % data->pieceWidth, columnHeight = data->pieceHeight;
    if (columnWidth > 0) best(&columnWidth, &columnHeight, true);
    else columnWidth = data->pieceWidth;
    int rowWidth = data->pieceWidth, rowHeight = height % data->pieceHeight;
    if (rowHeight > 0) best(&rowWidth, &rowHeight, true);
    else rowHeight = data->pieceHeight;
    int cornerWidth = columnWidth, cornerHeight = rowHeight;
    best(&cornerWidth, &cornerHeight, true);

    data->across = (width + data->pieceWidth - 1) / data->pieceWidth;
    data->down = (height + data->pieceHeight - 1) / data->pieceHeight;
    Pieces_Resize(&data->pieces, data->across * data->down);
    const int count = data->pieces.Count();
    TexturePiece* pieces = data->pieces.first;
    for (int i = 0; i < count; ++i) pieces[i] = {nullptr, data->pieceWidth, data->pieceHeight};
    for (int i = data->across - 1; i < count; i += data->across) {
        pieces[i].width = columnWidth;
        pieces[i].height = columnHeight;
    }
    for (int i = (data->down - 1) * data->across; i < count; ++i) {
        pieces[i].width = rowWidth;
        pieces[i].height = rowHeight;
    }
    pieces[count - 1].width = cornerWidth;
    pieces[count - 1].height = cornerHeight;
    data->scaleU = static_cast<float>(static_cast<double>(width) / data->pieceWidth);
    data->scaleV = static_cast<float>(static_cast<double>(height) / data->pieceHeight);
}
REPLACE_VOID(0x569EA0, 4, TextureData_SetDimensions, ecx, s0)

namespace {
// For the colours of a picture by number. If the card can not make one, no picture gets one any more.
bool MakePalette(const PixelImage& image, void* directDraw, void** palette) {
    constexpr int kWithAlpha = 0x444;
    std::uint32_t colours[kColours];
    for (int i = 0; i < kColours; ++i) colours[i] = SwappedRedBlue(image.colours[i]);
    const int answer = CallDirectX(directDraw, kDrawMakePalette, kWithAlpha, colours, palette, 0);
    if (answer >= 0) return true;
    Text error;
    DirectX_GetErrorName(&error, answer);
    g_textureFormats &= ~kNumbered;
    String_Free(&error);
    return false;
}
}  // namespace

void TextureData_CreateTextures(TextureData* data, PixelImage* image, void* device, void* directDraw) {
    CallVirtual(image, &MemoryPictureTable::DeleteSWBuffers);
    CallVirtual(image, &MemoryPictureTable::CommitBits);
    int format = k8888;
    if (!image->isPartlyClear && !image->hasClearPixels && g_textureFormats & k565 && !(image->flags & kWant8888)) format = k565;
    void* palette = nullptr;
    if (image->numbers && g_textureFormats & kNumbered && MakePalette(*image, directDraw, &palette)) format = kNumbered;
    if (image->flags & kWant4444 && format == k8888 && g_textureFormats & k4444) format = k4444;
    if (format == k8888 && !(g_textureFormats & k8888)) format = k4444;

    const bool anew = data->width != image->width || data->height != image->height || format != data->format || image->flags != data->switches;
    if (anew) {
        TextureData_ReleaseTextures(data);
        data->format = format;
        data->switches = image->flags;
        TextureData_SetDimensions(data, image);
    }
    data->palette = palette;  // the one before is not given back
    const int width = image->width, height = image->height;
    if (data->palette) data->bytes += kPaletteBytes;
    int i = 0;
    for (int y = 0; y < height; y += data->pieceHeight)
        for (int x = 0; x < width; x += data->pieceWidth, ++i) {
            TexturePiece& piece = data->pieces.first[i];
            if (anew) {
                piece.texture = D3DInterface_CreateTextureSurface(device, directDraw, piece.width, piece.height, format);
                if (!piece.texture) {
                    data->format = kNoFormat;  // it is tried again the next time
                    return;
                }
                if (data->palette) CallDirectX(piece.texture, kSurfaceSetPalette, data->palette);
                data->bytes += piece.width * piece.height * BytesOf(format);
            }
            D3DInterface_CopyImageToTexture(piece.texture, image, x, y, piece.width, piece.height, format);
        }
    data->width = image->width;
    data->height = image->height;
    data->changes = image->changes;
    data->format = format;
}
REPLACE_VOID(0x56A270, 12, TextureData_CreateTextures, ecx, s0, s1, s2)

void TextureData_CheckCreateTextures(TextureData* data, PixelImage* image, void* device, void* directDraw) {
    const bool isSame = data->format != kNoFormat && image->width == data->width && image->height == data->height && image->changes == data->changes && image->flags == data->switches;
    if (!isSame) TextureData_CreateTextures(data, image, device, directDraw);
}
REPLACE_VOID(0x56A6E0, 12, TextureData_CheckCreateTextures, ecx, s0, s1, s2)

// The piece with a point of the picture, and how much of the size asked for lies in it; its place in the texture as shares.
void* TextureData_GetTexture(const TextureData* data, int x, int y, int* width, int* height, float* left, float* top, float* right, float* bottom) {
    const TexturePiece& piece = data->pieces.first[y / data->pieceHeight * data->across + x / data->pieceWidth];
    const int fromX = x % data->pieceWidth, fromY = y % data->pieceHeight;
    const int toX = fromX + *width > piece.width ? piece.width : fromX + *width, toY = fromY + *height > piece.height ? piece.height : fromY + *height;
    const auto share = [](int part, int whole) { return static_cast<float>(static_cast<double>(part) / whole); };
    *width = toX - fromX;
    *height = toY - fromY;
    *left = share(fromX, piece.width);
    *top = share(fromY, piece.height);
    *right = share(toX, piece.width);
    *bottom = share(toY, piece.height);
    return piece.texture;
}
REPLACE(0x56A750, 32, TextureData_GetTexture, ecx, s0, s1, s2, s3, s4, s5, s6, s7)
}  // namespace pvzre::graphics

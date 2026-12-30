// The message over the lawn: on a dark band, with an outline, or as letters that fly in (re/text.md).
#include "game/board/board_drawing.h"
#include "game/drawing/draw_shared.h"

namespace pvzre {
struct ImageFont;
ORIGINAL(0x59EC10, void, Graphics_FillRectOf, (Graphics* g, const Rect* rect), STACK(1) REG(ecx, 0))
ORIGINAL(0x446170, void, String_AppendRepeated, (Text* text, int count, char letter), STACK(2) STACK(1) REG(ecx, 0))
void* Message_Font(Message* message);
int Board_WavesPerFlag(Board* board);
int Board_WavesPerFlagRound(Board* board);
void Reanim_TrackState(Animation* animation, int track, AnimationFrame* out);
void Reanim_InterpolateTrack(const AnimationFrame* frame, float* matrix);
void Text_DrawCentred(const Text* text, void* font, int x, Graphics* g, int y, int how, int red, int green, int blue, int alpha);
int Text_DrawWrapped(const Text* text, const Rect* frame, const Colour* colour, Graphics* g, void* font, int how, bool all);
void Text_DrawWithTransform(const Text* text, Graphics* g, ImageFont* font, const float* matrix, const Colour* colour);

namespace {
constexpr int kNotFlying = -1, kBlackPulse = 75;
inline void*& g_fontMoneyOutline = *reinterpret_cast<void**>(0x72F314);
inline void*& g_fontBig = *reinterpret_cast<void**>(0x72EF94);
inline const Colour& g_black = *reinterpret_cast<const Colour*>(0x7AACB8);
const char* const g_nothing = reinterpret_cast<const char*>(0x6EB2E8);
const char* const g_flagsPattern = reinterpret_cast<const char*>(0x6EC878);
const char* const g_oneFlag = reinterpret_cast<const char*>(0x6EC5C8);
const char* const g_manyFlags = reinterpret_cast<const char*>(0x6EC5B8);

struct Look { int y = 596, x = 400, band = 0, shift = 0, darkest = kFull; Colour colour{250, 250, 0, kFull}; bool fades = false; };
Look LookOf(int style) {
    constexpr Colour kPale{253, 245, 173, kFull};
    constexpr int kDarkest = 192, kUp = -4;
    if (style >= 1 && style <= 2) return {400, 400, 110, kUp, kDarkest, kPale};
    if (style >= 6 && style <= 8) return {527, 400, 55, kUp, kDarkest, kPale};
    if ((style >= 3 && style <= 11) || style == 18) return {476, 400, 100, kUp, kDarkest, kPale};
    if (style >= 12 && style <= 13) return {300, 400, 110, 0, kDarkest, kPale};
    if (style == 14) return {550, 400, 0, 0, kFull, {kFull, kFull, kFull, kFull}, true};
    if (style == 15) return {330, 400, 0, 0, kFull, {kFull, 0, 0, kFull}};
    Look plain;
    if (style == 16) { plain.y = 93; plain.x = 340; plain.darkest = 64; }
    if (style == 17) return {514, 400, 55, kUp, kDarkest, kPale};
    return plain;
}
}  // namespace

// The letters where their animations are; the last one is the end of the text. They draw together towards the middle while they come.
void Message_DrawLetters(Message* message, Graphics* g, void* font, const Colour* colour, float y) {
    constexpr int kLetterTrack = 2, kDrawnTogether = 0x60;
    int length = 0;
    while (message->words[length]) ++length;
    for (int i = 0; i <= length; ++i) {
        Effects* const effects = message->app->effects;
        Animation* const animation = effects ? effects->animations->Find(message->letters[i]) : nullptr;
        if (!animation) return;
        constexpr float kNotSet = -10000.0f;
        AnimationFrame frame{kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, nullptr, nullptr, g_nothing};
        Reanim_TrackState(animation, kLetterTrack, &frame);
        const int alpha = Nearest(static_cast<float>(static_cast<double>(colour->alpha) * frame.alpha));
        if (alpha <= 0) return;
        const Colour tint{colour->red, colour->green, colour->blue, ToByte(alpha)};
        frame.x = static_cast<float>(static_cast<double>(animation->moveX) + frame.x);
        frame.y = static_cast<float>(static_cast<double>(animation->moveY) + y - 300.0 + frame.y);
        if (message->flyingLetters == kDrawnTogether && message->duration - message->timeLeft < message->letterTime) {
            const float left = static_cast<float>(1.0 - animation->at);
            frame.x = static_cast<float>(static_cast<double>(animation->moveX) * left + frame.x);
        }
        float matrix[9];
        Reanim_InterpolateTrack(&frame, matrix);
        Words letter;
        String_AppendRepeated(&letter, 1, message->words[i]);
        Text_DrawWithTransform(&letter, g, static_cast<ImageFont*>(font), matrix, &tint);
    }
}
REPLACE_VOID(0x45F920, 20, Message_DrawLetters, s0, s1, s2, s3, s4)

void Message_Draw(Message* message, Graphics* g) {
    constexpr int kMiddle = 2, kMiddleCentred = 5, kFlagsStyle = 14, kFadePerUpdate = 15, kThereAndBack = 11;
    if (message->timeLeft <= 0) return;
    void* const font = Message_Font(message);
    void* const outlineFont = font == g_fontMoney ? g_fontMoneyOutline : nullptr;
    Look look = LookOf(message->style);
    if (message->flyingLetters != kNotFlying) {
        if (font == g_fontMoney) Message_DrawLetters(message, g, g_fontMoneyOutline, &g_black, static_cast<float>(look.y));
        Message_DrawLetters(message, g, font, &look.colour, static_cast<float>(look.y));
        return;
    }
    Colour outline{0, 0, 0, kFull};
    if (look.darkest != kFull)
        look.colour.alpha = outline.alpha = Curve_WholeNumber(0, kBlackPulse, message->app->board->counter % kBlackPulse, look.darkest, kFull, kThereAndBack);
    if (look.fades) look.colour.alpha = outline.alpha = ToByte(kFadePerUpdate * message->timeLeft);
    if (look.band > 0) {
        const Colour dark{0, 0, 0, 128};
        Rect band{0, look.y, 800, look.band};
        Graphics_SetColor(g, &dark);
        Graphics_FillRectOf(g, &band);
        band.y += look.shift;
        Words words(message->words);
        Text_DrawWrapped(&words, &band, &look.colour, g, font, kMiddleCentred, false);
    } else {
        const Rect frame{look.x - message->app->board->drawnX - 400, look.y - static_cast<const int*>(font)[1], 800, 600};
        if (outlineFont) { Words words(message->words); Text_DrawWrapped(&words, &frame, &outline, g, outlineFont, kMiddle, false); }
        Words words(message->words);
        Text_DrawWrapped(&words, &frame, &look.colour, g, font, kMiddle, false);
    }
    // In survival the flags done so far, from the second round on.
    const App& app = *message->app;
    if (message->style != kFlagsStyle || !IsSurvival(app.mode) || app.board->challenge->rounds <= 0) return;
    Board* const board = app.board;
    const int perFlag = Board_WavesPerFlag(board), flags = Board_WavesPerFlagRound(board) * board->challenge->rounds / perFlag;
    Words shown;
    {
        MadeWords count, line;
        Text_FormatCount(&count, flags, g_oneFlag, g_manyFlags);
        const Words pattern(g_flagsPattern);
        Text_ReplaceName(&line, &pattern, g_wordFlags, &count);
        String_AssignPart(&shown, &line, 0, -1);
    }
    if (shown.size == 0) return;
    Text_DrawCentred(&shown, g_fontBig, 400 - board->drawnX, g, look.y + 26, kMiddle, 224, 187, 98, look.colour.alpha);
}
REPLACE_VOID(0x45FC00, 8, Message_Draw, s0, s1)
}  // namespace pvzre

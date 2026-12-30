// Messages over the lawn: shown, their letters flying in and out (re/text.md).
#include "game/app/app_originals.h"

namespace pvzre {
void Message_Clear(Message* message);

namespace {
constexpr int kNone = -1, kFlyIn = 96, kAllAtOnce = 100, kUntilCleared = 10000, kEndsStop = 3;
void Copy(char* to, const char* from) { while ((*to++ = *from++) != 0) {} }
int DurationOf(int style, int before) {
    switch (style) {
        case 6: case 11: case 12: case 17: return 1500;
        case 1: case 3: case 4: case 7: case 9: case 10: case 13: return 500;
        case 14: case 18: return 250;
        case 2: case 5: case 8: return kUntilCleared;
        case 15: case 16: return 750;
        default: return before;
    }
}
}  // namespace

// If letters are still flying the new message waits until they are out.
void Message_Show(Message* message, const Text* text, int style) {
    MadeText words;
    Text_Lookup(&words, text);
    if (message->flyingLetters != kNone && message->timeLeft > 0) {
        message->nextStyle = style;
        Copy(message->nextWords, Letters(&words));
        const int out = message->letterTime + 101;
        if (message->timeLeft >= out) message->timeLeft = out;
        return;
    }
    Message_Clear(message);
    Copy(message->words, Letters(&words));
    message->style = style;
    message->flyingLetters = kNone;
    message->timeLeft = DurationOf(style, message->timeLeft);
    if (style == 15) message->flyingLetters = kFlyIn;
    if (message->flyingLetters != kNone) Message_LayOut(message);
    message->duration = message->timeLeft;
}
REPLACE_VOID(0x45F230, 0, Message_Show, esi, edx, ecx)

void Message_Update(Message* message) {
    const Board* const board = message->app->board;
    if (!board || board->paused) return;
    if (message->timeLeft < kUntilCleared && message->timeLeft > 0 && --message->timeLeft == 0) {
        message->style = 0;
        if (message->nextStyle != 0) {
            const OwnText words(message->nextWords);
            Message_Show(message, &words, message->nextStyle);
            message->nextStyle = 0;
        }
    }
    int letters = 0;
    while (message->words[letters]) ++letters;
    for (int i = 0; i < letters; ++i) {  // the letters start one after the other
        Animation* const letter = message->app->effects ? message->app->effects->animations->Find(message->letters[i]) : nullptr;
        if (!letter) return;
        const bool flies = message->flyingLetters == kFlyIn;
        const int step = flies ? kAllAtOnce : 1, left = message->timeLeft, out = message->letterTime;
        const auto rateAfter = [&](int time) {
            const float part = static_cast<float>((time * step - i) / 50.0);
            return part <= 0 ? 0.0f : part >= 1 ? 40.0f : static_cast<float>(40.0 * part);
        };
        if (left > out) letter->rate = flies ? 60.0f : rateAfter(message->duration - left);
        else {
            if (left == out) {
                letter->loop = kEndsStop;
                letter->loops = 0;
                letter->at = letter->rate >= 0 ? 0.0f : 0.9999999f;
                letter->lastTime = -1;
                Reanim_SetTrackRange(letter, g_partDaveLeaves, &letter->firstFrame, &letter->frameCount);
            }
            letter->rate = rateAfter(out - left);
        }
        Reanim_Update(letter);
    }
}
REPLACE_VOID(0x45F6D0, 0, Message_Update, ecx)
}  // namespace pvzre

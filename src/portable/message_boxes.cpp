// Questions and news in a small window of their own.
#include <SDL3/SDL.h>

#include <string>
#include <vector>

#include "portable/alphabet.h"
#include "portable/functions.h"
#include "portable/screen.h"

namespace portable {
namespace {
enum Kind : int { kKinds = 0xF, kOkCancel = 1, kRetryCancel = 5, kYesNoCancel = 3, kYesNo = 4, kSigns = 0xF0, kStop = 0x10, kWarning = 0x30 };
enum Answer : int { kOk = 1, kCancel = 2, kRetry = 4, kYes = 6, kNo = 7 };

int Ask(const std::string& text, const std::string& heading, int kind) {
    std::vector<SDL_MessageBoxButtonData> buttons;
    const auto add = [&](Answer answer, const char* words, SDL_MessageBoxButtonFlags key = 0) { buttons.push_back({key, answer, words}); };
    constexpr SDL_MessageBoxButtonFlags kFirst = SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, kLast = SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT;
    switch (kind & kKinds) {
        case kOkCancel: add(kOk, "OK", kFirst); add(kCancel, "Cancel", kLast); break;
        case kRetryCancel: add(kRetry, "Retry", kFirst); add(kCancel, "Cancel", kLast); break;
        case kYesNo: add(kYes, "Yes", kFirst); add(kNo, "No", kLast); break;
        case kYesNoCancel: add(kYes, "Yes", kFirst); add(kNo, "No"); add(kCancel, "Cancel", kLast); break;
        default: add(kOk, "OK", kFirst | kLast); break;
    }
    const int sign = kind & kSigns;
    SDL_MessageBoxData box{};
    box.flags = (sign == kStop ? SDL_MESSAGEBOX_ERROR : sign == kWarning ? SDL_MESSAGEBOX_WARNING : SDL_MESSAGEBOX_INFORMATION) | SDL_MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT;
    box.window = ShownWindow();
    box.title = heading.c_str();
    box.message = text.c_str();
    box.numbuttons = static_cast<int>(buttons.size());
    box.buttons = buttons.data();
    int answer = 0;
    if (!SDL_ShowMessageBox(&box, &answer)) {
        SDL_Log("%s: %s", box.title, box.message);
        return buttons.back().buttonID;  // as if it had been closed
    }
    return answer > 0 ? answer : buttons.back().buttonID;
}
int AskInLetters(void*, const char* text, const char* heading, int kind) { return Ask(ToUtf8(text ? text : ""), ToUtf8(heading ? heading : ""), kind); }
int AskInWords(void*, const char16_t* text, const char16_t* heading, int kind) { return Ask(ToUtf8(text ? text : u""), ToUtf8(heading ? heading : u""), kind); }
}  // namespace

Functions MessageBoxFunctions() {
    static const Named kFunctions[] = {{"MessageBoxA", AskInLetters}, {"MessageBoxW", AskInWords}};
    return kFunctions;
}
}  // namespace portable

#pragma once
// The title: two companies' signs, then the bar of grass that grows while everything is loaded (re/startup.md).
#include "game/screens/make_shared.h"

namespace pvzre {
enum class TitleState : int { Black, FirstSign, SecondSign, Title };
struct TitleScreen : Widget {
    void* buttonListener;
    Hyperlink* start;               // over the bar
    float barNow, barFull, barSpeed;
    float barFrom;                  // what was loaded when the bar appeared
    bool chosen, ready;             // everything is loaded: a click or a key goes on
    int updates, key;               // key: a letter that leads somewhere else
    bool unusedC4, unusedC5;
    bool drawn, needsWords;
    float progress;                 // of the loading, at the last update
    TitleState state;
    int timeLeft, timeWhole;        // of the state
    bool hasPartner, picturesLoaded;
    App* app;
};
static_assert(offsetof(TitleScreen, updates) == 0xBC && offsetof(TitleScreen, drawn) == 0xC6 && offsetof(TitleScreen, hasPartner) == 0xD8 && offsetof(TitleScreen, app) == 0xDC);
struct Program; struct Text; bool SexyAppBase_GetBoolean(Program* program, const Text* name, bool otherwise);
inline bool App_GetBoolean(App* app, const Text* name, bool otherwise) { return Same<bool>(static_cast<bool (*)(Program*, const Text*, bool)>(pvzre::SexyAppBase_GetBoolean), app, name, otherwise); }
}  // namespace pvzre

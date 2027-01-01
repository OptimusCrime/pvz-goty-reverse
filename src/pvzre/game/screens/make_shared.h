#pragma once
// For what makes the screens and ends them: their tables of virtual functions, their buttons with places and pictures.
#include "game_data.h"
#include "framework/library.h"
#include "game/dialogs/dialog_shared.h"

namespace pvzre {  // written elsewhere
namespace definitions { struct ResourceManager; bool Pictures_LoadGroup(ResourceManager* manager, const Text* group); }
}  // namespace pvzre

namespace pvzre {
// Where the original keeps the virtual functions of its screens. The second ones are those of the part that hears of buttons.
// They become ordinary classes when all functions in them are ours.
namespace table {
constexpr std::uint32_t kAchievements = 0x6EB1D0, kAward = 0x6EBB20, kSeedChooser = 0x6F9180, kOverlay = 0x6F9850;
constexpr std::uint32_t kAlmanac = 0x6EB4F8, kAlmanacButtons = 0x6F93D8, kAlmanacScroll = 0x6F237C, kAlmanacSlider = 0x6EE1B0, kAlmanacSliderButtons = 0x6EE320;
constexpr std::uint32_t kChallenge = 0x6ED9F0, kChallengeButtons = 0x6EDB08, kCredits = 0x6EE068, kCreditsButtons = 0x6EE180;
constexpr std::uint32_t kMenu = 0x6EEC88, kMenuButtons = 0x6EEDA0, kStore = 0x6F9700, kStoreButtons = 0x6F9830, kTitle = 0x6F99A8, kTitleButtons = 0x6F9AC0;
constexpr std::uint32_t kBoard = 0x6ECC60, kBoardButtons = 0x6ECD78;
constexpr int kButtonPart = sizeof(Widget);  // where the second one stands
}
inline void SetScreenTables(void* screen, std::uint32_t own, std::uint32_t buttons) {
    SetTable(screen, own);
    SetTable(screen, buttons, table::kButtonPart);
}

VARIABLE(Picture*, g_seedButton, 0x72F6C8)
VARIABLE(Picture*, g_seedButtonOff, 0x72F2D0)
VARIABLE(Picture*, g_seedButtonGlow, 0x72F420)
VARIABLE(Picture*, g_smallButton, 0x72F168)
VARIABLE(Picture*, g_smallButtonGlow, 0x72F394)
VARIABLE(Picture*, g_blank, 0x72F3F4)
VARIABLE(void*, g_fontSmall, 0x72F440)
VARIABLE(void*, g_fontHouse16, 0x72EF94)
VARIABLE(void*, g_fontHouse20, 0x72F138)
VARIABLE(void*, g_fontStoneYellow, 0x72F6FC)
VARIABLE(void*, g_fontStone15, 0x72ED08)
constexpr Colour Rgb(int red, int green, int blue) { return {red, green, blue, 255}; }
constexpr Colour kSlate = Rgb(42, 42, 90), kGold = Rgb(213, 159, 43), kYellow = Rgb(255, 240, 0), kPale = Rgb(200, 200, 255), kWhite = Rgb(255, 255, 255);
inline const Colour& g_plainWhite = GameVariable<const Colour>(0x7AACA8);  // the framework's

inline void Pictures_LoadGroup(void* resources, const Text* name) { return Same<void>(static_cast<bool (*)(definitions::ResourceManager*, const Text*)>(pvzre::definitions::Pictures_LoadGroup), resources, name); }
void Music_Stop(Music* music);
void Music_Play(Music* music, int tune, int place, int drumPlace);
void ToolTip_FreeTexts(ToolTip* tip);
StoneButton* Button_Construct(StoneButton* button, int id);
PictureButton* PictureButton_Construct(PictureButton* button, int id, void* listener);
PictureButton* PictureButton_Make(int id, void* listener, const Text* text, void* font, Picture* over, Picture* picture, Picture* down);
ButtonWidget* ButtonWidget_Construct(ButtonWidget* button, int id, void* listener);

inline void LoadPictures(const char* group) {
    OwnText name(group);
    Pictures_LoadGroup(g_newRecordsApp->resources, &name);
}
enum class Tune : int { Choosing = 6, Menu = 7, Garden = 8 };
constexpr int kFromTheStart = -1;
inline void PlayUnlessOn(Music* music, Tune tune) {
    if (music->tune == static_cast<int>(tune)) return;
    Music_Stop(music);
    Music_Play(music, static_cast<int>(tune), kFromTheStart, kFromTheStart);
}

// Buttons of stone, which are no widgets
namespace stone_slot { constexpr int SetFont = 8, Resize = 0xC, SetLabel = 0x10; }
inline StoneButton* NewStoneButton(int id) { return Button_Construct(static_cast<StoneButton*>(Library_New(sizeof(StoneButton))), id); }
inline void SetLabel(StoneButton* button, const char* name) {
    OwnText label(name);
    CallVirtual<void>(button, stone_slot::SetLabel, &label);
}
inline void Put(StoneButton* button, int x, int y, int width, int height) { CallVirtual<void>(button, stone_slot::Resize, x, y, width, height); }
struct ButtonLook { Picture *picture, *over, *down; };
inline void Dress(StoneButton* button, const ButtonLook& look, void* font, const Colour& text, const Colour& textOver) {
    button->picture = look.picture;
    button->pictureOver = look.over;
    button->pictureDown = look.down;
    CallVirtual<void>(button, stone_slot::SetFont, font);
    button->colours[0] = text;
    button->colours[1] = textOver;
}
// The large one with a glow, the same everywhere.
inline void DressAsStart(StoneButton* button, void* font, const Colour& text, const Colour& textOver) {
    button->pictureDisabled = g_seedButtonOff;
    button->bright = g_seedButtonGlow;
    Dress(button, {g_seedButton, nullptr, nullptr}, font, text, textOver);
}
inline void DressAsSmall(StoneButton* button) { Dress(button, {g_smallButton, g_smallButtonGlow, nullptr}, g_fontSmall, kSlate, kSlate); }
inline void Hide(StoneButton* button) {
    button->hidden = true;
    button->disabled = true;
}

// Buttons that are widgets
inline void Dress(ButtonWidget* button, const ButtonLook& look) {
    button->picture = look.picture;
    button->pictureOver = look.over;
    button->pictureDown = look.down;
}
inline void SetTextColours(ButtonWidget* button, const Colour& text, const Colour& textOver) {
    button->colours.first[0] = text;
    button->colours.first[1] = textOver;
}
inline void SetVisible(Widget* widget, bool visible) { CallVirtual<void>(widget, slot::SetVisible, visible); }

// An empty widget over a screen; it lets its owner draw what lies on top of everything.
struct ScreenOverlay : Widget { void* owner; };
inline ScreenOverlay* NewOverlay(void* owner) {
    ScreenOverlay* const overlay = static_cast<ScreenOverlay*>(Widget_Construct(static_cast<Widget*>(Library_New(sizeof(ScreenOverlay)))));
    SetTable(overlay, table::kOverlay);
    overlay->owner = owner;
    overlay->takesMouse = false;
    overlay->seeThrough = true;
    return overlay;
}

inline void MakeEmpty(Text& text) {
    text.capacity = sizeof text.inside - 1;
    text.size = 0;
    text.inside[0] = 0;
}
inline void EndText(Text& text) {
    if (text.capacity >= sizeof text.inside) Library_Delete(text.elsewhere);
    MakeEmpty(text);
}
constexpr int kToolTipTexts = 3;
inline ToolTip* NewToolTip() {
    ToolTip* const tip = static_cast<ToolTip*>(Library_New(sizeof(ToolTip)));
    for (int i = 0; i < kToolTipTexts; ++i) MakeEmpty(FieldAt<Text>(tip, i * static_cast<int>(sizeof(Text))));
    tip->x = tip->y = tip->width = tip->height = 0;
    tip->shown = true;
    tip->centredOnX = false;
    tip->least = 0;
    tip->most = kScreenHeight;
    FieldAt<int>(tip, 0x70) = tip->blinks = 0;
    return tip;
}
inline void DeleteToolTip(ToolTip* tip) {
    if (!tip) return;
    ToolTip_FreeTexts(tip);
    Library_Delete(tip);
}

template <class T> void StartPool(Pool<T>& pool, int capacity, std::uint32_t firstId, const char* name) {
    pool.block = static_cast<T*>(Library_NewArray(sizeof(T) * capacity));
    pool.capacity = capacity;
    pool.nextId = firstId;
    pool.name = name;
}
template <class T> void MakeEmpty(Pool<T>& pool) {
    pool.block = nullptr;
    pool.used = pool.capacity = pool.firstFree = pool.live = 0;
    pool.nextId = 1;
    pool.name = nullptr;
}
template <class T> void EndPool(Pool<T>& pool, void (*clear)(Pool<T>*)) {
    if (!pool.block) return;
    clear(&pool);
    Library_DeleteArray(pool.block);
    pool.block = nullptr;
    pool.used = pool.capacity = pool.firstFree = pool.live = 0;
    pool.name = nullptr;
}
}  // namespace pvzre

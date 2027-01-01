#pragma once
// Widgets, what holds them, and those who hear from them. See virtual_call.h.
#include <cstdint>
#include "framework/tables/virtual_call.h"

namespace pvzre {
struct Colour;
struct ColourRGB;
struct Graphics;
struct Picture;
struct Rect;
struct RoundFlags;
struct Shift;
struct Text;
struct Widget;
struct WidgetManager;

struct ContainerTable {
    Entry<void*(int how)> Delete;                             // 0x0
    Entry<Rect*(Rect* result)> GetRect;                       // 0x4
    Entry<bool(Widget* other)> Intersects;                    // 0x8
    Entry<void(Widget* child)> AddWidget;                     // 0xc
    Entry<void(Widget* child)> RemoveWidget;                  // 0x10
    Entry<bool(Widget* child)> HasWidget;                     // 0x14
    Entry<void(Widget* widget)> ForgetWidget;                 // 0x18
    Entry<void(bool andDelete, bool andInside)> RemoveAll;    // 0x1c
    Entry<void(Widget* widget)> SetFocus;                     // 0x20
    Entry<bool(Widget* one, Widget* other)> IsBelow;          // 0x24
    Entry<void()> MarkAllDirty;                               // 0x28
    Entry<void(Widget* child)> BringToFront;                  // 0x2c
    Entry<void(Widget* child)> BringToBack;                   // 0x30
    Entry<void(Widget* child, Widget* other)> PutBehind;      // 0x34
    Entry<void(Widget* child, Widget* other)> PutInFront;     // 0x38
    Entry<Shift*(Shift* result)> GetAbsolutePosition;         // 0x3c
    Entry<void(Widget* child)> MarkDirtyChild;                // 0x40
    Entry<void()> MarkDirty;                                  // 0x44
    Entry<void(Widget* child)> MarkDirtyFullChild;            // 0x48
    Entry<void()> MarkDirtyFull;                              // 0x4c
    Entry<void(WidgetManager* manager)> AddedToManager;       // 0x50
    Entry<void(WidgetManager* manager)> RemovedFromManager;   // 0x54
    Entry<void()> Update;                                     // 0x58
    Entry<void(RoundFlags* flags)> UpdateAll;                 // 0x5c
    Entry<void(float part)> UpdateF;                          // 0x60
    Entry<void(RoundFlags* flags, float part)> UpdateAllF;    // 0x64
    Entry<void(Graphics* paper)> Draw;                        // 0x68
    Entry<void(RoundFlags* flags, Graphics* paper)> DrawAll;  // 0x6c
    Entry<void()> SystemColoursChangedAll;                    // 0x70
    Entry<void()> SystemColoursChanged;                       // 0x74
};

struct WidgetTable : ContainerTable {
    Entry<void()> OrderInManagerChanged;                                                                        // 0x78
    Entry<void(bool visible)> SetVisible;                                                                       // 0x7c
    Entry<void(const Colour* colours, int count)> SetColors;                                                    // 0x80
    Entry<void(const ColourRGB* colours, int count)> SetColorsRGB;                                              // 0x84
    Entry<void(int index, const Colour* colour)> SetColor;                                                      // 0x88
    Entry<Colour*(Colour* result, int index, const Colour* otherwise)> GetColor;                                // 0x8c
    Entry<Colour*(int index)> GetColorOr;                                                                       // 0x90
    Entry<void(bool disabled)> SetDisabled;                                                                     // 0x94
    Entry<void(bool hand)> ShowFinger;                                                                          // 0x98
    Entry<void(const Rect* place)> ResizeTo;                                                                    // 0x9c
    Entry<void(int x, int y, int width, int height)> Resize;                                                    // 0xa0
    Entry<void(int x, int y)> Move;                                                                             // 0xa4
    Entry<bool()> WantsFocus;                                                                                   // 0xa8
    Entry<void(Graphics* paper, int)> DrawOverlayWithPriority;                                                  // 0xac
    Entry<void(Graphics* paper)> DrawOverlay;                                                                   // 0xb0
    Entry<void()> GotFocus;                                                                                     // 0xb4
    Entry<void()> LostFocus;                                                                                    // 0xb8
    Entry<void(char letter)> KeyChar;                                                                           // 0xbc
    Entry<void(int key)> KeyDown;                                                                               // 0xc0
    Entry<void(int key)> KeyUp;                                                                                 // 0xc4
    Entry<void()> MouseEnter;                                                                                   // 0xc8
    Entry<void()> MouseLeave;                                                                                   // 0xcc
    Entry<void(int x, int y)> MouseMove;                                                                        // 0xd0
    Entry<void(int x, int y, int button, int clicks)> MouseDownButton;                                          // 0xd4
    Entry<void(int x, int y, int clicks)> MouseDownCounted;                                                     // 0xd8
    Entry<void(int x, int y, int button, int clicks)> MouseUpButton;                                            // 0xdc
    Entry<void(int x, int y, int clicks)> MouseUpCounted;                                                       // 0xe0
    Entry<void(int x, int y)> MouseUp;                                                                          // 0xe4
    Entry<void(int x, int y)> MouseDrag;                                                                        // 0xe8
    Entry<void(int turned)> MouseWheel;                                                                         // 0xec
    Entry<bool(int x, int y)> IsPointVisible;                                                                   // 0xf0
    Entry<Rect*(Rect* result, Graphics* paper, int y, const Text* text, int red, int green, int blue, int alpha, int shadowRed, int shadowGreen, int shadowBlue, int shadowAlpha, const Shift* shadow)> WriteCenteredLineShadow;  // 0xf4
    Entry<Rect*(Rect* result, Graphics* paper, int y, const Text* text)> WriteCenteredLine;                     // 0xf8
    Entry<int(Graphics* paper, const Text* text, int x, int y, int width, int align, bool draws, int from, int letters)> WriteString;  // 0xfc
    Entry<int(Graphics* paper, const Rect* place, const Text* text, int lineHeight, int align)> WriteWordWrapped;  // 0x100
    Entry<int(Graphics* paper, int width, const Text* text, int lineHeight)> GetWordWrappedHeight;              // 0x104
    Entry<int(int number)> GetDigitCount;                                                                       // 0x108
    Entry<void(Graphics* paper, int number, int x, int y, Picture* digits, int gap)> WriteNumberFromStrip;      // 0x10c
    Entry<bool(int x, int y)> Contains;                                                                         // 0x110
    Entry<Rect*(Rect* result)> GetInsetRect;                                                                    // 0x114
};

struct DialogTable : WidgetTable {
    Entry<void(void* font)> SetButtonFont;     // 0x118
    Entry<void(void* font)> SetHeaderFont;     // 0x11c
    Entry<void(void* font)> SetLinesFont;      // 0x120
    Entry<int(int width)> GetPreferredHeight;  // 0x124
    Entry<bool()> IsModal;                     // 0x128
    Entry<int(bool removes)> WaitForResult;    // 0x12c
};

struct ButtonTable : WidgetTable {
    Entry<void(Graphics* paper, Picture* picture, const Rect* part, int x, int y)> DrawButtonImage;  // 0x118
    Entry<void(void* font)> SetFont;                                                                 // 0x11c
    Entry<bool()> IsButtonDown;                                                                      // 0x120
};

struct ScrollbarTable : WidgetTable {
    Entry<void(bool hides)> SetInvisIfNoScroll;                                          // 0x118
    Entry<void(double most)> SetMaxValue;                                                // 0x11c
    Entry<void(double page)> SetPageSize;                                                // 0x120
    Entry<void(double value)> SetValue;                                                  // 0x124
    Entry<void(bool lying)> SetHorizontal;                                               // 0x128
    Entry<void(Picture* normal, Picture* down, Picture* disabled)> SetButtonPictures;    // 0x12c
    Entry<void(Picture* picture)> SetThumbPicture;                                       // 0x130
    Entry<void(Picture* track, Picture* held)> SetTrackPictures;                         // 0x134
    Entry<void(const Colour* colours, int count)> SetButtonColors;                       // 0x138
    Entry<void(const ColourRGB* colours, int count)> SetButtonColorsRGB;                 // 0x13c
    Entry<void(int index, const Colour* colour)> SetButtonColor;                         // 0x140
    Entry<void(int x, int y, int width, int height)> ResizeWithButtons;                  // 0x144
    Entry<bool()> IsAtEnd;                                                               // 0x148
    Entry<void()> GoToEnd;                                                               // 0x14c
    Entry<void(Graphics* paper, int x, int y, int width, int height)> DrawThumbForward;  // 0x150
    Entry<void(Graphics* paper, int x, int y, int width, int height)> DrawThumb;         // 0x154
    Entry<int()> GetTrackSize;                                                           // 0x158
    Entry<int()> GetThumbSize;                                                           // 0x15c
    Entry<int()> GetThumbPosition;                                                       // 0x160
    Entry<void()> ClampValue;                                                            // 0x164
    Entry<void(int position)> SetThumbPosition;                                          // 0x168
    Entry<int(int x, int y)> CompareWithThumb;                                           // 0x16c
};

struct SliderTable : WidgetTable {
    Entry<void(double value)> SetValue;  // 0x118
    Entry<bool()> HasTransparencies;     // 0x11c
};

struct ListTable : WidgetTable {
    Entry<Text*(Text* result, int line)> GetSortKey;                     // 0x118
    Entry<void(bool ascending)> Sort;                                    // 0x11c
    Entry<Text*(Text* result, int line)> GetStringAt;                    // 0x120
    Entry<int(const Text* text, bool sorted)> AddLine;                   // 0x124
    Entry<void(int line, const Text* text)> SetLine;                     // 0x128
    Entry<int()> GetLineCount;                                           // 0x12c
    Entry<int(const Text* text)> FindLine;                               // 0x130
    Entry<void(const Text* text, const Colour* colour)> SetColorOfText;  // 0x134
    Entry<void(int line, const Colour* colour)> SetLineColor;            // 0x138
    Entry<void(int line)> RemoveLine;                                    // 0x13c
    Entry<void()> RemoveAll;                                             // 0x140
    Entry<int()> GetOptimalWidth;                                        // 0x144
    Entry<int()> GetOptimalHeight;                                       // 0x148
    Entry<void(int line)> SetSelected;                                   // 0x14c
};

struct EditTable : WidgetTable {
    Entry<void(int key, char letter)> ProcessKey;           // 0x118
    Entry<void()> HiliteWord;                               // 0x11c
    Entry<void(void* font, void* widthFont)> SetFont;       // 0x120
    Entry<void(const Text* text, bool fromStart)> SetText;  // 0x124
    Entry<bool(char letter)> IsPartOfWord;                  // 0x128
    Entry<int(int x, int)> GetCharAt;                       // 0x12c
    Entry<void(bool bigJump)> FocusCursor;                  // 0x130
};

struct CheckboxTable : WidgetTable {
    Entry<void(bool checked, bool tell)> SetChecked;  // 0x118
    Entry<bool()> IsChecked;                          // 0x11c
};

struct ButtonListenerTable {
    Entry<void(int button, int clicks)> PressCounted;  // 0x0
    Entry<void(int button)> Press;                     // 0x4
    Entry<void(int button)> Depress;                   // 0x8
    Entry<void(int button)> DownTick;                  // 0xc
    Entry<void(int button)> MouseEnter;                // 0x10
    Entry<void(int button)> MouseLeave;                // 0x14
    Entry<void(int button, int x, int y)> MouseMove;   // 0x18
};

struct DialogListenerTable {
    Entry<void(int dialog, int button)> DialogButtonPress;    // 0x0
    Entry<void(int dialog, int button)> DialogButtonDepress;  // 0x4
};

struct ScrollListenerTable {
    Entry<void(int bar, double value)> ScrollPosition;  // 0x0
};

struct SliderListenerTable {
    Entry<void(int slider, double value)> SliderMoved;  // 0x0
};

struct CheckboxListenerTable {
    Entry<void(int box, bool checked)> CheckboxChecked;  // 0x0
};

struct ListListenerTable {
    Entry<void(int list, int line, int clicks)> ListClicked;  // 0x0
    Entry<void(int list)> ListClosed;                         // 0x4
    Entry<void(int list, int before, int line)> ListHovered;  // 0x8
};

struct EditListenerTable {
    Entry<void(int edit, const Text* text)> TextEntered;  // 0x0
    Entry<bool(int edit, int key)> AllowsKey;             // 0x4
    Entry<bool(int edit, char letter)> AllowsLetter;      // 0x8
    Entry<bool(int edit, const Text* text)> AllowsText;   // 0xc
};
}  // namespace pvzre

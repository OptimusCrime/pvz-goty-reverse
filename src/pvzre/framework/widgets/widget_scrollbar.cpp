// The bar to scroll with: two buttons, a track, and a thumb as long as the part of the whole that is seen (re/framework_input.md).
#include "framework/tables/widget_tables.h"
#include "framework/widgets/widget_shared.h"
#include <cstring>

namespace pvzre {
struct BarListener;  // the part of the bar its buttons tell what happens

namespace {
enum Paging : int { kNotPaging = 0, kPagingBack = 1, kPagingOn = 2 };
constexpr int kHeldUpdates = 25, kNextPage = 20, kNextStep = 24;  // held so long, the value goes on; then again after 5 updates or after one
constexpr int kShortestThumb = 8;
constexpr double kStep = 1.0;

Scrollbar& OfPart(BarListener* part) { return *reinterpret_cast<Scrollbar*>(reinterpret_cast<char*>(part) - offsetof(Scrollbar, buttonListener)); }
int Ask(Scrollbar& bar, Entry<int()> ScrollbarTable::*entry) { return CallVirtual(&bar, entry); }
void SetValue(Scrollbar& bar, double value) { CallVirtual(&bar, &ScrollbarTable::SetValue, value); }
void TellValue(Scrollbar& bar) { CallVirtual(bar.listener, &ScrollListenerTable::ScrollPosition, bar.id, bar.value); }
int Length(const Scrollbar& bar) { return bar.lying ? bar.place.width : bar.place.height; }
int TrackStart(Scrollbar& bar) {
    const int track = Ask(bar, &ScrollbarTable::GetTrackSize);  // asked before the length is read
    return (Length(bar) - track) / 2;
}
template <class WidgetEntry, class... Arguments> void ToButtons(Scrollbar& bar, WidgetEntry entry, Arguments... arguments) {
    CallVirtual(bar.first, entry, arguments...);
    CallVirtual(bar.second, entry, arguments...);
}
void ShowAll(Scrollbar& bar, bool visible) {
    const auto show = [visible](Widget* widget) { CallVirtual(widget, &WidgetTable::SetVisible, static_cast<int>(visible)); };
    show(&bar);
    show(bar.second);
    show(bar.first);
}
}  // namespace

void ScrollbarWidget_SetInvisIfNoScroll(Scrollbar* bar, bool hides) {
    bar->hides = hides;
    if (hides) ShowAll(*bar, false);
}
REPLACE_VOID(0x552780, 4, ScrollbarWidget_SetInvisIfNoScroll, ecx, s0)

void ScrollbarWidget_SetHorizontal(Scrollbar* bar, bool lying) {
    constexpr int kButtonLying = 0x138;  // these buttons have one more field
    bar->lying = lying;
    ButtonWidget* const buttons[] = {bar->second, bar->first};
    for (ButtonWidget* button : buttons) reinterpret_cast<bool*>(button)[kButtonLying] = lying;
}
REPLACE_VOID(0x5527F0, 4, ScrollbarWidget_SetHorizontal, ecx, s0)

void ScrollbarWidget_SetButtonPictures(Scrollbar* bar, Picture* normal, Picture* down, Picture* disabled) {
    ButtonWidget* const buttons[] = {bar->first, bar->second};
    for (ButtonWidget* button : buttons) {
        button->picture = normal;
        button->pictureDown = down;
        button->pictureDisabled = disabled;
    }
}
REPLACE_VOID(0x552840, 12, ScrollbarWidget_SetButtonPictures, ecx, s0, s1, s2)

void ScrollbarWidget_SetThumbPicture(Scrollbar* bar, Picture* picture) { bar->thumb = picture; }
REPLACE_VOID(0x5528C0, 4, ScrollbarWidget_SetThumbPicture, ecx, s0)

void ScrollbarWidget_SetTrackPictures(Scrollbar* bar, Picture* track, Picture* held) {
    bar->track = track;
    bar->trackHeld = held;
}
REPLACE_VOID(0x5528E0, 8, ScrollbarWidget_SetTrackPictures, ecx, s0, s1)

void ScrollbarWidget_SetButtonColorsRGB(Scrollbar* bar, const ColourRGB* colours, int count) { ToButtons(*bar, &WidgetTable::SetColorsRGB, colours, count); }
REPLACE_VOID(0x552910, 8, ScrollbarWidget_SetButtonColorsRGB, ecx, s0, s1)

void ScrollbarWidget_SetButtonColors(Scrollbar* bar, const Colour* colours, int count) { ToButtons(*bar, &WidgetTable::SetColors, colours, count); }
REPLACE_VOID(0x552970, 8, ScrollbarWidget_SetButtonColors, ecx, s0, s1)

void ScrollbarWidget_SetButtonColor(Scrollbar* bar, int index, const Colour* colour) { ToButtons(*bar, &WidgetTable::SetColor, index, colour); }
REPLACE_VOID(0x5529D0, 8, ScrollbarWidget_SetButtonColor, ecx, s0, s1)

void ScrollbarWidget_ResizeWithButtons(Scrollbar* bar, int x, int y, int width, int height) {
    CallVirtual(bar, &WidgetTable::Resize, x, y, width, height);
    const int square = bar->lying ? height : width, length = bar->buttonLength > 0 ? bar->buttonLength : square;
    if (bar->lying) {
        CallVirtual(bar->first, &WidgetTable::Resize, 0, 0, length, height);
        CallVirtual(bar->second, &WidgetTable::Resize, width - length, 0, length, height);
    } else {
        CallVirtual(bar->first, &WidgetTable::Resize, 0, 0, width, length);
        CallVirtual(bar->second, &WidgetTable::Resize, 0, height - length, width, length);
    }
}
REPLACE_VOID(0x552A30, 16, ScrollbarWidget_ResizeWithButtons, ecx, s0, s1, s2, s3)

void ScrollbarWidget_SetMaxValue(Scrollbar* bar, double most) {
    bar->most = most;
    Tell(bar, &ScrollbarTable::ClampValue);
    Tell(bar, &ContainerTable::MarkDirty);
}
REPLACE_VOID(0x552B90, 8, ScrollbarWidget_SetMaxValue, ecx, s0, s1)

void ScrollbarWidget_SetPageSize(Scrollbar* bar, double page) {
    bar->page = page;
    Tell(bar, &ScrollbarTable::ClampValue);
    Tell(bar, &ContainerTable::MarkDirty);
}
REPLACE_VOID(0x552BD0, 8, ScrollbarWidget_SetPageSize, ecx, s0, s1)

void ScrollbarWidget_SetValue(Scrollbar* bar, double value) {
    bar->value = value;
    Tell(bar, &ScrollbarTable::ClampValue);
    TellValue(*bar);
    Tell(bar, &ContainerTable::MarkDirty);
}
REPLACE_VOID(0x552C10, 8, ScrollbarWidget_SetValue, ecx, s0, s1)

bool ScrollbarWidget_IsAtEnd(Scrollbar* bar) { return bar->most - bar->page - bar->value <= kStep; }
REPLACE(0x552C80, 0, ScrollbarWidget_IsAtEnd, ecx)

void ScrollbarWidget_GoToEnd(Scrollbar* bar) {
    bar->value = bar->most - bar->page;
    Tell(bar, &ScrollbarTable::ClampValue);
    SetValue(*bar, bar->value);
}
REPLACE_VOID(0x552CD0, 0, ScrollbarWidget_GoToEnd, ecx)

void ScrollbarWidget_DrawThumb(Scrollbar* bar, Graphics* paper, int x, int y, int width, int height) {
    if (bar->thumb) {
        const Rect place{x, y, width, height};
        return Paper_Box(paper, &place, bar->thumb);
    }
    const auto use = [=](int index) { Graphics_SetColor(paper, CallVirtual<const Colour*>(bar, &WidgetTable::GetColorOr, index)); };
    use(2);
    Graphics_FillRect(paper, x, y, width, height);
    use(5);  // light edges above and on the left
    Graphics_FillRect(paper, x + 1, y + 1, width - 2, 1);
    Graphics_FillRect(paper, x + 1, y + 1, 1, height - 2);
    use(3);  // dark ones below and on the right, two wide
    Graphics_FillRect(paper, x, y + height - 1, width, 1);
    Graphics_FillRect(paper, x + width - 1, y, 1, height);
    use(4);
    Graphics_FillRect(paper, x + 1, y + height - 2, width - 2, 1);
    Graphics_FillRect(paper, x + width - 2, y + 1, 1, height - 2);
}
REPLACE_VOID(0x552D30, 20, ScrollbarWidget_DrawThumb, ecx, s0, s1, s2, s3, s4)

void ScrollbarWidget_DrawThumbForward(Scrollbar* bar, Graphics* paper, int x, int y, int width, int height) { CallVirtual(bar, &ScrollbarTable::DrawThumb, paper, x, y, width, height); }
REPLACE_VOID(0x552EC0, 20, ScrollbarWidget_DrawThumbForward, ecx, s0, s1, s2, s3, s4)

int ScrollbarWidget_GetTrackSize(Scrollbar* bar) { return Length(*bar) - 2 * (bar->buttonLength > 0 ? bar->buttonLength : bar->first->place.width); }
REPLACE(0x552F00, 0, ScrollbarWidget_GetTrackSize, ecx)

int ScrollbarWidget_GetThumbSize(Scrollbar* bar) {
    if (bar->most < bar->page) return 0;
    const int track = Ask(*bar, &ScrollbarTable::GetTrackSize), size = static_cast<int>(track * bar->page / bar->most + 0.5);
    return size < kShortestThumb ? kShortestThumb : size;
}
REPLACE(0x552FA0, 0, ScrollbarWidget_GetThumbSize, ecx)

int ScrollbarWidget_GetThumbPosition(Scrollbar* bar) {
    if (bar->most < bar->page) return 0;
    const int track = Ask(*bar, &ScrollbarTable::GetTrackSize), room = track - Ask(*bar, &ScrollbarTable::GetThumbSize);
    return static_cast<int>(room * bar->value / (bar->most - bar->page) + 0.5);
}
REPLACE(0x553020, 0, ScrollbarWidget_GetThumbPosition, ecx)

// The track before and behind the middle of the thumb, then the thumb. The part the mouse is held on looks different.
void ScrollbarWidget_Draw(Scrollbar* bar, Graphics* paper) {
    const int thumb = Ask(*bar, &ScrollbarTable::GetThumbSize), start = TrackStart(*bar), thumbPlace = Ask(*bar, &ScrollbarTable::GetThumbPosition), middle = thumbPlace + thumb / 2;
    const auto stretch = [bar](int from, int length) { return bar->lying ? Rect{from, 0, length, bar->place.height} : Rect{0, from, bar->place.width, length}; };
    const Rect before = stretch(start, middle);
    const int height = bar->place.height;  // looked up before the bar is asked for its track, the width after it
    const Rect behind = bar->lying ? Rect{start + middle, 0, Ask(*bar, &ScrollbarTable::GetTrackSize) - middle, height} : stretch(start + middle, Ask(*bar, &ScrollbarTable::GetTrackSize) - middle);
    const Rect on = stretch(start + thumbPlace, thumb);
    const auto draw = [=](const Rect& part, bool held) {
        if (Picture* picture = held ? bar->trackHeld : bar->track) return Paper_Box(paper, &part, picture);
        Graphics_SetColor(paper, CallVirtual<const Colour*>(bar, &WidgetTable::GetColorOr, held ? 1 : 0));
        Graphics_FillRectOf(paper, &part);
    };
    draw(before, bar->paging == kPagingBack);
    draw(behind, bar->paging == kPagingOn);
    if (thumb > 0) CallVirtual(bar, &ScrollbarTable::DrawThumbForward, paper, on.x, on.y, on.width, on.height);
}
REPLACE_VOID(0x5530A0, 4, ScrollbarWidget_Draw, ecx, s0)

// Between 0 and the last page. With nothing to scroll the bar can not be used, or is not seen at all.
void ScrollbarWidget_ClampValue(Scrollbar* bar) {
    const double before = bar->value;
    if (bar->value > bar->most - bar->page) bar->value = bar->most - bar->page;
    if (bar->value < 0) bar->value = 0;
    const int scrolls = bar->most > bar->page;
    CallVirtual(bar, &WidgetTable::SetDisabled, 1 - scrolls);
    ToButtons(*bar, &WidgetTable::SetDisabled, 1 - scrolls);
    if (bar->hides) ShowAll(*bar, scrolls != 0);
    if (bar->value != before) TellValue(*bar);
}
REPLACE_VOID(0x5534E0, 0, ScrollbarWidget_ClampValue, ecx)

void ScrollbarWidget_SetThumbPosition(Scrollbar* bar, int position) {
    const double part = position * (bar->most - bar->page);
    const int track = Ask(*bar, &ScrollbarTable::GetTrackSize);
    SetValue(*bar, part / (track - Ask(*bar, &ScrollbarTable::GetThumbSize)));
}
REPLACE_VOID(0x5536A0, 4, ScrollbarWidget_SetThumbPosition, ecx, s0)

void ScrollbarWidget_ButtonPress(BarListener* barPart, int button) {
    Scrollbar& bar = OfPart(barPart);
    bar.buttonUpdates = 0;
    SetValue(bar, button == 0 ? bar.value - kStep : bar.value + kStep);
}
REPLACE_VOID(0x553710, 4, ScrollbarWidget_ButtonPress, ecx, s0)

void ScrollbarWidget_ButtonDownTick(BarListener* barPart, int button) {
    Scrollbar& bar = OfPart(barPart);
    if (++bar.buttonUpdates < kHeldUpdates) return;
    SetValue(bar, button == 0 ? bar.value - kStep : bar.value + kStep);
    bar.buttonUpdates = kNextStep;
}
REPLACE_VOID(0x553790, 4, ScrollbarWidget_ButtonDownTick, ecx, s0)

// Held on the track: page after page, until the thumb is under the mouse.
void ScrollbarWidget_Update(Scrollbar* bar) {
    WidgetContainer_Update(bar);
    if (bar->paging != kPagingBack && bar->paging != kPagingOn) return;
    const int way = bar->paging == kPagingBack ? -1 : 1;
    if (CallVirtual(bar, &ScrollbarTable::CompareWithThumb, bar->mouseX, bar->mouseY) != way) {
        bar->paging = kNotPaging;
        Tell(bar, &ContainerTable::MarkDirty);
    } else if (++bar->pagingUpdates >= kHeldUpdates) {
        SetValue(*bar, bar->value + way * bar->page);
        bar->pagingUpdates = kNextPage;
    }
}
REPLACE_VOID(0x553850, 0, ScrollbarWidget_Update, ecx)

// -1 before the thumb, 0 on it, 1 behind it.
int ScrollbarWidget_CompareWithThumb(Scrollbar* bar, int x, int y) {
    const int asked = bar->lying ? x : y, at = asked - TrackStart(*bar);
    if (at < Ask(*bar, &ScrollbarTable::GetThumbPosition)) return -1;
    const int thumbPlace = Ask(*bar, &ScrollbarTable::GetThumbPosition);
    return at >= thumbPlace + Ask(*bar, &ScrollbarTable::GetThumbSize);
}
REPLACE(0x5539D0, 8, ScrollbarWidget_CompareWithThumb, ecx, s0, s1)

void ScrollbarWidget_MouseDown(Scrollbar* bar, int x, int y, int, int) {
    if (!bar->disabled) {
        const int where = CallVirtual(bar, &ScrollbarTable::CompareWithThumb, x, y);
        if (where == 0) {
            bar->pulled = true;
            bar->startOfPull = Ask(*bar, &ScrollbarTable::GetThumbPosition);
            bar->gripX = x;
            bar->gripY = y;
        } else if (where == -1 || where == 1) {
            SetValue(*bar, bar->value + where * bar->page);
            bar->paging = where < 0 ? kPagingBack : kPagingOn;
            bar->pagingUpdates = 0;
        }
    }
    bar->mouseX = x;
    bar->mouseY = y;
}
REPLACE_VOID(0x553A90, 16, ScrollbarWidget_MouseDown, ecx, s0, s1, s2, s3)

void ScrollbarWidget_MouseUp(Scrollbar* bar, int, int, int, int) {
    bar->paging = kNotPaging;
    bar->pulled = false;
    Tell(bar, &ContainerTable::MarkDirty);
}
REPLACE_VOID(0x553BE0, 16, ScrollbarWidget_MouseUp, ecx, s0, s1, s2, s3)

void ScrollbarWidget_MouseDrag(Scrollbar* bar, int x, int y) {
    if (bar->pulled) CallVirtual(bar, &ScrollbarTable::SetThumbPosition, bar->startOfPull + (bar->lying ? x - bar->gripX : y - bar->gripY));
    bar->mouseX = x;
    bar->mouseY = y;
}
REPLACE_VOID(0x553C30, 8, ScrollbarWidget_MouseDrag, ecx, s0, s1)

void ScrollbarWidget_RemoveAllWidgets(Scrollbar* bar, bool deletes, bool deeper) {
    WidgetContainer_RemoveAll(bar, deletes, deeper);
    if (deletes) bar->first = bar->second = nullptr;
}
REPLACE_VOID(0x553CD0, 8, ScrollbarWidget_RemoveAllWidgets, ecx, s0, s1)

// One of its buttons: a small box with an arrow, or a cell of a picture.
void ScrollbuttonWidget_Draw(Scrollbutton* button, Graphics* paper) {
    const bool down = button->pressed && button->mouseOver && !button->disabled;
    const int &width = button->place.width, &height = button->place.height;  // asking for a colour may change them
    const int arrow = button->arrow;
    if (button->picture || button->pictureDown) {
        constexpr int kColumns = 0x30;  // of a picture
        const auto hasFour = [=] { return *reinterpret_cast<const int*>(reinterpret_cast<const char*>(button->picture) + kColumns) > 2; };
        int cell = 0;
        if (arrow > 0) {
            cell = arrow - 1;
            if (cell > 2 && !hasFour()) cell -= 2;
        } else {
            if (button->lying && hasFour()) cell += 2;
            if (button->id == 1) ++cell;
        }
        Picture* picture = down ? button->pictureDown : button->disabled && button->pictureDisabled ? button->pictureDisabled : button->picture;
        return Graphics_DrawImageCel(paper, picture, 0, 0, cell);
    }
    const auto use = [=](int index) { Graphics_SetColor(paper, CallVirtual<const Colour*>(button, &WidgetTable::GetColorOr, index)); };
    use(5);
    Graphics_FillRect(paper, 0, 0, width, height);
    if (down) {
        use(4);
        Graphics_DrawRect(paper, 0, 0, width - 1, height - 1);
    } else {
        use(3);  // light above and on the left, dark below and on the right
        Graphics_FillRect(paper, 1, 1, width - 2, 1);
        Graphics_FillRect(paper, 1, 1, 1, height - 2);
        use(2);
        Graphics_FillRect(paper, 0, height - 1, width, 1);
        Graphics_FillRect(paper, width - 1, 0, 1, height);
        use(4);
        Graphics_FillRect(paper, 1, height - 2, width - 2, 1);
        Graphics_FillRect(paper, width - 2, 1, 1, height - 2);
    }
    use(button->disabled ? 4 : 2);
    const bool lying = button->lying || arrow == 3 || arrow == 4, back = button->id == 0 || arrow == (lying ? 3 : 1);
    constexpr int kSteps = 4;
    for (int i = 0; i < kSteps; ++i) {  // each step two points longer than the one before
        const int along = back ? i : kSteps - 1 - i;
        if (lying) Graphics_FillRect(paper, (width - kSteps) / 2 + along + down, height / 2 - i + down - 1, 1, 2 * i + 1);
        else Graphics_FillRect(paper, width / 2 - i + down - 1, (height - kSteps) / 2 + along + down, 2 * i + 1, 1);
    }
}
REPLACE_VOID(0x551F00, 4, ScrollbuttonWidget_Draw, ecx, s0)
}  // namespace pvzre

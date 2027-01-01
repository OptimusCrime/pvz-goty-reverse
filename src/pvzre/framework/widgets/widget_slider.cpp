// The slider: a value from 0 to 1, a thumb on a track that lies or stands (re/framework_input.md).
#include "framework/widgets/widget_shared.h"
#include "game/object_calls.h"
#include <cstring>

namespace pvzre {
namespace {
int ThumbLength(const Slider& s) { return s.lying ? Image_GetWidth(s.thumb) : Image_GetHeight(s.thumb); }
int Length(const Slider& s) { return s.lying ? s.place.width : s.place.height; }
int ThumbPlace(const Slider& s) { return static_cast<int>((Length(s) - ThumbLength(s)) * s.value); }
bool IsOnThumb(const Slider& s, int at) { const int start = ThumbPlace(s); return at >= start && at < start + ThumbLength(s); }
void KeepInside(double& value) {
    if (value < 0) value = 0;
    else if (value > 1) value = 1;
}
void TellValue(Slider* slider) { CallVirtual<void>(slider->listener, kListenerFirst, slider->id, slider->value); }
}  // namespace

void Slider_SetValue(Slider* slider, int lowWord, int highWord) {  // the two halves of a double on the stack
    const int words[] = {lowWord, highWord};
    std::memcpy(&slider->value, words, sizeof words);
    KeepInside(slider->value);
    Tell(slider, slot::MarkFull);
}
REPLACE_VOID(0x5514E0, 8, Slider_SetValue, ecx, s0, s1)

// Three parts of a picture: start, a middle that is repeated, end.
void Slider_Draw(Slider* slider, Graphics* paper) {
    const Rect& place = slider->place;
    const bool lying = slider->lying;
    if (slider->track) {
        int width = Image_GetWidth(slider->track), height = Image_GetHeight(slider->track);
        (lying ? width : height) /= 3;
        const int step = lying ? width : height, length = Length(*slider), across = lying ? (place.height - height) / 2 : 0;
        const auto draw = [&](Graphics* on, int at, int part) {
            const Rect piece{lying ? part * step : 0, lying ? 0 : part * step, width, height};
            Graphics_DrawImagePart(on, slider->track, lying ? at : 0, lying ? across : at, &piece);
        };
        draw(paper, 0, 0);
        {
            PaperCopy middle(paper);
            if (lying) Graphics_ClipRect(&middle, step, across, length - 2 * step, height);
            else Graphics_ClipRect(&middle, 0, step, width, length - 2 * step);
            for (int i = 0; i < (length - 2 * step + step - 1) / step; ++i) draw(&middle, step + i * step, 1);
            draw(paper, length - step, 2);
        }
    }
    if (!slider->thumb) return;
    if (lying) Graphics_DrawImage(paper, slider->thumb, ThumbPlace(*slider), (place.height - Image_GetHeight(slider->thumb)) / 2);
    else Graphics_DrawImage(paper, slider->thumb, (place.width - Image_GetWidth(slider->thumb)) / 2, ThumbPlace(*slider));
}
REPLACE_VOID(0x551550, 4, Slider_Draw, ecx, s0)

// On the thumb it is pulled from now on, beside it the value jumps there.
void Slider_MouseDown(Slider* slider, int x, int y, int) {
    const int at = slider->lying ? x : y;
    if (!IsOnThumb(*slider, at)) return CallVirtual<void>(slider, slot::SetValue, static_cast<double>(at) / Length(*slider));
    SetPointer(slider, Pointer::Pulling);
    slider->pulled = true;
    (slider->lying ? slider->gripX : slider->gripY) = at - ThumbPlace(*slider);
}
REPLACE_VOID(0x551A30, 12, Slider_MouseDown, ecx, s0, s1, s2)

void Slider_MouseMove(Slider* slider, int x, int y) { SetPointer(slider, IsOnThumb(*slider, slider->lying ? x : y) ? Pointer::Pulling : Pointer::Arrow); }
REPLACE_VOID(0x551B90, 8, Slider_MouseMove, ecx, s0, s1)

void Slider_MouseDrag(Slider* slider, int x, int y) {
    if (!slider->pulled) return;
    const double before = slider->value;
    const int at = slider->lying ? x - slider->gripX : y - slider->gripY;
    slider->value = static_cast<double>(at) / (Length(*slider) - ThumbLength(*slider));
    KeepInside(slider->value);
    if (slider->value == before) return;
    TellValue(slider);
    Tell(slider, slot::MarkFull);
}
REPLACE_VOID(0x551C90, 8, Slider_MouseDrag, ecx, s0, s1)

void Slider_MouseUp(Slider* slider, int, int) {
    slider->pulled = false;
    SetPointer(slider, Pointer::Arrow);
    TellValue(slider);
}
REPLACE_VOID(0x551DE0, 8, Slider_MouseUp, ecx, s0, s1)

void Slider_MouseLeave(Slider* slider) { if (!slider->pulled) SetPointer(slider, Pointer::Arrow); }
REPLACE_VOID(0x551E40, 0, Slider_MouseLeave, ecx)
}  // namespace pvzre

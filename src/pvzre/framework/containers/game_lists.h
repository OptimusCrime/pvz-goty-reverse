#pragma once
// The kinds of lists the original has, by what lies in their nodes.
#include "game_list.h"
#include "game_maps.h"

namespace pvzre::containers {
ORIGINAL(0x5A1D90, void*, FontLayer_ConstructCopy, (void* layer, const void* other), STACK(1) REG(ecx, 0))
ORIGINAL(0x5A7000, void, FontLayer_Destruct, (void* layer), REG(ecx, 0))
ORIGINAL(0x5A77D0, void*, ActiveFontLayer_ConstructCopy, (void* layer, const void* other), STACK(1) REG(ecx, 0))
ORIGINAL(0x5A7890, void, ActiveFontLayer_Destruct, (void* layer), REG(ecx, 0))

struct ModalWindow { int words[5]; };                            // what was in front before a window took all input
struct Message { int words[7]; };                                // of Windows, put aside
struct PakCollection { int words[3]; };
struct GraphicsState {                                           // put aside by a drawing function that changes it
    void* target; float numbers[6]; Rect clip; int colour[4]; int font, mode; bool flags[5];
    GraphicsState(const GraphicsState& other) : target(other.target), clip(other.clip), font(other.font), mode(other.mode) {
        std::copy_n(other.numbers, 6, numbers); std::copy_n(other.colour, 4, colour); std::copy_n(other.flags, 5, flags);
    }
};
struct FontLayer {                                               // these two know themselves how to copy
    char fields[0x110];
    FontLayer(const FontLayer& other) { FontLayer_ConstructCopy(this, &other); }
    ~FontLayer() { FontLayer_Destruct(this); }
};
struct ActiveFontLayer {
    char fields[0x30];
    ActiveFontLayer(const ActiveFontLayer& other) { ActiveFontLayer_ConstructCopy(this, &other); }
    ~ActiveFontLayer() { ActiveFontLayer_Destruct(this); }
};

template <class Value> struct ListPart : List<Value> {            // a list as part of a record
    ListPart() { this->Construct(); }
    ListPart(const ListPart& other) { this->ConstructCopy(other); }
    ~ListPart() { this->Destruct(); }
};
struct PopupAd { int words[3]; ListPart<String> texts; bool flags[4]; String first, second; };
struct Transform { float numbers[9]; };

using StringList = List<String>;
inline bool operator==(const String& a, const String& b) { return a.Compare(b) == 0; }
using AddressList = List<Address>;
using NumberPairList = List<NumberPair>;
using RectList = List<Rect>;
using ModalList = List<ModalWindow>;
using MessageList = List<Message>;
using PakList = List<PakCollection>;
using GraphicsList = List<GraphicsState>;
using FontLayerList = List<FontLayer>;
using ActiveLayerList = List<ActiveFontLayer>;
using StringNumberList = List<Pair<String, int>>;
using TransformList = List<Transform>;
using PopupAdList = List<PopupAd>;
static_assert(sizeof(GraphicsState) == 0x4C && sizeof(PopupAd) == 0x64 && sizeof(StringList) == 0x1C);

using StringListMap = Tree<Pair<String, ListPart<Address>>, SmallerNoCase>;
}  // namespace pvzre::containers

#pragma once
// The kinds of lists the original has, by what lies in their nodes.
#include "layout.h"
#include "game_list.h"
#include "game_maps.h"
#include "framework/widgets/widget_records.h"

namespace pvzre {  // written elsewhere
namespace graphics { struct ActiveFontLayer; void ActiveFontLayer_Destruct(ActiveFontLayer* active); }
namespace graphics { struct ActiveFontLayer; ActiveFontLayer* ActiveFontLayer_ConstructCopy(ActiveFontLayer* active, const ActiveFontLayer* from); }
namespace graphics { struct FontLayer; void FontLayer_Destruct(FontLayer* layer); }
namespace graphics { struct FontLayer; FontLayer* FontLayer_ConstructCopy(FontLayer* layer, const FontLayer* from); }
}  // namespace pvzre

namespace pvzre::containers {
inline void* FontLayer_ConstructCopy(void* layer, const void* other) { return Same<void*>(static_cast<graphics::FontLayer* (*)(graphics::FontLayer*, const graphics::FontLayer*)>(pvzre::graphics::FontLayer_ConstructCopy), layer, other); }
inline void FontLayer_Destruct(void* layer) { return Same<void>(static_cast<void (*)(graphics::FontLayer*)>(pvzre::graphics::FontLayer_Destruct), layer); }
inline void* ActiveFontLayer_ConstructCopy(void* layer, const void* other) { return Same<void*>(static_cast<graphics::ActiveFontLayer* (*)(graphics::ActiveFontLayer*, const graphics::ActiveFontLayer*)>(pvzre::graphics::ActiveFontLayer_ConstructCopy), layer, other); }
inline void ActiveFontLayer_Destruct(void* layer) { return Same<void>(static_cast<void (*)(graphics::ActiveFontLayer*)>(pvzre::graphics::ActiveFontLayer_Destruct), layer); }

using ModalWindow = ModalEntry;                                  // what was in front before a window took all input
using Message = base::WindowsMessage;                            // of Windows, put aside
struct PakCollection { void* words[3]; };
struct GraphicsState {                                           // put aside by a drawing function that changes it
    void* target; float numbers[6]; Rect clip; int colour[4]; void* font; int mode; bool flags[5];
    GraphicsState(const GraphicsState& other) : target(other.target), clip(other.clip), font(other.font), mode(other.mode) {
        std::copy_n(other.numbers, 6, numbers); std::copy_n(other.colour, 4, colour); std::copy_n(other.flags, 5, flags);
    }
};
constexpr bool kWide = sizeof(void*) == 8;                       // font_layers.cpp checks these sizes against the records
struct FontLayer {                                               // these two know themselves how to copy
    alignas(void*) char fields[kWide ? 0x168 : 0x110];
    FontLayer(const FontLayer& other) { FontLayer_ConstructCopy(this, &other); }
    ~FontLayer() { FontLayer_Destruct(this); }
};
struct ActiveFontLayer {
    alignas(void*) char fields[kWide ? 0x50 : 0x30];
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
static_assert(In32Bits(sizeof(GraphicsState) == 0x4C && sizeof(PopupAd) == 0x64 && sizeof(StringList) == 0x1C));

using StringListMap = Tree<Pair<String, ListPart<Address>>, SmallerNoCase>;
}  // namespace pvzre::containers

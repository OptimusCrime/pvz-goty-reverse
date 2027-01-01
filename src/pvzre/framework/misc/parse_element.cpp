// One element of an XML file: its texts, its attributes and the order in which they came (re/framework_app.md).
#include "layout.h"
#include "framework/containers/container_functions.h"
#include "framework/misc/parse_shared.h"

namespace pvzre {
using namespace misc;
using AttributeOrder = containers::NumberPairList;  // pairs of addresses: the map and the attribute's place in it
namespace {
inline TextMap* Attributes_Construct(TextMap* map) { return Same<TextMap*>(containers::GameStringMap_ConstructAgain, map); }
inline void Attributes_FreeAll(TextMap* map) { return Same<void>(containers::GameStringMap_FreeAll, map); }

struct Orders { AttributeOrder asRead, asWritten; };
static_assert(In32Bits(sizeof(Orders) == sizeof(XmlElement::order)));
Orders& OrdersOf(XmlElement* element) { return *reinterpret_cast<Orders*>(element->order); }
}  // namespace

AttributeOrder* AttributeList_Construct(AttributeOrder* order) {
    order->Construct();
    return order;
}
REPLACE(0x449090, 4, AttributeList_Construct, s0)

XmlElement* XmlElement_Construct(XmlElement* element) {
    for (Text* text : {&element->section, &element->value, &element->valueAsWritten, &element->instruction}) String_ConstructEmpty(text);
    Attributes_Construct(&element->attributes);
    Attributes_Construct(&element->attributesAsWritten);
    AttributeList_Construct(&OrdersOf(element).asRead);
    AttributeList_Construct(&OrdersOf(element).asWritten);
    return element;
}
REPLACE(0x447FF0, 4, XmlElement_Construct, s0)

// Everything in the opposite order.
void XmlElement_Destruct(XmlElement* element) {
    OrdersOf(element).asWritten.Destruct();
    OrdersOf(element).asRead.Destruct();
    for (TextMap* map : {&element->attributesAsWritten, &element->attributes}) {
        Attributes_FreeAll(map);
        Library_Delete(map->owner);
    }
    for (Text* text : {&element->instruction, &element->valueAsWritten, &element->value, &element->section}) String_Free(text);
}
REPLACE_VOID(0x448090, 4, XmlElement_Destruct, s0)
}  // namespace pvzre

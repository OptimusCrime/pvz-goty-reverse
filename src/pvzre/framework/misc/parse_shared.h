#pragma once
#include "framework/containers/game_lists.h"
// The readers of lists of resources and properties: XML and the older lists of commands (re/framework_app.md, re/resources.md).
#include "layout.h"
#include "framework/misc/file_shared.h"
#include "framework/misc/text_maps.h"

namespace pvzre {
enum class XmlKind : int { None, Start, End, Letters, Instruction, Comment };
struct XmlElement {
    XmlKind kind;
    Text section;                    // the names of the elements around it, with / between
    Text value;                      // the name of the element or the letters
    Text valueAsWritten, instruction;
    misc::TextMap attributes, attributesAsWritten;
    containers::NumberPairList order, orderAsWritten;  // the attributes as they came: the map and the place in it
};
static_assert(In32Bits(offsetof(XmlElement, attributes) == 0x74 && offsetof(XmlElement, order) == 0xB4 && sizeof(XmlElement) == 0xEC));
XmlElement* XmlElement_Construct(XmlElement* element);
void XmlElement_Destruct(XmlElement* element);
struct XmlParser : EncodingParser {
    Text fileName;
    Text error;
    int line;
    bool failed, givesComments;
    Text section;
};
static_assert(In32Bits(offsetof(XmlParser, fileName) == 0x28 && offsetof(XmlParser, line) == 0x60 && offsetof(XmlParser, section) == 0x68));
}  // namespace pvzre

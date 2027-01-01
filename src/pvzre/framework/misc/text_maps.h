#pragma once
// The library's ordered maps from a text to something else (map_records.h) and the order of their keys.
#include "layout.h"
#include "framework/misc/map_records.h"
#include "framework/misc/text_shared.h"

namespace pvzre::misc {
inline bool Less(const Text& a, const Text& b) { return String_Compare(&a, 0, Length(a), Letters(b), Length(b)) < 0; }

using TextNode = Node<Text>;
using TextMap = Map<Text>;
static_assert(In32Bits(sizeof(TextMap) == 0x20 && offsetof(TextNode, value) == 0x28 && offsetof(TextNode, isEnd) == 0x45));
}  // namespace pvzre::misc

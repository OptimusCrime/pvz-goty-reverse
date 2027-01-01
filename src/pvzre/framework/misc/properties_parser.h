#pragma once
// The reader of the file of properties (re/framework_app.md).
#include <cstddef>
#include <cstdint>

#include "layout.h"
#include "game/records.h"

namespace pvzre {
struct XmlParser;
struct PropertiesParser {
    void* table;
    std::uint8_t* program;
    XmlParser* xml;
    Text error;
    bool failed;
};
static_assert(In32Bits(offsetof(PropertiesParser, failed) == 0x28 && sizeof(PropertiesParser) == 0x2C));
}  // namespace pvzre

#pragma once
// Keeps what the game has drawn while it plays a recording back, so that two builds can be compared point by point where no screen shows them (tools/compare_pictures.py).
#include <filesystem>

namespace pvzre {
struct Program;
void Pictures_Keep(const std::filesystem::path& folder);  // from now on, as bitmaps named by the update
void Pictures_Drawn(const Program* program);               // after every drawing
}  // namespace pvzre

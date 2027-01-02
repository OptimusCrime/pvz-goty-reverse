// See pictures.h.
#include "replay/pictures.h"

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "framework/app/program_record.h"
#include "framework/graphics/directdraw_shared.h"
#include "system.h"

namespace pvzre {
namespace {
constexpr int kEvery = 250;  // updates
std::filesystem::path g_folder;
int g_next = 0;

// The surface into which the game draws, as 0xRRGGBB, from the top down.
struct Drawn { int width = 0, height = 0; std::vector<std::uint32_t> pixels; };
Drawn Read(void* surface) {
    using namespace graphics;
    constexpr int kToRead = 0x11;  // and wait for it
    Drawn drawn;
    graphics::SurfaceDescription locked{};
    locked.size = kOldDescriptionSize;
    if (!surface || CallDirectX(surface, kSurfaceLock, nullptr, &locked, kToRead, nullptr) != 0) return drawn;
    constexpr int kBits = 32;
    if (locked.pixels.bits == kBits) {
        drawn.width = locked.width;
        drawn.height = locked.height;
        for (int y = 0; y < locked.height; ++y) {
            const auto* const row = reinterpret_cast<const std::uint32_t*>(locked.bits + y * locked.pitch);
            for (int x = 0; x < locked.width; ++x) drawn.pixels.push_back(row[x] & 0xFFFFFF);
        }
    }
    CallDirectX(surface, kSurfaceUnlock, nullptr);
    return drawn;
}
void Write(const std::filesystem::path& path, const Drawn& drawn) {
    std::FILE* const file = OpenFile(path, "wb");
    if (!file) return;
    constexpr std::uint16_t kMark = 0x4D42, kOnePlane = 1, kBits = 32;
    const std::uint32_t bytes = static_cast<std::uint32_t>(drawn.pixels.size() * sizeof(std::uint32_t)), kHeads = 54, kInfo = 40;
    const std::uint32_t head[] = {kHeads + bytes, 0, kHeads, kInfo, static_cast<std::uint32_t>(drawn.width), static_cast<std::uint32_t>(-drawn.height), kOnePlane | kBits << 16, 0, bytes, 0, 0, 0, 0};
    std::fwrite(&kMark, sizeof kMark, 1, file);
    std::fwrite(head, sizeof head, 1, file);
    std::fwrite(drawn.pixels.data(), sizeof(std::uint32_t), drawn.pixels.size(), file);
    std::fclose(file);
}
}  // namespace

void Pictures_Keep(const std::filesystem::path& folder) {
    g_folder = folder;
    std::error_code ignored;
    std::filesystem::create_directories(folder, ignored);
}
void Pictures_Drawn(const Program* program) {
    if (g_folder.empty() || program->updates < g_next || !program->loaded || !program->device) return;
    g_next = (program->updates / kEvery + 1) * kEvery;
    const auto& drawing = *reinterpret_cast<const graphics::DDInterface*>(program->device);
    if (const Drawn drawn = Read(drawing.drawSurface); drawn.width) Write(g_folder / (std::to_string(program->updates) + ".bmp"), drawn);
}
}  // namespace pvzre

// See draws.h.
#include "replay/hook.h"
#include "system.h"
#include "replay/draws.h"

#include <cstdint>
#include <cstdio>
#include <map>
#include "framework/app/program_record.h"
#include "replay/pictures.h"

namespace pvzre {
bool SexyAppBase_DrawDirtyStuff(Program* program);

namespace {
using Draw = Step<kDrawAt, SexyAppBase_DrawDirtyStuff>;
FILE* g_noted = nullptr;
bool g_follow = false, g_haveList = false;
std::map<std::uint32_t, int> g_list;  // update, number of pictures after it
std::uint32_t g_update = 0; int g_drawn = 0;  // the last update that was looked at, and its pictures so far

int StillToDraw(const Program* program) {
    const std::uint32_t now = static_cast<std::uint32_t>(program->updates);
    if (now != g_update) { g_update = now; g_drawn = 0; }
    if (!g_haveList) return 1 - g_drawn;
    const auto found = g_list.find(now); return (found == g_list.end() ? 0 : found->second) - g_drawn;
}
bool DrawAndKeep(Program* program) {
    const bool drawn = Draw::GoOn(program);
    Pictures_Drawn(program);
    return drawn;
}
bool DrawInTime(Program* program) {
    if (g_noted) { const std::uint32_t now = static_cast<std::uint32_t>(program->updates); fwrite(&now, sizeof now, 1, g_noted); if (now % 100 == 0) fflush(g_noted); }
    if (!g_follow || !program->loaded) return Draw::GoOn(program);  // while loading nothing depends on it
    if (StillToDraw(program) <= 0) { program->wasUpdated = false; program->drawsAlways = true; return false; }  // as the original leaves it when nothing is to be drawn (0x5d5bd2)
    ++g_drawn;
    return DrawAndKeep(program);
}
}  // namespace

bool Draws_Note(const std::filesystem::path& file) { return (g_noted = OpenFile(file, "wb")) != nullptr; }
int Draws_Follow(const std::filesystem::path& file) {
    g_follow = true; std::FILE* const f = OpenFile(file, "rb");
    if (!f) return -1;
    int count = 0; g_haveList = true;
    for (std::uint32_t update; fread(&update, sizeof update, 1, f) == 1; ++count) ++g_list[update];
    fclose(f); return count;
}
void Draws_Attach() { Draw::In(DrawInTime); }
void Draws_BeforeUpdate(Program* program) {
    if (!g_follow || !program->loaded) return;
    while (StillToDraw(program) > 0) {
        ++g_drawn;
        DrawAndKeep(program);
    }
}
}  // namespace pvzre

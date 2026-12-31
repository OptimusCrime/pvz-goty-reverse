// What a developer may have written over the lawn: the next wave, the music, how much of everything there is (re/board_small_parts.md).
#include <cstdlib>
#include <initializer_list>

#include "game/app/app_originals.h"
#include "game/drawing/draw_screens.h"
#include "game/screens/make_shared.h"

namespace pvzre {
int Board_WaveHealth(Board* board, int wave);
Zombie* Board_FindBoss(Board* board);
int Tune_Handle(Music* music, int copy);

namespace {
ORIGINAL(0x4218A0, void, String_AppendPart, (Text* text, const Text* from, int start, int length), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5A0E10, int, Graphics_DrawStringWordWrapped, (Graphics* g, const Text* text, int x, int y, int width, int lineHeight, int align, int* widest), STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x607010, Text*, Text_FormatPlain, (Text* result, const char* pattern), STACK(1) STACK(0))

enum class TestView { None, Waves, Music, Memory, Frames };
enum Copy { kMain = 0, kDrums = 1, kCymbals = 2 };

// Places of the patterns in the original.
namespace pattern {
constexpr std::uintptr_t Waves = 0x6EC8C4, Wave = 0x6EC8DC, TooSoon = 0x6EC8F4, SinceWave = 0x6EC900, NextWave = 0x6EC91C, Health = 0x6EC940, BeforeFirst = 0x6EC978, BigWave = 0x6EC99C;
constexpr std::uintptr_t BossSpawn = 0x6EC9B4, BossStomp = 0x6EC9C0, BossBungee = 0x6EC9CC, BossHead = 0x6EC9D8, BossHealth = 0x6EC9E4;
constexpr std::uintptr_t Music = 0x6EC9F8, NoMusic = 0x6ECA08, Burst = 0x6ECA14, BurstOff = 0x6ECA24, BurstStarts = 0x6ECA28, BurstOn = 0x6ECA38, BurstEnds = 0x6ECA50;
constexpr std::uintptr_t DrumsOff = 0x6ECA60, DrumsWillStart = 0x6ECA6C, DrumsOn = 0x6ECA80, DrumsWillEnd = 0x6ECA8C, DrumsFade = 0x6ECAA0, NewLine = 0x6ECABC;
constexpr std::uintptr_t Order = 0x6ECAC0, Unsynced = 0x6ECADC, Speeds = 0x6ECB00, DrumOrder = 0x6ECB1C, DrumsUnsynced = 0x6ECB38;
constexpr std::uintptr_t Memory = 0x6ECB4C, Attachments = 0x6ECB5C, Emitters = 0x6ECB6C, Particles = 0x6ECB7C, Systems = 0x6ECB8C, Trails = 0x6ECBA4, Animations = 0x6ECBB0;
constexpr std::uintptr_t Zombies = 0x6ECBC0, Plants = 0x6ECBCC, Projectiles = 0x6ECBD8, Coins = 0x6ECBE8, Mowers = 0x6ECBF4, GridItems = 0x6ECC04, Frames = 0x6ECC14;
constexpr std::uintptr_t Nothing = 0x6EB2E8;
}

class Page {
public:
    Page() : text_(GameText(pattern::Nothing)) {}
    template <class... Values>
    void Add(std::uintptr_t pattern, Values... values) {
        MadeText line;
        reinterpret_cast<Text*(__cdecl*)(Text*, const char*, ...)>(Text_FormatPlain_at_0x607010)(&line, GameText(pattern), values...);
        String_AppendPart(&text_, &line, 0, -1);
    }
    // White with a black edge.
    void Draw(Graphics* g) const {
        constexpr Colour kWhiteWords{kFull, kFull, kFull, kFull};
        constexpr int kX = 10, kY = 90;
        Graphics_SetColor(g, &g_black);
        for (const Shift by : {Shift{0, -1}, Shift{0, 1}, Shift{-1, 0}, Shift{1, 0}}) Write(g, kX + by.x, kY + by.y);
        Graphics_SetColor(g, &kWhiteWords);
        Write(g, kX, kY);
    }
private:
    void Write(Graphics* g, int x, int y) const {
        constexpr int kNeverBreak = 10'000'000, kOfFont = -1, kLeft = -1;
        Graphics_DrawStringWordWrapped(g, &text_, x, y, kNeverBreak, kOfFont, kLeft, nullptr);
    }
    OwnText text_;
};
float ShareOf(int part, int whole) { return static_cast<float>(static_cast<double>(part) / whole); }
double PerCent(float share) { return share * 100.0; }

void WriteWaves(Page& page, Board* board) {
    constexpr int kSoonest = 400;  // no wave comes earlier
    const int since = board->waveWait - board->nextWaveIn;
    const float waited = ShareOf(since, board->waveWait);
    page.Add(pattern::Waves);
    page.Add(pattern::Wave, board->wavesStarted, board->waves);
    page.Add(pattern::SinceWave, since, GameText(since > kSoonest ? pattern::Nothing : pattern::TooSoon));
    page.Add(pattern::NextWave, board->nextWaveIn, board->waveWait, PerCent(waited));
    if (board->hurryBelow == -1) page.Add(pattern::BeforeFirst);
    else {
        const int health = Board_WaveHealth(board, board->wavesStarted - 1), lost = board->waveHealth - board->hurryBelow, toLose = lost > 1 ? lost : 1;
        page.Add(pattern::Health, health, board->hurryBelow, PerCent(ShareOf(board->hurryBelow - health + toLose, toLose)));
    }
    if (board->bigWaveIn > 0) page.Add(pattern::BigWave, board->bigWaveIn);
    const Zombie* const boss = Board_FindBoss(board);
    if (!boss) return;
    page.Add(pattern::BossSpawn, boss->count);
    page.Add(pattern::BossStomp, boss->stampIn);
    page.Add(pattern::BossBungee, boss->bungeesIn);
    page.Add(pattern::BossHead, boss->headDownIn);
    page.Add(pattern::BossHealth, boss->health, boss->fullHealth);
}

// Where one of the files is: position in the score, and the row there, four times as fine.
struct Position {
    Position(const Music* music, Copy copy) {
        const std::uint32_t both = MusicOutput_Order(music->app->musicOutput, music->copies[copy]);
        order = static_cast<int>(both & 0xFFFF);
        row = static_cast<int>(both >> 16);
    }
    int order, row;
};
void WriteStates(Page& page, const Music* music) {
    constexpr int kBurstStarts = 400, kBurstLasts = 800, kDrumsFade = 50;
    page.Add(pattern::Burst);
    switch (music->burst) {
    case 0: page.Add(pattern::BurstOff); break;
    case 1: page.Add(pattern::BurstStarts, music->burstTime, kBurstStarts); break;
    case 2: page.Add(pattern::BurstOn, music->burstTime, kBurstLasts); break;
    case 3: page.Add(pattern::BurstEnds, music->burstTime, kBurstLasts); break;
    }
    switch (music->drums) {
    case 0: page.Add(pattern::DrumsOff); break;
    case 1: page.Add(pattern::DrumsWillStart); break;
    case 2: page.Add(pattern::DrumsOn); break;
    case 3: page.Add(pattern::DrumsWillEnd); break;
    case 4: page.Add(pattern::DrumsFade, music->drumTime, kDrumsFade); break;
    }
    page.Add(pattern::NewLine);
}
void WriteMusic(Page& page, Board* board) {
    constexpr int kNight = 2, kRowParts = 4, kMostApart = 128;  // further apart means another place in the score
    constexpr int kGetAttribute = 0xA4, kSpeed = 3;
    Music* const music = board->app->music;
    page.Add(pattern::Music);
    page.Add(pattern::Wave, board->wavesStarted, board->waves);
    if (music->copies[kMain] == -1) return page.Add(pattern::NoMusic);
    WriteStates(page, music);
    const Position main(music, kMain);
    page.Add(pattern::Order, main.order, main.row / kRowParts);
    if (IsOneOf(music->tune, 1, 3, 4, 5)) {
        const Position cymbals(music, kCymbals), drums(music, kDrums);
        const int cymbalsBehind = cymbals.row - main.row, drumsBehind = drums.row - main.row;
        if (main.order == cymbals.order && main.order == drums.order && (std::abs(cymbalsBehind) > 1 || std::abs(drumsBehind) > 1)) page.Add(pattern::Unsynced, cymbalsBehind, drumsBehind);
        const int handles[] = {Tune_Handle(music, music->copies[kMain]), Tune_Handle(music, music->copies[kCymbals]), Tune_Handle(music, music->copies[kDrums])};
        int speeds[3];
        for (int i = 0; i < 3; ++i) speeds[i] = CallLibrary<int>(g_scorePlayer, kGetAttribute, handles[i], kSpeed);
        page.Add(pattern::Speeds, speeds[0], speeds[1], speeds[2]);
    } else if (music->tune == kNight) {
        const Position drums(music, kDrums);
        page.Add(pattern::DrumOrder, drums.order, drums.row / kRowParts);
        const int behind = drums.row - main.row;
        if (std::abs(behind) > 1 && std::abs(behind) <= kMostApart) page.Add(pattern::DrumsUnsynced, behind);
    }
}

void WriteMemory(Page& page, Board* board) {
    const Effects& effects = *board->app->effects;
    page.Add(pattern::Memory);
    page.Add(pattern::Attachments, effects.attachments->live);
    page.Add(pattern::Emitters, effects.particles->emitters.live);
    page.Add(pattern::Particles, effects.particles->particles.live);
    page.Add(pattern::Systems, effects.particles->systems.live);
    page.Add(pattern::Trails, static_cast<const Pool<Animation>*>(effects.trails)->live);
    page.Add(pattern::Animations, effects.animations->live);
    page.Add(pattern::Zombies, board->zombies.live);
    page.Add(pattern::Plants, board->plants.live);
    page.Add(pattern::Projectiles, board->projectiles.live);
    page.Add(pattern::Coins, board->coins.live);
    page.Add(pattern::Mowers, board->mowers.live);
    page.Add(pattern::GridItems, board->gridItems.live);
}
}  // namespace

void Board_DrawDebugText(Board* board, Graphics* g) {
    Page page;
    switch (static_cast<TestView>(board->testView)) {
    case TestView::None: return;
    case TestView::Waves: WriteWaves(page, board); break;
    case TestView::Music: WriteMusic(page, board); break;
    case TestView::Memory: WriteMemory(page, board); break;
    case TestView::Frames: page.Add(pattern::Frames); break;
    }
    Graphics_SetFont(g, board->testFont);
    page.Draw(g);
}
REPLACE_VOID(0x41C370, 4, Board_DrawDebugText, ecx, s0)
}  // namespace pvzre

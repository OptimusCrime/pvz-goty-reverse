// The neighbour: how he comes, talks and goes (re/intro.md). What he says is chosen elsewhere.
#include "framework/misc/text_print.h"
#include "game/app/app_originals.h"

namespace pvzre {
Animation* App_AddReanim(App* app, float x, float y, int order, int kind);
void App_FreeReanim(App* app, std::uint32_t id);
void CrazyDave_StopSounds(App* app);

namespace {
enum { kAway = 0, kComes = 1, kLeaves = 2, kStands = 3, kTalks = 4, kTalksHolding = 5, kHolds = 6 };
constexpr int kNoLine = -1, kLooksHead = 0x5F, kMixing = 20, kLoopEnds = 3, kLoopBlink = 5;

std::uint32_t& AnimationId(App* app) { return FieldAt<std::uint32_t>(app, 0x960); }
std::uint32_t& BlinkId(App* app) { return FieldAt<std::uint32_t>(app, 0x96C); }
int& BlinkTime(App* app) { return FieldAt<int>(app, 0x968); }
Animation* Body(App* app) { return app->effects ? app->effects->animations->Find(AnimationId(app)) : nullptr; }
AnimationTrack& TrackOf(Animation* body, const char* name) { return body->tracks[Reanim_TrackNumber(body, name)]; }
int NextBlink() { return RandomBelow(401) + 400; }
void Silent(App* app) { app->neighbourLine = kNoLine; String_Clear(&NeighbourWords(app)); }
bool Says(App* app, const char* word, int length) { return String_IndexOf(&NeighbourWords(app), word, length, 0) != -1; }
}  // namespace

void CrazyDave_Enter(App* app) {
    Pool<Animation>* const animations = app->effects->animations;
    Animation* const body = Effects_AddReanim(animations);
    body->pool = animations;
    body->drawOrder = 0;
    body->kind = kLooksHead;
    Reanim_EnsureLoaded(kLooksHead, 0);
    Reanim_Initialise(body, &g_animationData[kLooksHead], 0, 0);
    body->hanging = true;
    int first, count;
    Reanim_SetTrackRange(body, g_partDaveHolds, &first, &count);
    body->baseFrame = first;
    AnimationId(app) = body->id;
    body->rate = 24;
    body->at = 0;
    body->lastTime = -1;
    body->loop = kLoopEnds;
    body->loops = 0;
    Reanim_SetTrackRange(body, g_partDaveEnters, &body->firstFrame, &body->frameCount);
    app->neighbour = kComes;
    Silent(app);
    BlinkTime(app) = NextBlink();
    if (app->state == AppState::Intro && app->board && ModeOrLevel(app, Mode::NoFog, 40)) {  // the storm: he is dark
        for (int part = 0; part < 3; ++part) body->tint[part] = 64;
        body->tint[3] = 255;
    }
}
REPLACE_VOID(0x4599D0, 0, CrazyDave_Enter, ebx)

// Takes away what hangs on his hand.
void CrazyDave_ClearHand(App* app) {
    Animation& body = app->effects->animations->block[AnimationId(app) & 0xFFFF];
    std::uint32_t& attached = TrackOf(&body, g_trackDaveHand).attached;
    if (attached == 0) return;
    Attachment* const held = g_effects->attachments->Find(attached);
    attached = 0;
    if (held) Attachment_Free(held);
}
REPLACE_VOID(0x459CE0, 0, CrazyDave_ClearHand, ecx)

void CrazyDave_Free(App* app) {
    Animation* const body = Body(app);
    if (!body) return;
    Reanim_Free(body);
    app->neighbour = kAway;
    AnimationId(app) = 0;
    Silent(app);
    CrazyDave_StopSounds(app);
}
REPLACE_VOID(0x459B10, 0, CrazyDave_Free, eax)

void CrazyDave_Leave(App* app) {
    Animation* const body = Body(app);
    if (!body) return;
    if (app->neighbour == kTalksHolding || app->neighbour == kHolds) CrazyDave_ClearHand(app);
    Reanim_PlayAndStart(body, g_partDaveLeaves, kLoopEnds, kMixing, 24);
    TrackOf(body, g_trackDaveMouth).picture = nullptr;
    app->neighbour = kLeaves;
    Silent(app);
    CrazyDave_StopSounds(app);
}
REPLACE_VOID(0x459B80, 0, CrazyDave_Leave, eax)

// Back to standing; what he held is taken away, but not in the advert.
void CrazyDave_StopTalking(App* app) {
    const bool clears = app->mode != Mode::Advert;
    if (clears && app->neighbour == kTalksHolding) CrazyDave_ClearHand(app);
    Animation* const body = &app->effects->animations->block[AnimationId(app) & 0xFFFF];
    TrackOf(body, g_trackDaveMouth).picture = nullptr;
    if (app->neighbour == kTalksHolding && !clears) {
        Reanim_PlayAndStart(body, g_partDaveHolds, 0, kMixing, 12);
        app->neighbour = kHolds;
    } else if (app->neighbour == kTalks || app->neighbour == kTalksHolding) {
        Reanim_PlayAndStart(body, g_partDaveStands, 0, kMixing, 12);
        app->neighbour = kStands;
    }
    Silent(app);
    CrazyDave_StopSounds(app);
}
REPLACE_VOID(0x45A780, 4, CrazyDave_StopTalking, s0)

// The words of a line with the player's name, money and the price of the next slot in them.
Text* CrazyDave_StartLine(App* app, Text* words, int line) {
    Text_Format(words, g_lineName, line);
    const auto put = [&](const char* name, const Text* by) {
        MadeText whole;
        String_AssignPart(words, Text_ReplaceName(&whole, words, name, by), 0, -1);
    };
    put(g_wordPlayer, reinterpret_cast<const Text*>(app->player));  // its name comes first
    const auto putAmount = [&](const char* name, int amount) {
        MadeText made;
        Text_FormatMoney(&made, amount);
        const OwnText copy(Letters(&made));
        put(name, &copy);
    };
    putAmount(g_wordMoney, app->player->money);
    putAmount(g_wordSlotPrice, PriceOfNextSlot());
    return words;
}
REPLACE(0x4595F0, 8, CrazyDave_StartLine, ecx, s0, s1)

void CrazyDave_Say(App* app, int line) {
    app->neighbourLine = line;
    MadeText words;
    CrazyDave_StartLine(app, &words, line);
    CrazyDave_UpdateTalk(app, &words);
}
REPLACE_VOID(0x459C70, 4, CrazyDave_Say, esi, s0)

// Lines that belong together have numbers one after the other; false when there is no next one.
bool CrazyDave_NextLine(App* app) {
    const int next = app->neighbourLine + 1;
    MadeText name;
    Text_Format(&name, g_lineName, next);
    if (!Text_Exists(&name)) return false;
    CrazyDave_Say(app, next);
    return true;
}
REPLACE(0x459550, 0, CrazyDave_NextLine, ecx)

// Movements that end go over into standing; his mouth while he is quiet; he blinks now and then.
void CrazyDave_Update(App* app) {
    Animation* const body = Body(app);
    if (!body) return;
    if (body->loops > 0) {
        if (app->neighbour == kComes || app->neighbour == kTalks) {
            Reanim_PlayAndStart(body, g_partDaveStands, 0, kMixing, 12);
            app->neighbour = kStands;
        } else if (app->neighbour == kTalksHolding) {
            Reanim_PlayAndStart(body, g_partDaveHolds, 0, kMixing, 12);
            app->neighbour = kHolds;
        } else if (app->neighbour == kLeaves) CrazyDave_Free(app);
    }
    if (app->neighbour == kStands || app->neighbour == kHolds) {
        if (Says(app, g_wordMouthBigSmile, 17)) TrackOf(body, g_trackDaveMouth).picture = g_mouthBigSmile;
        else if (Says(app, g_wordMouthSmallSmile, 19)) TrackOf(body, g_trackDaveMouth).picture = g_mouthSmallSmile;
        else if (Says(app, g_wordMouthBigRound, 14)) TrackOf(body, g_trackDaveMouth).picture = g_mouthBigRound;
        else if (Says(app, g_wordMouthSmallRound, 16)) TrackOf(body, g_trackDaveMouth).picture = g_mouthSmallRound;
    }
    if (app->neighbour >= kStands && app->neighbour <= kHolds && --BlinkTime(app) <= 0) {
        BlinkTime(app) = NextBlink();
        Animation* const lids = App_AddReanim(app, 0, 0, 0, kLooksHead);
        Reanim_SetPart(lids, g_partBlink);
        lids->rate = 15;
        lids->loop = kLoopBlink;
        Reanim_AttachTo(lids, body, g_trackDaveHead);
        for (int part = 0; part < 4; ++part) lids->tint[part] = body->tint[part];
        Reanim_SetTrackGroup(body, g_trackDaveEyes, -1);
        BlinkId(app) = lids->id;
    }
    Animation* const lids = app->effects->animations->Find(BlinkId(app));
    if (lids && lids->loops > 0) {
        Reanim_SetTrackGroup(body, g_trackDaveEyes, 0);
        App_FreeReanim(app, BlinkId(app));
        BlinkId(app) = 0;
    }
    Reanim_Update(body);
}
REPLACE_VOID(0x45A8F0, 0, CrazyDave_Update, edi)
}  // namespace pvzre

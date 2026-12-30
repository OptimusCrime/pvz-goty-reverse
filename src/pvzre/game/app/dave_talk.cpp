// The neighbour speaks: words in braces inside his line choose movement, sound and what he holds; without them its length does (re/intro.md).
#include "game/intro/intro_shared.h"

namespace pvzre {
Animation* App_AddReanim(App* app, float x, float y, int order, int kind);
void App_PlaySoundGroup(App* app, int kind);
AttachedPart* Attachment_AddReanim(std::uint32_t* attached, Animation* animation, float x, float y);
void CrazyDave_ClearHand(App* app);
Text* CrazyDave_StartLine(App* app, Text* words, int line);
void CrazyDave_StopSounds(App* app);

namespace {
enum { kTalks = 4, kTalksHolding = 5, kHolds = 6 };
enum { kSoundShort = 95, kSoundMiddle = 96, kSoundLong = 97, kSoundShake = 98, kSoundScream = 102, kSoundScreamLow = 103 };
constexpr int kMixing = 50, kLoops = 0, kOnce = 3, kUsualRate = 12, kNut = 5, kHammer = 97, kBag = 106, kTreeFood = 119, kShortLine = 23, kMiddleLine = 52, kUsualTime = 100;

int LengthOf(const char* word) {
    int length = 0;
    while (word[length]) ++length;
    return length;
}
bool Says(const Text* words, const char* word) { return String_IndexOf(words, word, LengthOf(word), 0) != -1; }

// The letters that are spoken: without those in braces.
int SpokenLetters(const Text* words) {
    const char* const letters = Letters(words);
    int count = 0;
    bool silent = false;
    for (int at = 0; at < static_cast<int>(words->size); ++at) {
        if (letters[at] == '{') silent = true;
        else if (letters[at] == '}') silent = false;
        else if (!silent) ++count;
    }
    return count;
}

// Puts something into his hand and lets him talk with it.
void Hold(Animation* body, Animation* thing, float x, float y, float size = 0) {
    AttachedPart* const part = Attachment_AddReanim(&body->tracks[Reanim_TrackNumber(body, g_trackDaveHand)].attached, thing, x, y);
    if (size != 0) part->matrix[0] = part->matrix[4] = size;
    Reanim_Update(body);
}
Animation* TakeThing(App* app, Animation* body, int kind, const char* part, int loop, float rate) {
    Reanim_PlayAndStart(body, g_partTalksHolding, kLoops, kMixing, kUsualRate);
    Animation* const thing = App_AddReanim(app, 0, 0, 0, kind);
    Reanim_PlayAndStart(thing, part, loop, 0, rate);
    return thing;
}
Animation* TakeBag(App* app, Animation* body, int kind) {
    Animation* const bag = TakeThing(app, body, kind, g_partBag, kOnce, 24);
    bag->rate = 0;
    return bag;
}
// True when his line shows something.
bool ShowThing(App* app, Animation* body, const Text* words, bool sounds) {
    if (Says(words, g_wordShowsNut)) {
        Hold(body, TakeThing(app, body, kNut, g_partDaveStands, kLoops, kUsualRate), 100, 393, 1.2f);
        if (sounds) PlayGroup(*app, kSoundScreamLow);
        return true;
    }
    if (Says(words, g_wordShowsHammer)) {
        Animation* const hammer = TakeThing(app, body, kHammer, g_partHammerHits, kOnce, 24);
        hammer->at = 1;
        Hold(body, hammer, 62, 445, 1.5f);
    } else if (Says(words, g_wordShowsFertiliser)) Hold(body, TakeBag(app, body, kBag), 102, 412);
    else if (Says(words, g_wordShowsTreeFood)) Hold(body, TakeBag(app, body, kTreeFood), 102, 412);
    else if (Says(words, g_wordShowsMoney)) {
        Animation* const bag = TakeBag(app, body, kBag);
        Reanim_SetPictureOfTrack(bag, g_partBag, g_pictureMoneyBag);
        Hold(body, bag, 90, 405);
    } else return false;
    if (sounds) App_PlaySoundGroup(app, kSoundMiddle);
    return true;
}

// The number behind a word in his present line, which is also kept; without it the usual time.
int TimeInLine(Intro* intro, const char* word) {
    MadeText words;
    CrazyDave_StartLine(intro->app, &words, intro->advertLine);
    const int length = LengthOf(word), at = String_IndexOf(&words, word, length, 0);
    if (at == -1) return kUsualTime;
    const int end = String_IndexOf(&words, g_wordEnds, 1, at);
    MadeText digits;
    String_Part(&digits, &words, at + length, end - at - length);
    const char* letter = Letters(&digits);
    while (*letter == ' ' || (*letter >= '\t' && *letter <= '\r')) ++letter;
    const bool minus = *letter == '-';
    if (minus || *letter == '+') ++letter;
    int number = 0;
    for (; *letter >= '0' && *letter <= '9'; ++letter) number = 10 * number + (*letter - '0');
    return intro->number38 = minus ? -number : number;
}
}  // namespace

void CrazyDave_UpdateTalk(App* app, Text* words) {
    Animation* const body = &app->effects->animations->block[app->neighbourAnimation & 0xFFFF];
    const bool holds = Says(words, g_wordHolds);
    if ((app->neighbour == kTalksHolding || app->neighbour == kHolds) && !holds) CrazyDave_ClearHand(app);
    const bool sounds = !Says(words, g_wordQuiet);
    if (sounds) CrazyDave_StopSounds(app);
    const int spoken = SpokenLetters(words);
    Reanim_SetPictureOfTrack(body, g_trackDaveMouth, nullptr);

    const auto talk = [&](const char* part, int loop) { Reanim_PlayAndStart(body, part, loop, kMixing, kUsualRate); };
    if (app->neighbour != kTalks || sounds) {  // else he goes on as he is
        int now = kTalks;
        if (holds) {
            talk(g_partTalksHolding, kLoops);
            if (sounds) PlayGroup(*app, Says(words, g_wordShort) ? kSoundShort : Says(words, g_wordScream) ? kSoundScream : kSoundMiddle);
            now = kTalksHolding;
        } else if (Says(words, g_wordShake)) {
            talk(g_partShakes, kOnce);
            if (sounds) PlayGroup(*app, kSoundShake);
        } else if (Says(words, g_wordScream)) {
            talk(g_partTalksShort, kOnce);
            if (sounds) PlayGroup(*app, kSoundScream);
        } else if (Says(words, g_wordScreamLow)) {
            talk(g_partTalksMiddle, kOnce);
            if (sounds) PlayGroup(*app, kSoundScreamLow);
        } else if (ShowThing(app, body, words, sounds)) now = kTalksHolding;
        else {
            const int length = spoken < kShortLine ? 0 : spoken < kMiddleLine ? 1 : 2;
            const char* const parts[] = {g_partTalksShort, g_partTalksMiddle, g_partTalksLong};
            talk(parts[length], kOnce);
            if (sounds) App_PlaySoundGroup(app, kSoundShort + length);
        }
        app->neighbour = now;
    }
    String_AssignPart(&NeighbourWords(app), words, 0, -1);
}
REPLACE_VOID(0x459DB0, 8, CrazyDave_UpdateTalk, s0, s1)

// The advert's lines say themselves how long to wait before them ...
int Dave_LineDelay(Intro* intro) { return TimeInLine(intro, g_wordDelay); }
REPLACE(0x441D90, 0, Dave_LineDelay, edi)

// ... and how long they stay.
int Dave_LineTime(Intro* intro) { return TimeInLine(intro, g_wordTime); }
REPLACE(0x441EA0, 0, Dave_LineTime, edi)
}  // namespace pvzre

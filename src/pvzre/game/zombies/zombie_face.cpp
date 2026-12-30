// Zombies with a face the player has made: which tracks of the head are shown, in which colours (re/almanac.md).
#include <cstring>

#include "game/zombies/zombie_originals.h"

namespace pvzre {
struct FacePart { int drawing[8]; const char* track; int group; };  // one piece to choose: hair, glasses ...
static_assert(sizeof(FacePart) == 0x28);
namespace {
struct FaceParts { std::uintptr_t first; int count; };
constexpr FaceParts kHair{0x723F00, 16}, kBeards{0x724180, 24}, kGlassesA{0x724770, 16}, kTrinkets{0x724540, 14}, kExtras{0x724BD0, 15}, kHats{0x724E28, 14};
constexpr int kHidden = -1, kChoices = 9, kOwnLetters = 16;

// The outline of a piece is a track of its own.
struct OutlineName {
    Text text;
    explicit OutlineName(const char* track) {
        text.capacity = kOwnLetters - 1;
        text.size = 0;
        text.inside[0] = 0;
        String_AssignLetters(&text, track, static_cast<int>(std::strlen(track)));
        String_AppendLetters(&text, "_line", 5);
    }
    ~OutlineName() { if (text.capacity >= kOwnLetters) Crt_Delete(Far()); }
    OutlineName(const OutlineName&) = delete;
    char* Far() const { char* far_; std::memcpy(&far_, text.inside, sizeof far_); return far_; }
    const char* Letters() const { return text.capacity >= kOwnLetters ? Far() : text.inside; }
};
void SetPart(Animation* head, const char* track, int group, int outlineGroup) {
    Reanim_SetTrackGroup(head, track, group);
    const OutlineName outline(track);
    if (Reanim_HasTrack(head, outline.Letters())) Reanim_SetTrackGroup(head, outline.Letters(), outlineGroup);
}
Animation* HeadOf(const Zombie* z, const App* app) { return SurelyAnimation(app, z->secondAnimation); }
}

void Zombie_HideFaceTracks(Zombie* zombie, App* app) {
    Animation* head = HeadOf(zombie, app);
    for (const FaceParts& parts : {kHair, kBeards, kGlassesA, kTrinkets, kExtras, kHats})
        for (int i = 0; i < parts.count; ++i) SetPart(head, reinterpret_cast<const FacePart*>(parts.first)[i].track, kHidden, kHidden);
}
REPLACE_VOID(0x534DE0, 0, Zombie_HideFaceTracks, edx, s0)

void Zombie_ApplyZombatar(Zombie* zombie, App* app, const int* face) {
    constexpr int kSkin = 0, kClothes = 1, kBackdrop = 8;  // not parts of the head
    const auto* colours = reinterpret_cast<const Colour*>(0x7AA898);
    const auto* white = reinterpret_cast<const Colour*>(0x7AAB88);
    Zombie_HideFaceTracks(zombie, app);
    Animation* head = HeadOf(zombie, app);
    for (int choice = 0; choice < kChoices; ++choice) {
        if (choice == kSkin || choice == kClothes || choice == kBackdrop) continue;
        const FacePart* part = Zombatar_ChosenPart(face, &choice);
        if (!part) continue;
        Reanim_SetTrackGroup(head, part->track, part->group);
        const Colour& colour = face[choice] == -1 ? *white : colours[face[choice]];
        int* tint = head->tracks[Reanim_TrackNumber(head, part->track)].colour;
        tint[0] = colour.red;
        tint[1] = colour.green;
        tint[2] = colour.blue;
        tint[3] = colour.alpha;
        const OutlineName outline(part->track);
        if (Reanim_HasTrack(head, outline.Letters())) Reanim_SetTrackGroup(head, outline.Letters(), part->group + 1);
    }
}
REPLACE_VOID(0x5353A0, 0, Zombie_ApplyZombatar, ecx, edx, s0)
}  // namespace pvzre

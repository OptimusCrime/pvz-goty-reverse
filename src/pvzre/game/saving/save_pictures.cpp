// Saved levels: a picture's number in the program's list, by a search tree that is made when it is first needed (re/saved_level.md).
#include "layout.h"
#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/saving/save_shared.h"

namespace pvzre {
struct PictureNumberNode { PictureNumberNode* left; PictureNumberNode* parent; PictureNumberNode* right; void* picture; std::intptr_t number; bool black, end; };
static_assert(In32Bits(sizeof(PictureNumberNode) == 0x18) && containers::kSameNodes<PictureNumberNode, containers::IntMap>);
struct PicturePlace { void* tree; PictureNumberNode* node; };  // a place in the tree, as the original's library hands it on
struct PictureTree { void* own; int unused[5]; PictureNumberNode* head; int size; };
inline PictureTree& g_pictureNumbers = GameVariable<PictureTree>(0x7E3EF4);
inline std::uint8_t& g_pictureNumbersMade = GameVariable<std::uint8_t>(0x7E4F58);
inline bool& g_picturesChanged = GameVariable<bool>(0x731C84);  // other pictures are loaded: the numbers are found anew
constexpr int kPictures = 0x36F;                                      // also the number of no picture

inline void PictureMap_Construct() { containers::PictureNumbers_Construct(); }
inline void PictureTree_EraseSubtree(PictureNumberNode* node) { containers::GameNumberMap_FreeBelow(reinterpret_cast<containers::NumberMap::Node*>(node)); }
inline std::intptr_t* PictureMap_ValueOf(void** picture) { return Same<std::intptr_t*>(containers::PictureNumbers_FindOrAdd, picture); }
inline void PictureMap_Find(PicturePlace* result, void** picture) { return Same<void>(containers::PictureNumbers_Find, result, picture); }
inline void PictureMap_EraseRange(PicturePlace* result, void* tree, PictureNumberNode* from, void* sameTree, PictureNumberNode* to) { pvzre::containers::PictureNumbers_EraseRange(reinterpret_cast<containers::IntMap::Place*>(result), containers::PlaceAt<containers::IntMap::Place>(tree, from), containers::PlaceAt<containers::IntMap::Place>(sameTree, to)); }

void SyncPictureMap_Clear() {
    PictureNumberNode* const head = g_pictureNumbers.head;
    PictureTree_EraseSubtree(head->parent);
    head->parent = head->left = head->right = head;
    g_pictureNumbers.size = 0;
}
REPLACE_VOID(0x48E3A0, 0, SyncPictureMap_Clear, eax)

void EndPictureNumbers() {
    SyncPictureMap_Clear();
    Library_Delete(g_pictureNumbers.head);
    g_pictureNumbers.head = nullptr;
    Library_Delete(g_pictureNumbers.own);
}

int SyncPicture_NumberOf(void* picture) {
    if (!(g_pictureNumbersMade & 1)) {
        g_pictureNumbersMade |= 1;
        PictureMap_Construct();
        Library_AtEnd(PLACE_OF(0x6D49B0, EndPictureNumbers));
    }
    if (g_picturesChanged) {
        g_picturesChanged = false;
        SyncPictureMap_Clear();
        for (int number = 0; number < kPictures; ++number) *PictureMap_ValueOf(g_picturesByNumber[number]) = number;  // of equal ones the last counts
    }
    PicturePlace place;
    PictureMap_Find(&place, &picture);
    return place.node == g_pictureNumbers.head ? kPictures : static_cast<int>(place.node->number);
}
REPLACE(0x48E100, 0, SyncPicture_NumberOf, s0)

void SyncPicture(void** picture, SavedFile* file) {
    if (!file->reading) return Buffer_WriteLong(file, *picture ? SyncPicture_NumberOf(*picture) : kPictures);
    if (static_cast<std::uint32_t>((file->bits - file->readAt + 7) / 8) < sizeof(int)) file->failed = true;
    const int number = file->failed ? 0 : Buffer_ReadLong(file);
    *picture = number == kPictures ? nullptr : *g_picturesByNumber[number];
}
REPLACE_VOID(0x48FC30, 0, SyncPicture, edi, esi)

// The first whose picture is not smaller.
PicturePlace* SyncPictureMap_LowerBound(PicturePlace* result, void** picture) {
    PictureNumberNode* found = g_pictureNumbers.head;
    const auto wanted = reinterpret_cast<std::intptr_t>(*picture);
    for (PictureNumberNode* node = found->parent; !node->end;) {
        if (reinterpret_cast<std::intptr_t>(node->picture) < wanted) node = node->right;
        else {
            found = node;
            node = node->left;
        }
    }
    result->node = found;
    result->tree = g_pictureNumbers.own;
    return result;
}
REPLACE(0x48E7D0, 4, SyncPictureMap_LowerBound, eax, s0)

void SyncPictureMap_Free() {
    PicturePlace after;
    PictureNumberNode* const head = g_pictureNumbers.head;
    PictureMap_EraseRange(&after, g_pictureNumbers.own, head->left, g_pictureNumbers.own, head);
    Library_Delete(g_pictureNumbers.head);
    g_pictureNumbers.head = nullptr;
    g_pictureNumbers.size = 0;
}
REPLACE_VOID(0x48E810, 0, SyncPictureMap_Free, eax)

void SyncPictureMap_FreeProxy() { Library_Delete(g_pictureNumbers.own); }
REPLACE_VOID(0x48E490, 0, SyncPictureMap_FreeProxy, eax)

namespace {
// The child takes the node's place under its parent.
void TakePlace(PictureNumberNode* node, PictureNumberNode* child, PictureNumberNode* PictureNumberNode::*here, PictureNumberNode* PictureNumberNode::*there) {
    child->parent = node->parent;
    if (g_pictureNumbers.head->parent == node) g_pictureNumbers.head->parent = child;
    else if (node->parent->*here == node) node->parent->*here = child;
    else node->parent->*there = child;
}
}  // namespace

void SyncPictureTree_RotateLeft(PictureNumberNode* node) {
    PictureNumberNode* const child = node->right;
    node->right = child->left;
    if (!child->left->end) child->left->parent = node;
    TakePlace(node, child, &PictureNumberNode::left, &PictureNumberNode::right);
    child->left = node;
    node->parent = child;
}
REPLACE_VOID(0x48F890, 0, SyncPictureTree_RotateLeft, ecx)

void SyncPictureTree_RotateRight(PictureNumberNode* node) {
    PictureNumberNode* const child = node->left;
    node->left = child->right;
    if (!child->right->end) child->right->parent = node;
    TakePlace(node, child, &PictureNumberNode::right, &PictureNumberNode::left);
    child->right = node;
    node->parent = child;
}
REPLACE_VOID(0x48F8E0, 0, SyncPictureTree_RotateRight, ecx)
}  // namespace pvzre

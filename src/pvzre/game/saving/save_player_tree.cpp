// The players in memory: a red and black tree sorted by name, as the original's library builds it (re/containers.md).
#include <utility>

#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/saving/save_players.h"

namespace pvzre {
inline void LogicError_Construct(void* error, const Text* words) { return Same<void>(static_cast<containers::LogicError* (*)(containers::LogicError*, const containers::String*)>(pvzre::containers::LogicError_Construct), error, words); }

namespace {
constexpr int kInsideRoom = 15;
void ClearText(Text* text) {
    if (text->capacity > kInsideRoom) Library_Delete(text->elsewhere);
    text->capacity = kInsideRoom;
    text->size = 0;
    text->inside[0] = 0;
}
PlayerPair* PairOf(PlayerNode* node) { return reinterpret_cast<PlayerPair*>(&node->name); }
bool IsBlack(const PlayerNode* node) { return node->colour == NodeColour::Black; }
PlayerNode* FirstBelow(PlayerNode* node) {
    while (!node->left->end) node = node->left;
    return node;
}
PlayerNode* LastBelow(PlayerNode* node) {
    while (!node->right->end) node = node->right;
    return node;
}
// Whatever pointed to the node from above points to the other now.
void PutInPlace(PlayerMap* map, PlayerNode* node, PlayerNode* other) {
    if (map->head->parent == node) map->head->parent = other;
    else if (node->parent->left == node) node->parent->left = other;
    else node->parent->right = other;
}

using Side = PlayerNode* PlayerNode::*;
void Rotate(PlayerMap* map, PlayerNode* node, Side side) {
    if (side == &PlayerNode::left) PlayerTree_RotateLeft(node, map);
    else PlayerTree_RotateRight(node, map);
}
// A black node went from this place: the balance is made good on the way up. The end mark's own parent is not kept, so it is handed over.
void Rebalance(PlayerMap* map, PlayerNode* node, PlayerNode* parent) {
    for (; node != map->head->parent && IsBlack(node); node = parent, parent = parent->parent) {
        const Side near_ = node == parent->left ? &PlayerNode::left : &PlayerNode::right;
        const Side far_ = near_ == &PlayerNode::left ? &PlayerNode::right : &PlayerNode::left;
        PlayerNode* other = parent->*far_;
        if (other->colour == NodeColour::Red) {
            other->colour = NodeColour::Black;
            parent->colour = NodeColour::Red;
            Rotate(map, parent, near_);
            other = parent->*far_;
        }
        if (other->end) continue;
        if (IsBlack(other->*near_) && IsBlack(other->*far_)) {
            other->colour = NodeColour::Red;
            continue;
        }
        if (IsBlack(other->*far_)) {
            (other->*near_)->colour = NodeColour::Black;
            other->colour = NodeColour::Red;
            Rotate(map, other, far_);
            other = parent->*far_;
        }
        other->colour = parent->colour;
        parent->colour = NodeColour::Black;
        (other->*far_)->colour = NodeColour::Black;
        Rotate(map, parent, near_);
        break;
    }
    node->colour = NodeColour::Black;
}
}  // namespace

void PlayerEntry_Free(PlayerPair* pair) {
    ClearText(&pair->playersName);
    ClearText(&pair->name);
}
REPLACE_VOID(0x472CD0, 0, PlayerEntry_Free, esi)

void PlayerTree_EraseSubtree(PlayerMap* map, PlayerNode* node) {
    while (!node->end) {
        PlayerTree_EraseSubtree(map, node->right);
        PlayerNode* const next = node->left;
        PlayerEntry_Free(PairOf(node));
        Library_Delete(node);
        node = next;
    }
}
REPLACE_VOID(0x473F70, 4, PlayerTree_EraseSubtree, ecx, s0)

void PlayerTree_RotateLeft(PlayerNode* node, PlayerMap* map) {
    PlayerNode* const child = node->right;
    node->right = child->left;
    if (!child->left->end) child->left->parent = node;
    child->parent = node->parent;
    PutInPlace(map, node, child);
    child->left = node;
    node->parent = child;
}
REPLACE_VOID(0x4741B0, 4, PlayerTree_RotateLeft, ecx, s0)

// More than can be counted: thrown as if there were no memory left.
void* PlayerTree_Allocate(std::uint32_t count) {
    if (0xFFFFFFFF / count < sizeof(PlayerNode)) {
        const auto kKind = GameAddress(0x70C444);
        const char* const noWords = nullptr;
        LibraryError error;
        Library_ErrorConstructWithWords(&error, &noWords);
        error.table = GameAddress(0x6D6770);
        Library_Throw(&error, kKind);
    }
    return Library_New(count * sizeof(PlayerNode));
}
REPLACE(0x474670, 0, PlayerTree_Allocate, ecx)

PlayerNode* PlayerTree_NewHead() {
    PlayerNode* const head = static_cast<PlayerNode*>(PlayerTree_Allocate(1));
    head->left = head->parent = head->right = nullptr;
    head->colour = NodeColour::Black;
    head->end = false;
    return head;
}
REPLACE(0x474540, 0, PlayerTree_NewHead, eax)

void PlayerMap_Free(PlayerMap* map) {
    PlayerPlace after;
    PlayerMap_EraseRange(map, &after, map->own, map->head->left, map->own, map->head);
    Library_Delete(map->head);
    map->head = nullptr;
    map->size = 0;
}
REPLACE_VOID(0x4742A0, 0, PlayerMap_Free, esi)

void PlayerMap_Delete(PlayerMap* map) {
    PlayerMap_Free(map);
    Library_Delete(map->own);
}
REPLACE_VOID(0x471C90, 4, PlayerMap_Delete, s0)

PlayerPlace* PlayerList_Find(PlayerMap* map, PlayerPlace* result, const Text* name) {
    PlayerNode* const node = PlayerMap_LowerBound(map, name);
    const bool found = node != map->head && !String_LessNoCase(name, &node->name);
    *result = {map->own, found ? node : map->head};
    return result;
}
REPLACE(0x473970, 8, PlayerList_Find, esi, s0, s1)

namespace {
// The library's own complaint about a place behind the end; no caller gives one.
void ThrowWrongPlace() {
    const auto kKind = GameAddress(0x70C510);
    constexpr int kWordsLength = 27;
    MadeText words;
    words.capacity = kInsideRoom;
    words.size = 0;
    words.inside[0] = 0;
    String_AssignLetters(&words, GameText(0x6EE514), kWordsLength);
    struct { void* table; int rest[2]; Text words; } error;
    LogicError_Construct(&error, &words);
    error.table = GameAddress(0x6D6794);
    Library_Throw(&error, kKind);
}
}  // namespace

// Takes one out and frees it; the result is the place after it.
PlayerPlace* PlayerList_EraseNode(PlayerMap* map, PlayerPlace* after, void* own, PlayerNode* node) {
    if (node->end) ThrowWrongPlace();
    PlayerPlace next{own, node};
    PlayerMap_Next(&next);
    PlayerNode* moves;       // goes up into the empty place
    PlayerNode* itsParent;
    if (node->left->end || node->right->end) {
        moves = node->left->end ? node->right : node->left;
        itsParent = node->parent;
        if (!moves->end) moves->parent = itsParent;
        PutInPlace(map, node, moves);
        if (map->head->left == node) map->head->left = moves->end ? itsParent : FirstBelow(moves);
        if (map->head->right == node) map->head->right = moves->end ? itsParent : LastBelow(moves);
    } else {  // the next one takes its place
        PlayerNode* const heir = next.node;
        moves = heir->right;
        node->left->parent = heir;
        heir->left = node->left;
        if (heir == node->right) {
            itsParent = heir;
        } else {
            itsParent = heir->parent;
            if (!moves->end) moves->parent = itsParent;
            itsParent->left = moves;
            heir->right = node->right;
            node->right->parent = heir;
        }
        PutInPlace(map, node, heir);
        heir->parent = node->parent;
        std::swap(heir->colour, node->colour);
    }
    if (IsBlack(node)) Rebalance(map, moves, itsParent);
    PlayerEntry_Free(PairOf(node));
    Library_Delete(node);
    if (map->size > 0) --map->size;
    *after = {map->own, next.node};
    return after;
}
REPLACE(0x4735E0, 16, PlayerList_EraseNode, s0, s1, s2, s3)
}  // namespace pvzre

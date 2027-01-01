#pragma once
// The library's ordered maps from a text to something else: how they lie in memory, how they are searched and gone through.
#include "layout.h"
#include "framework/misc/text_shared.h"

namespace pvzre::misc {
inline bool Less(const Text& a, const Text& b) { return String_Compare(&a, 0, Length(a), Letters(b), Length(b)) < 0; }

inline bool Less(int a, int b) { return a < b; }

// The node behind this one in the order of the keys.
template <class AnyNode> AnyNode* NodeBehind(AnyNode* at) {
    if (!at->right->isEnd) {
        for (at = at->right; !at->left->isEnd;) at = at->left;
        return at;
    }
    AnyNode* up = at->above;
    while (!up->isEnd && at == up->right) { at = up; up = up->above; }
    return up;
}
template <class Value, class Key = Text> struct Node {
    Node *left, *above, *right;  // of the ring node: first, root, last
    alignas(alignof(Value)) Key key;
    Value value;
    alignas(4) bool black; bool isEnd;
    Node* Next() { return NodeBehind(this); }
};
template <class Value, class Key = Text> struct Map {
    void* owner; int unused[5];
    Node<Value, Key>* end;
    std::uint32_t count;
    Node<Value, Key>* First() const { return end->left; }
    Node<Value, Key>* Find(const Key& key) const {
        Node<Value, Key>* best = end;
        for (Node<Value, Key>* at = end->above; !at->isEnd;) {
            if (Less(at->key, key)) at = at->right;
            else { best = at; at = at->left; }
        }
        return best != end && !Less(key, best->key) ? best : nullptr;
    }
};
using TextNode = Node<Text>;
using TextMap = Map<Text>;
static_assert(In32Bits(sizeof(TextMap) == 0x20 && offsetof(TextNode, value) == 0x28 && offsetof(TextNode, isEnd) == 0x45));
}  // namespace pvzre::misc

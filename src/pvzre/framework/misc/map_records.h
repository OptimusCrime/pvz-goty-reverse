#pragma once
// The library's ordered maps: how they lie in memory, how they are searched and gone through.
#include "framework/basic_records.h"

namespace pvzre::misc {
inline bool Less(const Text& a, const Text& b);  // text_maps.h
inline bool Less(std::intptr_t a, std::intptr_t b) { return a < b; }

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
struct AnyMap { void* owner; int unused[5]; void* end; std::uint32_t count; };  // a map or set whose nodes only its own functions know
template <class Value, class Key = Text> struct Node {
    Node *left, *above, *right;  // of the ring node: first, root, last
    alignas(Value) alignas(Key) Key key;
    Value value;
    alignas(void*) bool black; bool isEnd;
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
}  // namespace pvzre::misc

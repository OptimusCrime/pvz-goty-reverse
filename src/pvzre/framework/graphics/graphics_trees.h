#pragma once
// Sorted trees of the original's, for maps and sets (re/framework_containers.md).
#include "framework/containers/container_functions.h"
#include "replace.h"

namespace pvzre::graphics {
// A sorted tree of the original's. The head stands for the end; its sides are the first, the top and the last node.
template <class Key, class Value> struct TreeNode {
    TreeNode* left; TreeNode* parent; TreeNode* right;
    Key key; Value value;
    bool black, isHead;
};
template <class Key> struct TreeNode<Key, void> {  // of a set
    TreeNode* left; TreeNode* parent; TreeNode* right;
    Key key;
    bool black, isHead;
};
template <class Key, class Value> struct Tree {
    using Node = TreeNode<Key, Value>;
    void* owner; int unused[5]; Node* head; int count;

    Node* First() const { return head->left; }
    static Node* Next(Node* node) {
        if (!node->right->isHead) {
            for (node = node->right; !node->left->isHead;) node = node->left;
            return node;
        }
        Node* above = node->parent;
        for (; !above->isHead && node == above->right; above = above->parent) node = above;
        return above;
    }
    Node* Find(Key key) const {  // or nothing
        Node* found = nullptr;
        for (Node* node = head->parent; !node->isHead;) {
            if (node->key < key) node = node->right;
            else {
                found = node;
                node = node->left;
            }
        }
        return found && !(key < found->key) ? found : nullptr;
    }
    // The way of range-for.
    struct Place {
        Node* node;
        Node& operator*() const { return *node; }
        Place& operator++() { node = Next(node); return *this; }
        bool operator!=(const Place& other) const { return node != other.node; }
    };
    Place begin() const { return {First()}; }
    Place end() const { return {head}; }
};
template <class Node> struct TreePlace { void* owner; Node* node; };
template <class Node> struct TreeAdded { TreePlace<Node> place; bool isNew; };

inline constexpr char kEmpty = 0;  // stands for an object without fields: the library's for sorting and for memory

inline void Free_Block(void* block) { return Same<void>(containers::Block_Free, block); }
// The tree's nodes are given back by its own function, then what tells places in it who owns them.
template <class Map> void FreeMap(Map* map, void (*destruct)(Map*)) {
    destruct(map);
    Free_Block(map->owner);
}
}  // namespace pvzre::graphics

#pragma once
// The original's sets and maps (std::set and std::map of its library): red and black trees whose head node stands for "behind the last". The head knows
// the root, the first and the last record; every leaf points back to it.
#include "framework/library.h"
#include "game_errors.h"
#include "game_vector.h"
#include <memory>

namespace pvzre::containers {
template <class Key, class Mapped> struct Pair {
    Key key; Mapped value;
    Pair(const Key& theKey, const Mapped& theValue) : key(theKey), value(theValue) {}
    Pair(const Pair& other) : key(other.key), value(other.value) {}  // one after the other: what lies between them stays as it was
};
// What a record of a set or a map is sorted by.
template <class Value> const Value& KeyOf(const Value& value) { return value; }
template <class Key, class Mapped> const Key& KeyOf(const Pair<Key, Mapped>& pair) { return pair.key; }

template <class Value> struct TreeNode {
    TreeNode *left, *parent, *right;
    Value value;
    bool isBlack, isHead;
};
template <class Value> TreeNode<Value>* FirstBelow(TreeNode<Value>* node) {
    while (!node->left->isHead) node = node->left;
    return node;
}
template <class Value> TreeNode<Value>* LastBelow(TreeNode<Value>* node) {
    while (!node->right->isHead) node = node->right;
    return node;
}
constexpr const char* kTooManyRecords = "map/set<T> too long";
constexpr const char* kNoSuchRecord = "invalid map/set<T> iterator";

template <class TheValue, class Less> class Tree : public Proxied<Tree<TheValue, Less>> {
public:
    using Value = TheValue;
    using Node = TreeNode<Value>;
    using Key = std::remove_cvref_t<decltype(KeyOf(std::declval<const Value&>()))>;
    static constexpr Size kMost = kEnd / sizeof(Value);

    struct Place {
        Tree** proxy; Node* at;

        bool IsOf(const Place& other) const { return proxy && proxy == other.proxy; }
        bool IsAt(const Place& other) const { CheckPlace(IsOf(other)); return at == other.at; }
        Value* Get() const {
            CheckPlace(proxy != nullptr);
            CheckPlace(at != (*proxy)->head);
            return &at->value;
        }
        Place* Next() {
            CheckPlace(proxy != nullptr);
            CheckPlace(!at->isHead);
            if (!at->right->isHead) at = FirstBelow(at->right);
            else {
                Node* above = at->parent;
                for (; !above->isHead && at == above->right; above = above->parent) at = above;
                at = above;
            }
            return this;
        }
        Place* Previous() {
            CheckPlace(proxy != nullptr);
            if (at->isHead) {
                at = at->right;
                CheckPlace(!at->isHead);
            } else if (!at->left->isHead) at = LastBelow(at->left);
            else {
                Node* above = at->parent;
                for (; !above->isHead && at == above->left; above = above->parent) at = above;
                at = above;
            }
            return this;
        }
    };
    struct Added { Place place; bool isNew; };
    struct Bounds { Place first, behind; };

    int unused[5];                       // never written
    Node* head;
    Size count;

    Node*& Root() const { return head->parent; }
    Node*& First() const { return head->left; }
    Node*& Last() const { return head->right; }
    Place PlaceOf(Node* node) const { CheckPlace(this != nullptr); return {this->proxy, node}; }
    Place Begin() const { return PlaceOf(First()); }
    Place End() const { return PlaceOf(head); }

    void Construct() { this->MakeProxy(); MakeHead(); }
    void ConstructCopy(const Tree& other) { this->MakeProxy(); MakeHead(); CopyAll(other); }
    void MakeHead() {
        head = NewHead(); head->isHead = true;
        Root() = First() = Last() = head;
        count = 0;
    }
    static Node* NewHead() {
        Node* node = Allocate<Node>(1);
        node->left = node->parent = node->right = nullptr;
        node->isBlack = true; node->isHead = false;
        return node;
    }
    static Node* NewNode(Node* left, Node* parent, Node* right, const Value& value, bool isBlack) {
        Node* node = Allocate<Node>(1);
        node->left = left; node->parent = parent; node->right = right;
        new (&node->value) Value(value);
        node->isBlack = isBlack; node->isHead = false;
        return node;
    }
    static void FreeNode(Node* node) { node->value.~Value(); Library_Delete(node); }
    static void FreeBelow(Node* node) {
        while (!node->isHead) {
            Node* left = node->left;
            FreeBelow(node->right);
            FreeNode(node);
            node = left;
        }
    }
    void Clear() {
        FreeBelow(Root());
        Root() = First() = Last() = head;
        count = 0;
    }
    void FreeAll() {
        Place start; EraseRange(&start, Begin(), End());
        Library_Delete(head);
        head = nullptr; count = 0;
    }
    void Destruct() { FreeAll(); this->FreeProxy(); }

    void CopyAll(const Tree& other) {
        Root() = CopyBelow(other.Root(), head); count = other.count;
        if (Root()->isHead) First() = Last() = head;
        else { First() = FirstBelow(Root()); Last() = LastBelow(Root()); }
    }
    Node* CopyBelow(const Node* other, Node* parent) {
        if (other->isHead) return head;
        Node* node = NewNode(head, parent, head, other->value, other->isBlack);
        node->left = CopyBelow(other->left, node);
        node->right = CopyBelow(other->right, node);
        return node;
    }
    Tree& Assign(const Tree& other) {
        if (this == &other) return *this;
        Place start; EraseRange(&start, Begin(), End());
        CopyAll(other);
        return *this;
    }

    // The first record that is not below the key, and the first that is above it.
    Node* LowerBound(const Key& key) const {
        Node* found = head;
        for (Node* node = Root(); !node->isHead;)
            if (Less()(KeyOf(node->value), key)) node = node->right;
            else { found = node; node = node->left; }
        return found;
    }
    Node* UpperBound(const Key& key) const {
        Node* found = head;
        for (Node* node = Root(); !node->isHead;)
            if (Less()(key, KeyOf(node->value))) { found = node; node = node->left; }
            else node = node->right;
        return found;
    }
    Bounds BoundsOf(const Key& key) const { return {PlaceOf(LowerBound(key)), PlaceOf(UpperBound(key))}; }
    bool Has(const Place& lower, const Key& key) const { return !lower.IsAt(End()) && !Less()(key, KeyOf(lower.at->value)); }
    Place* Find(Place* result, const Key& key) const {
        const Place lower = PlaceOf(LowerBound(key));
        *result = Has(lower, key) ? lower : End();
        return result;
    }

    // Puts a record in, if there is none with this key.
    Added* Add(Added* result, const Value& value) {
        const Spot spot = SpotFor(value);
        Place place = PlaceOf(spot.where);
        if (spot.isLeft) {
            if (place.IsAt(Begin())) return AddAt(result, spot, value);
            place.Previous();
        }
        if (Less()(KeyOf(place.at->value), KeyOf(value))) return AddAt(result, spot, value);
        result->place = place; result->isNew = false;
        return result;
    }
    // Where a key may be there more than once.
    Added* AddAlways(Added* result, const Value& value) { return AddAt(result, SpotFor(value), value); }
    // The same with a guess where it belongs.
    Place* AddNear(Place* result, Place guess, const Value& value) {
        const Key& key = KeyOf(value);
        if (count == 0) return Insert(result, true, head, value);
        if (guess.IsAt(Begin())) {
            if (Less()(key, KeyOf(guess.at->value))) return Insert(result, true, guess.at, value);
        } else if (guess.IsAt(End())) {
            if (Less()(KeyOf(Last()->value), key)) return Insert(result, false, Last(), value);
        } else {
            if (Less()(key, KeyOf(guess.at->value))) {
                Place before = guess; before.Previous();
                if (Less()(KeyOf(before.at->value), key))
                    return before.at->right->isHead ? Insert(result, false, before.at, value) : Insert(result, true, guess.at, value);
            }
            if (Less()(KeyOf(guess.at->value), key)) {
                Place after = guess; after.Next();
                if (End().IsAt(after) || Less()(key, KeyOf(after.at->value)))
                    return guess.at->right->isHead ? Insert(result, false, guess.at, value) : Insert(result, true, after.at, value);
            }
        }
        Added added; *result = Add(&added, value)->place;
        return result;
    }
    // The value kept under a key; without one an empty value is put in first.
    void* FindOrAdd(const Key& key) {
        Place place = PlaceOf(LowerBound(key));
        if (!Has(place, key)) AddNear(&place, place, Value(key, {}));
        return &place.Get()->value;
    }
    int EraseKey(const Key& key) {
        const Bounds bounds = BoundsOf(key);
        int erased = 0;
        for (Place place = bounds.first; !place.IsAt(bounds.behind); place.Next()) ++erased;
        Place next; EraseRange(&next, bounds.first, bounds.behind);
        return erased;
    }
    // A new red node below this one, and the colours put right again.
    Place* Insert(Place* result, bool isLeft, Node* where, const Value& value) {
        if (count >= kMost - 1) ThrowTooLong(kTooManyRecords);
        Node* const added = NewNode(head, where, head, value, false);
        ++count;
        if (where == head) Root() = First() = Last() = added;
        else if (isLeft) {
            where->left = added;
            if (where == First()) First() = added;
        } else {
            where->right = added;
            if (where == Last()) Last() = added;
        }
        for (Node* node = added; !node->parent->isBlack;) {
            const bool onLeft = node->parent == node->parent->parent->left;
            Node* beside = Child(node->parent->parent, !onLeft);
            if (!beside->isBlack) {
                node->parent->isBlack = beside->isBlack = true;
                node->parent->parent->isBlack = false;
                node = node->parent->parent;
                continue;
            }
            if (node == Child(node->parent, !onLeft)) { node = node->parent; Rotate(node, onLeft); }
            node->parent->isBlack = true; node->parent->parent->isBlack = false;
            Rotate(node->parent->parent, !onLeft);
        }
        Root()->isBlack = true;
        *result = PlaceOf(added);
        return result;
    }

    // Takes one out and gives the one behind it.
    Place* Erase(Place* result, Place place) {
        Node* const erased = place.at;
        if (erased->isHead) ThrowOutOfRange(kNoSuchRecord);
        place.Next();
        Node *moved, *parent;            // the node that takes the free place, and the one above it
        if (erased->left->isHead) moved = erased->right;
        else if (erased->right->isHead) moved = erased->left;
        else moved = place.at->right;
        if (erased->left->isHead || erased->right->isHead) {
            parent = erased->parent;
            if (!moved->isHead) moved->parent = parent;
            PutInPlace(erased, moved);
            if (First() == erased) First() = moved->isHead ? parent : FirstBelow(moved);
            if (Last() == erased) Last() = moved->isHead ? parent : LastBelow(moved);
        } else {                         // the next one goes there with the colour of this one
            Node* const next = place.at;
            erased->left->parent = next; next->left = erased->left;
            if (next == erased->right) parent = next;
            else {
                parent = next->parent;
                if (!moved->isHead) moved->parent = parent;
                parent->left = moved;
                next->right = erased->right; erased->right->parent = next;
            }
            PutInPlace(erased, next);
            next->parent = erased->parent;
            std::swap(next->isBlack, erased->isBlack);
        }
        if (erased->isBlack) MakeUpForBlack(moved, parent);
        FreeNode(erased);
        if (count > 0) --count;
        *result = PlaceOf(place.at);
        return result;
    }
    Place* EraseRange(Place* result, Place first, Place behind) {
        if (first.IsAt(Begin()) && behind.IsAt(End())) { Clear(); *result = Begin(); return result; }
        while (!first.IsAt(behind)) { const Place erased = first; first.Next(); Place next; Erase(&next, erased); }
        *result = PlaceOf(first.at);
        return result;
    }

    void Rotate(Node* node, bool toLeft) {
        Node* const above = Child(node, !toLeft);
        Child(node, !toLeft) = Child(above, toLeft);
        if (!Child(above, toLeft)->isHead) Child(above, toLeft)->parent = node;
        above->parent = node->parent;
        PutInPlace(node, above);
        Child(above, toLeft) = node; node->parent = above;
    }

private:
    static Node*& Child(Node* node, bool left) { return left ? node->left : node->right; }
    static void ThrowOutOfRange(const char* text) { ThrowError(text, kOutOfRangeTable, kOutOfRangeKind); }
    struct Spot { Node* where; bool isLeft; };
    Spot SpotFor(const Value& value) const {
        Spot spot = {head, true};
        for (Node* node = Root(); !node->isHead; node = spot.isLeft ? node->left : node->right) spot = {node, Less()(KeyOf(value), KeyOf(node->value))};
        return spot;
    }
    Added* AddAt(Added* result, const Spot& spot, const Value& value) {
        Place place; Insert(&place, spot.isLeft, spot.where, value);
        result->place = place; result->isNew = true;
        return result;
    }
    // Whoever led to the old node leads to the new one.
    void PutInPlace(Node* old, Node* node) {
        if (Root() == old) Root() = node;
        else Child(old->parent, old->parent->left == old) = node;
    }
    // One black node less on the way down to this one: the others are painted and turned until all ways are as long again.
    void MakeUpForBlack(Node* node, Node* parent) {
        for (; node != Root() && node->isBlack; parent = node->parent) {
            const bool onLeft = node == parent->left;
            Node* beside = Child(parent, !onLeft);
            if (!beside->isBlack) {
                beside->isBlack = true; parent->isBlack = false;
                Rotate(parent, onLeft);
                beside = Child(parent, !onLeft);
            }
            if (!beside->isHead) {
                if (!beside->left->isBlack || !beside->right->isBlack) {
                    if (Child(beside, !onLeft)->isBlack) {
                        Child(beside, onLeft)->isBlack = true; beside->isBlack = false;
                        Rotate(beside, !onLeft);
                        beside = Child(parent, !onLeft);
                    }
                    beside->isBlack = parent->isBlack; parent->isBlack = true;
                    Child(beside, !onLeft)->isBlack = true;
                    Rotate(parent, onLeft);
                    break;
                }
                beside->isBlack = false;
            }
            node = parent;
        }
        node->isBlack = true;
    }
};
}  // namespace pvzre::containers

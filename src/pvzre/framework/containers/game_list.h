#pragma once
// The original's lists (std::list of its library): records linked in a ring around a head node, which stands for "behind the last" and holds no value.
#include "framework/library.h"
#include "game_errors.h"
#include "game_vector.h"

namespace pvzre::containers {
template <class Value> struct ListNode {
    ListNode *next, *previous;
    Value value;
};
inline constexpr const char* kListTooLong = "list<T> too long";

template <class TheValue> class List : public Proxied<List<TheValue>> {
public:
    using Value = TheValue;
    using Node = ListNode<Value>;
    static constexpr Size kMost = kEnd / sizeof(Value);

    struct Place {
        List** proxy; Node* at;

        bool IsOf(const Place& other) const { return proxy && proxy == other.proxy; }
        bool IsAt(const Place& other) const { CheckPlace(IsOf(other)); return at == other.at; }
        void CheckRecord() const { CheckPlace(proxy != nullptr); CheckPlace(at != (*proxy)->head); }
        Value* Get() const { CheckRecord(); return &at->value; }
        Place* Next() { CheckRecord(); at = at->next; return this; }
        Place* Previous() {
            CheckPlace(proxy != nullptr);
            at = at->previous;
            CheckPlace(at != (*proxy)->head);
            return this;
        }
    };

    int unused[4];                       // never written
    Node* head;
    Size count;

    Place PlaceOf(Node* node) const { CheckPlace(this != nullptr); return {this->proxy, node}; }
    Place Begin() const { return PlaceOf(head->next); }
    Place End() const { return PlaceOf(head); }
    Value* Last() const { Place place = End(); return place.Previous()->Get(); }

    void Construct() { this->MakeProxy(); head = NewHead(); count = 0; }
    void ConstructCopy(const List& other) {
        Construct();
        InsertRange(Begin().at, other.Begin(), other.End());
    }
    static Node* NewHead() {
        Node* node = Allocate<Node>(1);
        node->next = node->previous = node;
        return node;
    }
    static Node* NewNode(Node* next, Node* previous, const Value& value) {
        Node* node = Allocate<Node>(1);
        node->next = next; node->previous = previous;
        new (&node->value) Value(value);
        return node;
    }
    void CountUp(Size more) {
        if (kMost - count < more) ThrowTooLong(kListTooLong);
        count += more;
    }
    void Insert(Node* before, const Value& value) {
        Node* node = NewNode(before, before->previous, value);
        CountUp(1);
        before->previous = node; node->previous->next = node;
    }
    void AddLast(const Value& value) { Insert(head, value); }
    void InsertRange(Node* before, Place first, Place behind) {
        for (; !first.IsAt(behind); first.Next()) Insert(before, *first.Get());
    }

    Place* Erase(Place* result, Place place) {
        Node* const erased = place.at;
        place.Next();
        if (erased != head) {
            erased->previous->next = erased->next; erased->next->previous = erased->previous;
            FreeNode(erased);
            --count;
        }
        *result = PlaceOf(place.at);
        return result;
    }
    void RemoveFirst() { Place next; Erase(&next, Begin()); }
    void RemoveLast() { Place last = End(), next; last.Previous(); Erase(&next, last); }
    void Clear() {
        Node* node = head->next;
        head->next = head->previous = head; count = 0;
        while (node != head) {
            Node* next = node->next;
            FreeNode(node);
            node = next;
        }
    }
    void FreeAll() { Clear(); Library_Delete(head); head = nullptr; }
    void Destruct() { FreeAll(); this->FreeProxy(); }
    void Assign(const List& other) {
        if (this == &other) return;
        const Place first = other.Begin(), behind = other.End();
        Clear();
        InsertRange(head->next, first, behind);
    }

private:
    static void FreeNode(Node* node) { node->value.~Value(); Library_Delete(node); }
};
}  // namespace pvzre::containers

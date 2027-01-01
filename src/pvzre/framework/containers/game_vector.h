#pragma once
// The original's arrays (std::vector of its library, with the checks it was compiled with): a block that grows by half, and places that know their array.
#include <algorithm>

#include "framework/library.h"
#include "game_errors.h"
#include "game_ranges.h"

namespace pvzre::containers {
// The head of every container: a small block that leads back to it, for the places in it.
template <class Container> struct Proxied {
    Container** proxy;
    void MakeProxy() { proxy = Allocate<Container*>(1); *proxy = static_cast<Container*>(this); }
    void FreeProxy() { Library_Delete(proxy); }
};

inline constexpr const char* kVectorTooLong = "vector<T> too long";
template <class T> class Vector;
template <class T> struct VectorPlace {
    Vector<T>** proxy; T* at;

    VectorPlace* Construct(T* record, const Vector<T>* vector) {
        proxy = nullptr;
        CheckPlace(vector && vector->first <= record && record <= vector->behind);
        proxy = vector->proxy; at = record;
        return this;
    }
    bool IsOf(const VectorPlace& other) const { return proxy && proxy == other.proxy; }
    int Distance(const VectorPlace& from) const { CheckPlace(IsOf(from)); return static_cast<int>(at - from.at); }
    bool IsAt(const VectorPlace& other) const { CheckPlace(IsOf(other)); return at == other.at; }
    VectorPlace* Advance(int count) {
        CheckPlace(proxy != nullptr);
        T* to = at + count;
        CheckPlace(to <= (*proxy)->behind && to >= (*proxy)->first);
        at = to;
        return this;
    }
    T* Value() const {
        CheckPlace(proxy != nullptr);
        CheckPlace(at < (*proxy)->behind);
        return at;
    }
};

template <class T> class Vector : public Proxied<Vector<T>> {
public:
    using Place = VectorPlace<T>;
    static constexpr Size kMost = kEnd / sizeof(T);

    int unused[2];                       // never written
    T *first, *behind, *room;            // the records, the end of them, the end of the block

    Size Count() const { return static_cast<Size>(behind - first); }
    Size Room() const { return first ? static_cast<Size>(room - first) : 0; }
    Place Begin() const { Place place; place.Construct(first, this); return place; }
    Place End() const { Place place; place.Construct(behind, this); return place; }
    T* At(Size index) const { CheckPlace(index < Count()); return first + index; }

    void Construct() { this->MakeProxy(); Reserve(0); }
    void ConstructCopy(const Vector& other) {
        this->MakeProxy();
        if (Reserve(other.Count())) behind = CopyRangeNew(other.first, other.behind, first);
    }
    // A new block for an array without one. Says whether there is any.
    bool Reserve(Size count) {
        first = behind = room = nullptr;
        if (count == 0) return false;
        if (count > kMost) TooLong();
        first = behind = Allocate<T>(count); room = first + count;
        return true;
    }
    void FreeBlock() {
        if (!first) return;
        DestroyRange(first, behind);
        Library_Delete(first);
    }
    void Free() { FreeBlock(); first = behind = room = nullptr; }
    void Destruct() { Free(); this->FreeProxy(); }

    void AddLast(const T& value) {
        if (Count() < Room()) behind = FillRangeNew(behind, 1, value);
        else { Place added; InsertOne(&added, End(), value); }
    }
    void RemoveLast() { if (Count() != 0) --behind; }
    Place* InsertOne(Place* result, Place before, const T& value) {
        const int index = Count() == 0 ? 0 : before.Distance(Begin());
        InsertMany(before.at, 1, value);
        Place added = Begin(); *result = *added.Advance(index);
        return result;
    }
    void InsertMany(T* at, Size count, const T& value) {
        if (count == 0) return;
        if (kMost - Count() < count) TooLong();
        if (Room() < Count() + count) {
            Block block(*this, count);
            T* added = MoveRangeNew(first, at, block.first);
            block.Take(*this, MoveRangeNew(at, behind, FillRangeNew(added, count, value)));
            return;
        }
        const T kept(value); T* const end = behind; const Size after = static_cast<Size>(end - at);
        if (after < count) {
            MoveRangeNew(at, end, at + count);
            FillRangeNew(end, count - after, kept);
            behind += count;
            FillRange(at, behind - count, kept);
        } else {
            behind = MoveRangeNew(end - count, end, end);
            CopyRangeBack(at, end - count, end);
            FillRange(at, at + count, kept);
        }
    }
    void InsertRange(T* at, const T* from, const T* to) {
        const Size count = static_cast<Size>(to - from);
        if (count == 0) return;
        if (kMost - Count() < count) TooLong();
        if (Room() < Count() + count) {
            Block block(*this, count);
            T* added = MoveRangeNew(first, at, block.first);
            block.Take(*this, MoveRangeNew(at, behind, CopyRangeNew(from, to, added)));
            return;
        }
        CopyRangeNew(from, to, behind);  // behind the others first, then the two parts change places
        std::reverse(at, behind); std::reverse(behind, behind + count); std::reverse(at, behind + count);
        behind += count;
    }
    Place* Erase(Place* result, T* from, T* to) {
        Place start, end; start.Construct(from, this); end.Construct(to, this);
        if (!start.IsAt(end)) Cut(CopyRange(end.at, behind, start.at));
        *result = start;
        return result;
    }
    Place* EraseOne(Place* result, T* at) {
        CopyRange(at + 1, behind, at);
        Cut(behind - 1);
        return result->Construct(at, this);
    }
    void Clear() { Place start; Erase(&start, Begin().at, End().at); }
    void Resize(Size count, const T& value) {
        if (Count() < count) InsertMany(End().at, count - Count(), value);
        else if (count < Count()) { Place start = Begin(), result; Erase(&result, start.Advance(count)->at, End().at); }
    }
    Vector& Assign(const Vector& other) {
        if (this == &other) return *this;
        if (other.Count() == 0) Clear();
        else if (other.Count() <= Count()) Cut(CopyRange(other.first, other.behind, first));
        else if (other.Count() <= Room()) {
            const T* middle = other.first + Count();
            CopyRange(other.first, middle, first);
            behind = CopyRangeNew(middle, other.behind, behind);
        } else {
            FreeBlock();
            if (Reserve(other.Count())) behind = CopyRangeNew(other.first, other.behind, first);
        }
        return *this;
    }
    static void TooLong() { ThrowTooLong(kVectorTooLong); }

private:
    // The larger block an array moves to: half as much again as now, or as much as is needed.
    struct Block {
        T* first; Size room;
        Block(const Vector& vector, Size added) {
            room = vector.Room(); room = kMost - room / 2 < room ? 0 : room + room / 2;
            if (room < vector.Count() + added) room = vector.Count() + added;
            first = Allocate<T>(room);
        }
        void Take(Vector& vector, T* behind) {
            vector.FreeBlock();
            vector.first = first; vector.behind = behind; vector.room = first + room;
        }
    };
    void Cut(T* end) { DestroyRange(end, behind); behind = end; }
};
// A place in a list, map or row from its two halves, as callers outside of containers/ hold them with types of their own.
template <class Place> Place PlaceAt(const void* owner, const void* at) {
    Place place;
    place.proxy = static_cast<decltype(place.proxy)>(const_cast<void*>(owner));
    place.at = static_cast<decltype(place.at)>(const_cast<void*>(at));
    return place;
}
}  // namespace pvzre::containers

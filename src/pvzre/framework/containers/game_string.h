#pragma once
// The original's strings (std::string and std::wstring of its library): up to 15 bytes lie inside the record, longer texts in a block of their own.
// What is written and in which order is the original's, also in the bytes behind the end of the text.
#include <utility>

#include "framework/library.h"
#include "game_memory.h"
#include "game/records.h"

namespace pvzre::containers {
template <class Letter> class BasicString {
public:
    static constexpr Size kInside = 16 / sizeof(Letter);             // letters that fit inside, the closing 0 included
    static constexpr Size kMost = kEnd / sizeof(Letter) - 1;

    int unused;                                                      // never written
    union { Letter inside[kInside]; Letter* elsewhere; };
    Size size, capacity;

    BasicString() { Restart(0); }
    BasicString(const BasicString& other) : BasicString() { Assign(other); }
    BasicString(const Letter* letters, Size count) : BasicString() { Assign(letters, count); }
    explicit BasicString(const Letter* letters) : BasicString(letters, Length(letters)) {}
    BasicString& operator=(const BasicString& other) { return Assign(other); }
    ~BasicString() { Tidy(true, 0); }

    static Size Length(const Letter* letters) {
        Size count = 0;
        while (letters[count]) ++count;
        return count;
    }
    static void CopyLetters(Letter* to, const Letter* from, Size count) { std::memcpy(to, from, count * sizeof(Letter)); }
    static void MoveLetters(Letter* to, const Letter* from, Size count) { std::memmove(to, from, count * sizeof(Letter)); }

    bool IsInside() const { return capacity < kInside; }
    Letter* Letters() { return IsInside() ? inside : elsewhere; }
    const Letter* Letters() const { return IsInside() ? inside : elsewhere; }
    // Does this address lie in the text itself?
    bool Holds(const Letter* letters) const { return letters && letters >= Letters() && letters < Letters() + size; }
    Letter* At(Size at) { CheckPlace(at <= size); return Letters() + at; }

    // The texts change places, with their blocks.
    void Swap(BasicString& other) {
        if (this == &other) return;
        std::swap(inside, other.inside); std::swap(size, other.size); std::swap(capacity, other.capacity);
    }

    void SetLength(Size length) { size = length; Letters()[length] = 0; }
    // Back to the room inside, with so many letters. isBuilt: it may have a block, which then goes.
    void Tidy(bool isBuilt, Size kept) {
        if (isBuilt && !IsInside()) {
            Letter* block = elsewhere;
            if (kept > 0) CopyLetters(inside, block, kept);
            Library_Delete(block);
        }
        Restart(kept);
    }
    // Makes room for so many letters and says whether there are any. mayShrink: a text that fits inside goes back there.
    bool MakeRoom(Size wanted, bool mayShrink = false) {
        if (wanted > kMost) Library_TextTooLong();
        if (capacity < wanted) Grow(wanted, size);
        else if (mayShrink && wanted < kInside) Tidy(true, wanted < size ? wanted : size);
        else if (wanted == 0) SetLength(0);
        return wanted > 0;
    }
    // A larger block: half as much again as now, if that is enough.
    void Grow(Size wanted, Size kept) {
        Size room = wanted | (kInside - 1);
        if (room > kMost) room = wanted;
        else if (room / 3 < capacity / 2 && capacity <= kMost - capacity / 2) room = capacity + capacity / 2;
        Letter* block = Allocate<Letter>(room + 1);
        if (kept > 0) CopyLetters(block, Letters(), kept);
        if (!IsInside()) Library_Delete(elsewhere);
        inside[0] = 0;
        elsewhere = block; capacity = room; size = kept;
        Letters()[kept] = 0;
    }
    // Room for as many as announced; the text stays.
    void Reserve(Size wanted) {
        if (size > wanted || capacity == wanted) return;
        const Size length = size;
        if (MakeRoom(wanted, true)) SetLength(length);
    }

    BasicString& Erase(Size at, Size count) {
        if (size < at) Library_TextPlaceWrong();
        count = Least(count, size - at);
        if (count > 0) { Letter* from = Letters() + at; MoveLetters(from, from + count, size - at - count); SetLength(size - count); }
        return *this;
    }

    BasicString& Assign(const BasicString& other, Size at = 0, Size count = kEnd) {
        if (other.size < at) Library_TextPlaceWrong();
        count = Least(count, other.size - at);
        if (this == &other) { Erase(at + count, kEnd); return Erase(0, at); }
        if (MakeRoom(count)) { CopyLetters(Letters(), other.Letters() + at, count); SetLength(count); }
        return *this;
    }
    BasicString& Assign(const Letter* letters, Size count) {
        if (Holds(letters)) return Assign(*this, static_cast<Size>(letters - Letters()), count);
        if (MakeRoom(count)) { CopyLetters(Letters(), letters, count); SetLength(count); }
        return *this;
    }
    BasicString& Assign(const Letter* letters) { return Assign(letters, Length(letters)); }
    BasicString& Assign(Size count, Letter letter) {  // the letter so many times
        if (count == kEnd) Library_TextTooLong();
        if (MakeRoom(count)) { Fill(0, count, letter); SetLength(count); }
        return *this;
    }

    BasicString& Append(const BasicString& other, Size at = 0, Size count = kEnd) {
        if (other.size < at) Library_TextPlaceWrong();
        count = Least(count, other.size - at);
        CheckLonger(count);
        if (const Size length = size + count; count > 0 && MakeRoom(length)) { CopyLetters(Letters() + size, other.Letters() + at, count); SetLength(length); }
        return *this;
    }
    BasicString& Append(const Letter* letters, Size count) {
        if (Holds(letters)) return Append(*this, static_cast<Size>(letters - Letters()), count);
        CheckLonger(count);
        if (const Size length = size + count; count > 0 && MakeRoom(length)) { CopyLetters(Letters() + size, letters, count); SetLength(length); }
        return *this;
    }
    BasicString& Append(const Letter* letters) { return Append(letters, Length(letters)); }
    BasicString& Append(Size count, Letter letter) {
        if (kEnd - size <= count) Library_TextTooLong();
        if (const Size length = size + count; count > 0 && MakeRoom(length)) { Fill(size, count, letter); SetLength(length); }
        return *this;
    }
    BasicString& Resize(Size length, Letter letter) { return length <= size ? Erase(length, kEnd) : Append(length - size, letter); }

    BasicString& Insert(Size at, Size count, Letter letter) {
        if (OpenGap(at, count)) { const Size length = size + count; Fill(at, count, letter); SetLength(length); }
        return *this;
    }
    BasicString& Insert(Size at, const BasicString& other, Size from, Size count) {
        if (size < at || other.size < from) Library_TextPlaceWrong();
        count = Least(count, other.size - from);
        if (OpenGap(at, count)) {
            const Size length = size + count;
            if (this == &other) MoveLetters(Letters() + at, Letters() + (at < from ? from + count : from), count);  // its own letters may have moved
            else CopyLetters(Letters() + at, other.Letters() + from, count);
            SetLength(length);
        }
        return *this;
    }
    BasicString& Insert(Size at, const Letter* letters, Size count) {
        if (Holds(letters)) return Insert(at, *this, static_cast<Size>(letters - Letters()), count);
        if (OpenGap(at, count)) { const Size length = size + count; CopyLetters(Letters() + at, letters, count); SetLength(length); }
        return *this;
    }

    // Puts a part of another text, or of itself, in place of a part of this one.
    BasicString& Replace(Size at, Size count, const BasicString& other, Size from, Size put) {
        if (size < at || other.size < from) Library_TextPlaceWrong();
        count = Least(count, size - at); put = Least(put, other.size - from);
        if (kEnd - put <= size - count) Library_TextTooLong();
        const Size behind = size - at - count, length = size - count + put;
        if (size < length) MakeRoom(length);
        Letter* text = Letters();
        const auto moveEnd = [&] { MoveLetters(text + at + put, text + at + count, behind); };
        if (this != &other) { moveEnd(); CopyLetters(text + at, other.Letters() + from, put); }
        else if (put <= count) { MoveLetters(text + at, text + from, put); moveEnd(); }
        else if (from <= at) { moveEnd(); MoveLetters(text + at, text + from, put); }
        else if (at + count <= from) { moveEnd(); MoveLetters(text + at, text + from - count + put, put); }
        else { MoveLetters(text + at, text + from, count); moveEnd(); MoveLetters(text + at + count, text + from + put, put - count); }
        SetLength(length);
        return *this;
    }

    // The same with letters that are not its own.
    BasicString& Replace(Size at, Size count, const Letter* letters, Size put) {
        if (size < at) Library_TextPlaceWrong();
        count = Least(count, size - at);
        if (kEnd - put <= size - count) Library_TextTooLong();
        const Size behind = size - at - count, length = size - count + put;
        if (put < count) MoveLetters(Letters() + at + put, Letters() + at + count, behind);
        if ((put > 0 || count > 0) && MakeRoom(length)) {
            if (put > count) MoveLetters(Letters() + at + put, Letters() + at + count, behind);
            CopyLetters(Letters() + at, letters, put);
            SetLength(length);
        }
        return *this;
    }

    void Fill(Size at, Size count, Letter letter) {
        for (Letter* to = Letters() + at; count > 0; --count) *to++ = letter;
    }
    // Below, the same or above: -1, 0, 1. Of this text only the part from at on, at most count letters.
    int Compare(Size at, Size count, const Letter* letters, Size length) const {
        if (size < at) Library_TextPlaceWrong();
        count = Least(count, size - at);
        if (const int order = CompareLetters(Letters() + at, letters, Least(count, length))) return order;
        return count < length ? -1 : count != length;
    }
    int Compare(const BasicString& other) const { return Compare(0, size, other.Letters(), other.size); }
    int Compare(const Letter* letters) const { return Compare(0, size, letters, Length(letters)); }

    Size IndexOf(const Letter* letters, Size from, Size count) const {
        if (count == 0 && from <= size) return from;
        if (from < size && count <= size - from)
            for (Size at = from; at <= size - count; ++at)
                if (CompareLetters(Letters() + at, letters, count) == 0) return at;
        return kEnd;
    }
    Size LastIndexOf(const Letter* letters, Size from, Size count) const {
        if (count == 0) return Least(from, size);
        if (count <= size)
            for (Size at = Least(from, size - count) + 1; at > 0; --at)
                if (CompareLetters(Letters() + at - 1, letters, count) == 0) return at - 1;
        return kEnd;
    }
    // First letter that is one of these, or (wanted false) none of them.
    Size FindOneOf(const Letter* letters, Size from, Size count, bool wanted) const {
        for (Size at = from; at < size; ++at) {
            bool isOne = false;
            for (Size i = 0; i < count; ++i) isOne |= letters[i] == Letters()[at];
            if (isOne == wanted) return at;
        }
        return kEnd;
    }

    static int CompareLetters(const Letter* a, const Letter* b, Size count) {
        for (; count > 0; --count, ++a, ++b)
            if (*a != *b) return Rank(*a) < Rank(*b) ? -1 : 1;
        return 0;
    }

private:
    static Size Least(Size a, Size b) { return a < b ? a : b; }
    static unsigned Rank(Letter letter) { return static_cast<unsigned>(letter) & (sizeof(Letter) == 1 ? 0xFF : 0xFFFF); }
    void Restart(Size length) { size = length; capacity = kInside - 1; inside[length] = 0; }
    void CheckLonger(Size count) const {
        if (kEnd - size <= count) Library_TextTooLong();
    }
    // Moves what is behind a place on by so many letters. The length is not changed yet.
    bool OpenGap(Size at, Size count) {
        if (size < at) Library_TextPlaceWrong();
        CheckLonger(count);
        if (count == 0 || !MakeRoom(size + count)) return false;
        MoveLetters(Letters() + at + count, Letters() + at, size - at);
        return true;
    }
};
using String = BasicString<char>;
using WideString = BasicString<char16_t>;
static_assert(sizeof(String) == sizeof(Text) && sizeof(WideString) == sizeof(Text));

// A place in a text; the text is known to it, so that a wrong one is noticed.
template <class Letter> struct StringPlace {
    BasicString<Letter>* text;
    Letter* at;

    static BasicString<Letter>* Unchecked() { return reinterpret_cast<BasicString<Letter>*>(-4); }  // in place of the text: not looked at
    StringPlace* Construct(Letter* letter, BasicString<Letter>* in) {
        text = nullptr;
        CheckPlace(in && letter && letter >= in->Letters() && letter <= in->Letters() + in->size);
        text = in; at = letter;
        return this;
    }
    Letter* Value() const {
        if (text != Unchecked()) CheckPlace(text && at < text->Letters() + text->size);
        return at;
    }
    StringPlace* Next() { at = Value() + 1; return this; }
    StringPlace* Advance(int count) {
        if (text != Unchecked()) CheckPlace(text && at + count <= text->Letters() + text->size && at + count >= text->Letters());
        at += count;
        return this;
    }
    bool IsAt(const StringPlace& other) const {
        if (text != Unchecked()) CheckPlace(text && text == other.text);
        return at == other.at;
    }
    // How far this one is behind another place.
    int Behind(const StringPlace& other) const {
        if (text != Unchecked()) CheckPlace(text && text == other.text);
        return static_cast<int>(at - other.at);
    }
};
using TextPlace = StringPlace<char>;
using WidePlace = StringPlace<char16_t>;
}  // namespace pvzre::containers

// The C library of the program of its own (framework/library_own.cpp), asked the same questions as the original's (tools/check_library.py): one question a line, one answer a line.
// Numbers go to and fro as their bits in hexadecimal, texts as the hexadecimal codes of their letters ("-" for an empty one).
#include <csetjmp>
#include <cstdarg>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "framework/library.h"

using namespace pvzre;

namespace {
using Words = std::vector<std::string>;

template <class Number> Number FromBits(const std::string& digits) {
    const std::uint64_t bits = std::stoull(digits, nullptr, 16);
    Number number;
    static_assert(sizeof number <= sizeof bits);
    std::memcpy(&number, &bits, sizeof number);  // the lower bytes come first on every machine this runs on
    return number;
}
template <class Number> std::string ToBits(Number number) {
    std::uint64_t bits = 0;
    std::memcpy(&bits, &number, sizeof number);
    std::ostringstream digits;
    digits << std::hex << bits;
    return digits.str();
}
std::string ToText(const std::string& codes) {
    std::string text;
    if (codes != "-") for (std::size_t i = 0; i < codes.size(); i += 2) text += static_cast<char>(std::stoi(codes.substr(i, 2), nullptr, 16));
    return text;
}
std::string FromText(const std::string& text) {
    static constexpr char kDigits[] = "0123456789abcdef";
    std::string codes;
    for (const unsigned char letter : text) codes += {kDigits[letter >> 4], kDigits[letter & 15]};
    return codes.empty() ? "-" : codes;
}
template <class Number> std::string Scanned(const Words& words) {
    Number number{};
    const int found = Library_ScanOne(ToText(words[1]).c_str(), ToText(words[2]).c_str(), &number);
    return std::to_string(found) + " " + ToBits(number);
}
int Sign(int order) { return (order > 0) - (order < 0); }

// What can not be compared number by number: does it do what library.h promises? Gives the name of the first that does not, else "good".
std::string TheRest() {
    std::jmp_buf back;
    volatile int rounds = 0;
    if (const int answer = setjmp(back); answer == 0) Library_GoBack(&back, 7);
    else rounds = answer;
    if (rounds != 7) return "going back";

    static std::string order;
    struct Thing { char name; void __thiscall End() { order += name; } };
    Thing things[] = {{'a'}, {'b'}, {'c'}};
    void (__thiscall Thing::*const end)() = &Thing::End;
    void* address;
    static_assert(sizeof end == sizeof address);
    std::memcpy(&address, &end, sizeof address);
    Library_DestroyEach(things, sizeof(Thing), 3, address);
    if (order != "cba") return "destroying each";

    struct { std::uint32_t table; const char* text; int ownsText; } error, copy;
    const char* const words = "words";
    Library_ErrorConstructWithWords(&error, &words);
    Library_ErrorCopy(&copy, &error);
    const bool isCopied = copy.text != error.text && error.text != words && std::strcmp(copy.text, words) == 0 && copy.ownsText == 1;
    Library_ErrorDestruct(&copy);
    bool isCaught = false;
    try { Library_Throw(&error, nullptr); } catch (...) { isCaught = true; }
    Library_ErrorDestruct(&error);
    if (!isCopied || !isCaught) return "errors";

    char room[4];
    const int cut = [&room](const char* pattern, ...) { std::va_list list; va_start(list, pattern); const int n = Library_PrintList(room, sizeof room, pattern, list); va_end(list); return n; }("%d", 12345);
    if (cut != -1 || std::memcmp(room, "1234", 4) != 0) return "printing a list";

    void* block = Library_Resize(Library_New(4), 4000);
    Library_Free(block);
    LibraryDate date;
    const std::int64_t now = Library_LongSeconds(nullptr);
    if (Library_LocalDate(&date, &now) != 0 || date.year < 100 || date.month > 11) return "date";
    return "good";
}

std::string Answer(const Words& words) {
    const std::string& name = words[0];
    using Curve = double (*)(double);
    static const std::map<std::string, Curve> curves{{"sin", Library_Sin}, {"cos", Library_Cos}, {"log10", Library_Logarithm10}};
    static const std::map<std::string, int (*)(int)> letters{{"isalpha", Library_IsLetter}, {"isdigit", Library_IsDigit}, {"isalnum", Library_IsLetterOrDigit}, {"isspace", Library_IsBlank}, {"iswspace", Library_IsBlankWide}};
    if (const auto curve = curves.find(name); curve != curves.end()) return ToBits(curve->second(FromBits<double>(words[1])));
    if (name == "pow") return ToBits(Library_Power(FromBits<double>(words[1]), FromBits<double>(words[2])));
    if (name == "atan2") return ToBits(std::atan2(FromBits<double>(words[1]), FromBits<double>(words[2])));
    if (const auto letter = letters.find(name); letter != letters.end()) return std::to_string(letter->second(std::stoi(words[1])) != 0);
    if (name == "toupper") return std::to_string(Library_ToUpper(std::stoi(words[1])));
    if (name == "tolower") return std::to_string(Library_ToLower(std::stoi(words[1])));
    if (name == "atoi") return std::to_string(Library_ToNumber(ToText(words[1]).c_str()));
    if (name == "stricmp") return std::to_string(Sign(Library_CompareNoCase(ToText(words[1]).c_str(), ToText(words[2]).c_str())));
    if (name == "strnicmp") return std::to_string(Sign(Library_CompareStartNoCase(ToText(words[1]).c_str(), ToText(words[2]).c_str(), std::stoi(words[3]))));
    if (name == "rand") {
        Library_SeedRandom(FromBits<unsigned>(words[1]));
        std::string numbers;
        for (int i = 0; i < 5; ++i) numbers += (i ? " " : "") + std::to_string(Library_Random());
        return numbers;
    }
    if (name.starts_with("print")) {
        char room[512];
        const std::string pattern = ToText(words[1]);
        if (name == "printwhole") Library_PrintNumber(room, pattern.c_str(), FromBits<int>(words[2]));
        else if (name == "printreal") Library_PrintReal(room, pattern.c_str(), FromBits<double>(words[2]));
        else Library_PrintWord(room, pattern.c_str(), ToText(words[2]).c_str());
        return FromText(room);
    }
    if (name == "scanwhole") return Scanned<int>(words);
    if (name == "scanfloat") return Scanned<float>(words);
    if (name == "scandouble") return Scanned<double>(words);
    if (name == "rest") return TheRest();
    return "unknown question";
}
}  // namespace

int main() {
    for (std::string line; std::getline(std::cin, line);) {
        std::istringstream parts(line);
        Words words;
        for (std::string word; parts >> word;) words.push_back(word);
        std::cout << (words.empty() ? std::string() : Answer(words)) << '\n';
    }
}

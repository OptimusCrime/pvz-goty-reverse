// Today's C library, asked the same questions as the original's (tools/check_library.py): one question a line, one answer a line.
// Numbers go to and fro as their bits in hexadecimal, texts as the hexadecimal codes of their letters ("-" for an empty one).
#include <cctype>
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
template <class... Arguments> std::string Printed(const std::string& pattern, Arguments... arguments) {
    char room[512];
    std::snprintf(room, sizeof room, pattern.c_str(), arguments...);
    return FromText(room);
}
template <class Number> std::string Scanned(const Words& words) {
    Number number{};
    const int found = std::sscanf(ToText(words[1]).c_str(), ToText(words[2]).c_str(), &number);
    return std::to_string(found) + " " + ToBits(number);
}
int Sign(int order) { return (order > 0) - (order < 0); }

std::string Answer(const Words& words) {
    const std::string& name = words[0];
    using Curve = double (*)(double);
    static const std::map<std::string, Curve> curves{{"sin", std::sin}, {"cos", std::cos}, {"log10", std::log10}};
    static const std::map<std::string, int (*)(int)> letters{{"isalpha", std::isalpha}, {"isdigit", std::isdigit}, {"isalnum", std::isalnum}, {"isspace", std::isspace}};
    if (const auto curve = curves.find(name); curve != curves.end()) return ToBits(curve->second(FromBits<double>(words[1])));
    if (name == "pow") return ToBits(std::pow(FromBits<double>(words[1]), FromBits<double>(words[2])));
    if (name == "atan2") return ToBits(std::atan2(FromBits<double>(words[1]), FromBits<double>(words[2])));
    if (const auto letter = letters.find(name); letter != letters.end()) return std::to_string(letter->second(std::stoi(words[1])) != 0);
    if (name == "toupper") return std::to_string(std::toupper(std::stoi(words[1])));
    if (name == "tolower") return std::to_string(std::tolower(std::stoi(words[1])));
    if (name == "atoi") return std::to_string(std::atoi(ToText(words[1]).c_str()));
    if (name == "stricmp") return std::to_string(Sign(_stricmp(ToText(words[1]).c_str(), ToText(words[2]).c_str())));
    if (name == "strnicmp") return std::to_string(Sign(_strnicmp(ToText(words[1]).c_str(), ToText(words[2]).c_str(), std::stoi(words[3]))));
    if (name == "rand") {
        std::srand(FromBits<unsigned>(words[1]));
        std::string numbers;
        for (int i = 0; i < 5; ++i) numbers += (i ? " " : "") + std::to_string(std::rand());
        return numbers;
    }
    if (name == "printwhole") return Printed(ToText(words[1]), FromBits<int>(words[2]));
    if (name == "printreal") return Printed(ToText(words[1]), FromBits<double>(words[2]));
    if (name == "printword") return Printed(ToText(words[1]), ToText(words[2]).c_str());
    if (name == "scanwhole") return Scanned<int>(words);
    if (name == "scanfloat") return Scanned<float>(words);
    if (name == "scandouble") return Scanned<double>(words);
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

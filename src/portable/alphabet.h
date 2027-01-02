#pragma once
// The game's letters are those of Windows' western alphabet (code page 1252), one byte each; the systems' own are UTF-8.
#include <string>
#include <string_view>

namespace portable {
std::string ToUtf8(std::string_view western);
std::string ToUtf8(std::u16string_view words);
std::string FromUtf8(std::string_view words);  // what the alphabet does not have becomes a question mark
char32_t LetterOf(unsigned char western);
}  // namespace portable

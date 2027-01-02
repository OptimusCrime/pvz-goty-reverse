// The C library for the program of its own: what library.h declares, from today's library. Empty in pvzre.dll, where the original's own is called.
//
// Compared with the original's by tools/check_library.py, which also names the few differences that are left; none of them reaches the game.
#include "framework/library.h"
#ifdef PVZRE_OWN_PROGRAM
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cwctype>
#include <new>
#include <stdexcept>
#include <string>
#include <thread>
#include "framework/containers/game_memory.h"
#include "framework/guarded_memory.h"
#include "replay/seams.h"
#include "system.h"

namespace pvzre {
namespace {
std::FILE* FileOf(void* file) { return static_cast<std::FILE*>(file); }
// Only A to Z have a small letter, whatever language the computer speaks.
int Small(char letter) { return letter >= 'A' && letter <= 'Z' ? letter - 'A' + 'a' : static_cast<unsigned char>(letter); }

// Seconds since 1970. In a session that is recorded or played back the time goes by updates.
std::int64_t Now() {
    constexpr std::uint64_t kPerSecond = 10'000'000, kFrom1601To1970 = 11'644'473'600;
    return g_timeOfDay ? static_cast<std::int64_t>(g_timeOfDay() / kPerSecond - kFrom1601To1970) : std::time(nullptr);
}

// One series for each thread, as in the original.
thread_local std::uint32_t t_random = 1;

using containers::ExceptionRecord;
constexpr std::uint32_t kPlainErrorTable = 0x6D702C;
char* CopyOf(const char* words) {
    if (!words) return nullptr;
    const std::size_t size = std::strlen(words) + 1;
    char* const copy = static_cast<char*>(std::malloc(size));
    if (copy) std::memcpy(copy, words, size);
    return copy;
}
}  // namespace

// Memory: everything from one place, because the game also frees with Library_Free what Library_New gave.
void* Library_New(std::size_t size) {
    if (GuardedMemory_IsOn()) {
        if (void* const block = GuardedMemory_New(size)) return g_clearsMemory ? std::memset(block, 0, size) : block;
    }
    void* const block = g_clearsMemory ? std::calloc(1, size) : std::malloc(size);
    if (!block) throw std::bad_alloc();
    return block;
}
void Library_Delete(void* block) {
    if (GuardedMemory_IsOn() && GuardedMemory_Free(block)) return;
    std::free(block);
}
void* Library_NewArray(std::size_t size) { return Library_New(size); }
void Library_DeleteArray(void* block) { Library_Delete(block); }
void Library_Free(void* block) { Library_Delete(block); }
void* Library_Resize(void* block, std::size_t size) {
    if (!GuardedMemory_IsOn()) return std::realloc(block, size);
    void* const larger = Library_New(size);
    if (block) std::memcpy(larger, block, (std::min)(size, GuardedMemory_Size(block)));
    Library_Delete(block);
    return larger;
}
void Library_DestroyEach(void* first, int size, int count, void* destroy) {
    const auto end = reinterpret_cast<void (*)(void*)>(destroy);
    for (int i = count - 1; i >= 0; --i) end(static_cast<char*>(first) + i * size);  // the last one first
}

// Files
void* Library_OpenFile(const char* path, const char* mode) { return OpenFile(PathOnDisk(path), mode); }
int Library_CloseFile(void* file) { return std::fclose(FileOf(file)); }
int Library_ReadFile(void* room, int size, int count, void* file) { return static_cast<int>(std::fread(room, size, count, FileOf(file))); }
int Library_WriteFile(const void* from, int size, int count, void* file) { return static_cast<int>(std::fwrite(from, size, count, FileOf(file))); }
int Library_SeekFile(void* file, int distance, int origin) { return std::fseek(FileOf(file), distance, origin); }
int Library_TellFile(void* file) { return std::ftell(FileOf(file)); }
int Library_FileAtEnd(void* file) { return std::feof(FileOf(file)); }
char* Library_ReadLine(char* room, int letters, void* file) { return std::fgets(room, letters, FileOf(file)); }
int Library_ReadLetter(void* file) { return std::getc(FileOf(file)); }
int Library_UnreadLetter(int letter, void* file) { return std::ungetc(letter, FileOf(file)); }
int Library_ReadTwoNumbers(void* file, const char* pattern, int* first, int* second) { return std::fscanf(FileOf(file), pattern, first, second); }
int Library_ReadLetterAndNumber(void* file, const char* pattern, char* letter, int* number) { return std::fscanf(FileOf(file), pattern, letter, number); }
int Library_WriteLogLine(void* file, const char* pattern, const char* words, const char* time, std::uint32_t moment) { return std::fprintf(FileOf(file), pattern, words, time, moment); }
// 0 if it went well, otherwise -1.
int Library_MakeFolder(const char* path) {
    std::error_code error;
    return std::filesystem::create_directory(PathOnDisk(path), error) ? 0 : -1;  // not if it was there already
}
int Library_RemoveFolder(const char* path) {
    std::error_code error;
    const std::filesystem::path folder = PathOnDisk(path);
    return std::filesystem::is_directory(folder, error) && std::filesystem::remove(folder, error) ? 0 : -1;
}
int Library_ChangeFolder(const char* path) {
    std::error_code error;
    std::filesystem::current_path(PathOnDisk(path), error);
    return error ? -1 : 0;
}
char* Library_CurrentFolder(char* room, int letters) {
    std::error_code error;
    const std::string folder = GamePathOf(std::filesystem::current_path(error));
    if (error || folder.size() >= static_cast<std::size_t>(letters)) return nullptr;
    std::memcpy(room, folder.c_str(), folder.size() + 1);
    return room;
}

// Letters and texts
int Library_IsLetter(int letter) { return std::isalpha(letter); }
int Library_IsDigit(int letter) { return std::isdigit(letter); }
int Library_IsLetterOrDigit(int letter) { return std::isalnum(letter); }
int Library_IsBlank(int letter) { return std::isspace(letter); }
int Library_IsBlankWide(int letter) {
    constexpr int kNextLine = 0x85;  // blank only for today's library; in the alphabet of Windows it is "...", and the XML files are read with this
    return letter != kNextLine && std::iswspace(static_cast<std::wint_t>(letter));
}
int Library_ToUpper(int letter) { return std::toupper(letter); }
int Library_ToLower(int letter) { return std::tolower(letter); }
int Library_CompareStartNoCase(const char* a, const char* b, int letters) {
    for (int i = 0; i < letters; ++i) {
        const int difference = Small(a[i]) - Small(b[i]);
        if (difference != 0 || a[i] == '\0') return difference;
    }
    return 0;
}
int Library_CompareNoCase(const char* a, const char* b) {
    while (*a != '\0' && Small(*a) == Small(*b)) ++a, ++b;
    return Small(*a) - Small(*b);
}
char* Library_CopyLetters(char* to, const char* from, std::size_t most) { return std::strncpy(to, from, most); }
char* Library_NextWord(char* text, const char* between) { return std::strtok(text, between); }
int Library_WideLength(const char16_t* letters) { return static_cast<int>(std::char_traits<char16_t>::length(letters)); }
int Library_ToNumber(const char* letters) { return std::atoi(letters); }

// Texts by a pattern
int Library_PrintNumber(char* room, const char* pattern, int number) { return std::sprintf(room, pattern, number); }
int Library_PrintAddress(char* room, const char* pattern, const void* address) { return std::sprintf(room, pattern, address); }
int Library_PrintReal(char* room, const char* pattern, double number) { return std::sprintf(room, pattern, number); }
int Library_PrintWord(char* room, const char* pattern, const char* word) { return std::sprintf(room, pattern, word); }
int Library_PrintPart(char* room, const char* pattern, const char* name, int calls, double percent, int digits, double time, int meanDigits, double mean, int longestDigits, double longest) {
    return std::sprintf(room, pattern, name, calls, percent, digits, time, meanDigits, mean, longestDigits, longest);
}
// Unlike vsnprintf: -1 when the room is too small, and then no 0 at the end. The callers ask again with more room.
int Library_PrintList(char* room, int letters, const char* pattern, const void* arguments) {
    std::va_list values;
#ifdef _M_IX86
    values = static_cast<std::va_list>(const_cast<void*>(arguments));  // they lie there one after the other
#else
    va_copy(values, *static_cast<std::va_list*>(const_cast<void*>(arguments)));
#endif
    std::string made(static_cast<std::size_t>(letters) + 1, '\0');  // vsnprintf always wants room for the 0, which may not go into `room`
    const int count = std::vsnprintf(made.data(), made.size(), pattern, values);
    va_end(values);
    if (count < 0) return -1;
    std::memcpy(room, made.data(), static_cast<std::size_t>((std::min)(count + 1, letters)));
    return count <= letters ? count : -1;
}
int Library_ScanOne(const char* text, const char* pattern, void* value) { return std::sscanf(text, pattern, value); }
int Library_ScanTwo(const char* text, const char* pattern, int* first, int* second) { return std::sscanf(text, pattern, first, second); }

// Time, random numbers, calculation
int Library_Seconds(int* maybe) {
    const int now = static_cast<int>(Now());
    if (maybe) *maybe = now;
    return now;
}
std::int64_t Library_LongSeconds(std::int64_t* maybe) {
    const std::int64_t now = Now();
    if (maybe) *maybe = now;
    return now;
}
int Library_LocalDate(LibraryDate* date, const std::int64_t* seconds) {
    static_assert(sizeof(LibraryDate) <= sizeof(std::tm));  // the same nine numbers in the same order; some systems have more behind them
    std::tm parts;
    #ifdef _WIN32
    const int error = _localtime64_s(&parts, seconds);
#else
    const std::time_t moment = *seconds;
    const int error = localtime_r(&moment, &parts) ? 0 : -1;
#endif
    std::memcpy(date, &parts, sizeof *date);
    return error;
}
char* Library_TimeOfDay(char* room) {  // hh:mm:ss
    constexpr std::size_t kLetters = 9;
    LibraryDate date;
    const std::int64_t now = std::time(nullptr);
    Library_LocalDate(&date, &now);
    std::tm parts{};
    std::memcpy(&parts, &date, sizeof date);
    std::strftime(room, kLetters, "%H:%M:%S", &parts);
    return room;
}
void Library_SeedRandom(std::uint32_t seed) { t_random = seed; }
int Library_Random() {
    t_random = t_random * 214013 + 2531011;
    return static_cast<int>(t_random >> 16 & 0x7FFF);
}
double Library_Cos(double angle) { return std::cos(angle); }
double Library_Sin(double angle) { return std::sin(angle); }
double Library_Logarithm10(double number) { return std::log10(number); }
double Library_Power(double base, double exponent) { return std::pow(base, exponent); }

// The program and its errors
void Library_Exit(int code) { std::exit(code); }
int Library_AtEnd(std::uintptr_t function) { return std::atexit(reinterpret_cast<void (*)()>(function)); }
int Library_StartThread(void* function, int stack, void* argument) {
    (void)stack;  // the system's own size is larger than any the game asks for
    std::thread(reinterpret_cast<void (*)(void*)>(function), argument).detach();
    return 1;
}
void Library_GoBack(std::jmp_buf* back, int answer) { std::longjmp(*back, answer); }
void Library_TextTooLong() { throw std::length_error("string too long"); }
void Library_TextPlaceWrong() { throw std::out_of_range("invalid string position"); }
void Library_PlaceInvalid() { std::abort(); }  // the original ends here too

void* Library_ErrorConstruct(void* error) { return new (error) ExceptionRecord{kPlainErrorTable, nullptr, 0}; }
void* Library_ErrorConstructWithWords(void* error, const char* const* words) { return new (error) ExceptionRecord{kPlainErrorTable, CopyOf(*words), 1}; }
void* Library_ErrorCopy(void* error, const void* from) {
    const auto& other = *static_cast<const ExceptionRecord*>(from);
    return new (error) ExceptionRecord{kPlainErrorTable, other.ownsText ? CopyOf(other.text) : other.text, other.ownsText};
}
void Library_ErrorDestruct(void* error) {
    auto* const record = static_cast<ExceptionRecord*>(error);
    record->table = kPlainErrorTable;
    if (record->ownsText) std::free(const_cast<char*>(record->text));
}
// All that catch such an error take any kind and do not look into it, so the kind only goes into the words for whoever searches the mistake.
void Library_Throw(void* error, const void* kind) {
    char words[64];
    std::snprintf(words, sizeof words, "error of the kind %p, table %#x", kind, static_cast<ExceptionRecord*>(error)->table);
    throw std::runtime_error(words);
}
}  // namespace pvzre
#endif  // PVZRE_OWN_PROGRAM

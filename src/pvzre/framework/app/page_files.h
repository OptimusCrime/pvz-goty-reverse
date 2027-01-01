#pragma once
// The two files of a page for the browser (program_page.cpp): in the original's process its own streams, in the program of its own today's.
// A line that does not fit leaves the reader in its failed state, before the end: then the original goes on for ever, and so do both of these.
#include "framework/app/program_shared.h"
#ifdef PVZRE_OWN_PROGRAM
#include <fstream>
#endif

namespace pvzre {
#ifdef PVZRE_OWN_PROGRAM
class PageReader {
public:
    explicit PageReader(const char* path) : file_(path) {}
    bool IsOpen() const { return file_.is_open(); }
    bool AtEnd() const { return file_.eof(); }
    void ReadLine(char* room, int size) { file_.getline(room, size); }

private:
    std::ifstream file_;
};
class PageWriter {
public:
    explicit PageWriter(const char* path) : file_(path) {}
    bool IsOpen() const { return file_.is_open(); }
    void WriteLine(const char* line) { file_ << line << std::endl; }

private:
    std::ofstream file_;
};
#else
namespace page_streams {
struct Stream;
ORIGINAL(0x5E3F50, Stream*, Stream_Open, (Stream* stream, const char* path, int mode, int sharing, int alsoCommon), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5E40F0, void, Stream_Destruct, (void* common), REG(ecx, 0))
ORIGINAL(0x5E2090, void, Common_Destruct, (void* common), REG(ecx, 0))
ORIGINAL(0x5F2270, char, Common_Letter, (void* common, char letter), STACK(1) REG(ecx, 0))
ORIGINAL(0x6171C0, void*, Stream_ReadLine, (Stream* stream, char* room, int size, char end), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5F2A60, void*, Output_Write, (void* output, const char* letters), STACK(1) STACK(0))
ORIGINAL(0x5E1DA0, void*, Output_WriteLetter, (void* output, char letter), STACK(1) REG(ecx, 0))
ORIGINAL(0x5E1FA0, void*, Output_Flush, (void* output), REG(ecx, 0))

// The library's stream for reading and writing a file.
enum class Opened : int { Reading = 1, Writing = 2 };
struct Stream {
    const int* parts;                         // 0x0: the second number says where the common part is
    char unknown4[0x4];
    char output;                              // 0x8
    char unknown9[0x4f];
    void* file;                               // 0x58
    char common;                              // 0x5c
    char unknown5D[0x33];
    Stream(const char* path, Opened mode) {
        constexpr int kAnyoneMayUseIt = 0x40;
        Stream_Open(this, path, static_cast<int>(mode), kAnyoneMayUseIt, 1);
    }
    Stream(const Stream&) = delete; Stream& operator=(const Stream&) = delete;
    ~Stream() {
        Stream_Destruct(&common);
        Common_Destruct(&common);
    }
    char* Common() { return reinterpret_cast<char*>(this) + parts[1]; }
    bool AtEnd() {
        constexpr int kState = 8, kEnd = 1;
        return *reinterpret_cast<const int*>(Common() + kState) & kEnd;
    }
};
static_assert(sizeof(Stream) == 0x90);
}  // namespace page_streams
class PageReader {
public:
    explicit PageReader(const char* path) : file_(path, page_streams::Opened::Reading) {}
    bool IsOpen() const { return file_.file; }
    bool AtEnd() { return file_.AtEnd(); }
    void ReadLine(char* room, int size) { page_streams::Stream_ReadLine(&file_, room, size, page_streams::Common_Letter(file_.Common(), '\n')); }

private:
    page_streams::Stream file_;
};
class PageWriter {
public:
    explicit PageWriter(const char* path) : file_(path, page_streams::Opened::Writing) {}
    bool IsOpen() const { return file_.file; }
    void WriteLine(const char* line) {
        void* const output = page_streams::Output_Write(&file_.output, line);
        page_streams::Output_WriteLetter(output, '\n');
        page_streams::Output_Flush(output);
    }

private:
    page_streams::Stream file_;
};
#endif
}  // namespace pvzre

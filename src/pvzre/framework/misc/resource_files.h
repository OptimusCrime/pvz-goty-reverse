#pragma once
// Pictures as they come from files.
#include "framework/library.h"
#include "framework/misc/text_shared.h"
#include "framework/misc/windows_calls.h"

namespace pvzre {
struct PackFile;
struct FilePicture { void* table; int width, height; std::uint32_t* bits; };  // red, green, blue and transparency of each point, the last in the highest byte

PackFile* PakFileImage_Open(const char* path, const char* mode);
int PakFileImage_Close(PackFile* file);
int PakFileImage_Seek(PackFile* file, int distance, int origin);
int PakFileImage_Tell(PackFile* file);
int PakFileImage_Read(void* to, int size, int count, PackFile* file);
FilePicture* ImageLib_ConstructImage(FilePicture* picture);
FilePicture* ImageLib_FindImage(const Text* path, bool withAlpha);

namespace misc {
template <class T> T* NewRow(std::uint32_t count) { return static_cast<T*>(Library_NewArray(static_cast<std::uint64_t>(count) * sizeof(T) > 0xFFFFFFFF ? 0xFFFFFFFF : count * sizeof(T))); }
}  // namespace misc
}  // namespace pvzre

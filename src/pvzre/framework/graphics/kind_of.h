#pragma once
// Of which kind is a picture or a font? The original asks with dynamic_cast, which reads the records of types in front of its tables of functions. The program of its own has no such
// records: there the table itself says it, for these kinds have none below them but the ones named here.
#include "framework/library.h"
#include "framework/tables/our_graphics_tables.h"

namespace pvzre {
#ifdef PVZRE_OWN_PROGRAM
template <class... Tables> void* IfOneOf(const void* object, const Tables&... tables) {
    return object && ((*static_cast<void* const*>(object) == static_cast<void*>(tables)) || ...) ? const_cast<void*>(object) : nullptr;
}
inline void* PictureInMemory(const void* picture) { return IfOneOf(picture, kMemoryPictureTable, kSurfacePictureTable); }
inline void* PictureOnSurface(const void* picture) { return IfOneOf(picture, kSurfacePictureTable); }
inline void* FontOfPictures(const void* font) { return IfOneOf(font, kImageFontTable); }
#else
ORIGINAL(0x6C0C00, void*, Library_CastTo, (const void* object, int offset, const void* from, const void* to, int throws), STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
namespace type_record { constexpr std::uintptr_t kPicture = 0x72D494, kMemoryPicture = 0x72D2B4, kSurfacePicture = 0x72D2D4, kFont = 0x72D370, kImageFont = 0x72D2F0; }
inline void* CastTo(const void* object, std::uintptr_t from, std::uintptr_t to) { return Library_CastTo(object, 0, GameAddress(from), GameAddress(to), 0); }
inline void* PictureInMemory(const void* picture) { return CastTo(picture, type_record::kPicture, type_record::kMemoryPicture); }
inline void* PictureOnSurface(const void* picture) { return CastTo(picture, type_record::kPicture, type_record::kSurfacePicture); }
inline void* FontOfPictures(const void* font) { return CastTo(font, type_record::kFont, type_record::kImageFont); }
#endif
}  // namespace pvzre

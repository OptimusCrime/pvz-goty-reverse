# The libraries inside the original, from their authors, for the program of its own (docs/own_program.md): they unpack pictures and sounds.
# Each with its own licence (all allow this use); their sources are fetched at build time and are not in this repository.
#   png, zlib   any version gives the same picture, so today's
#   jpeg        the colours depend on how it calculates, so the version of the original: 6b
#   Tremor      Ogg Vorbis in whole numbers; the original's is a snapshot without a number, so the newest, compared sound by sound
enable_language(C)
include(FetchContent)

# SOURCE_SUBDIR names a folder that is not there: only the sources are wanted, not the libraries' own builds.
FetchContent_Declare(png GIT_REPOSITORY https://github.com/pnggroup/libpng GIT_TAG cd952f49f95bb27154ae77dbb103032d95f6e580 SOURCE_SUBDIR none)          # 1.6.59
FetchContent_Declare(zlib GIT_REPOSITORY https://github.com/madler/zlib GIT_TAG da607da739fa6047df13e66a2af6b8bec7c2a498 SOURCE_SUBDIR none)              # 1.3.2
FetchContent_Declare(jpeg URL https://www.ijg.org/files/jpegsrc.v6b.tar.gz URL_HASH SHA256=75c3ec241e9996504fe02a9ed4d12f16b74ade713972f3db9e65ce95cd27e35d SOURCE_SUBDIR none)
FetchContent_Declare(ogg GIT_REPOSITORY https://github.com/xiph/ogg GIT_TAG be05b13e98b048f0b5a0f5fa8ce514d56db5f822 SOURCE_SUBDIR none)                 # 1.3.6
FetchContent_Declare(tremor GIT_REPOSITORY https://gitlab.xiph.org/xiph/tremor.git GIT_TAG 820fb3237ea81af44c9cc468c8b4e20128e3e5ad SOURCE_SUBDIR none)
FetchContent_MakeAvailable(png zlib jpeg ogg tremor)

function(add_foreign_library name)
    add_library(${name} STATIC ${ARGN})
    target_compile_options(${name} PRIVATE $<IF:$<BOOL:${MSVC}>,/W0,-w>)
    target_compile_definitions(${name} PRIVATE _CRT_SECURE_NO_WARNINGS)
endfunction()

set(ZLIB_FILES adler32 compress crc32 deflate infback inffast inflate inftrees trees uncompr zutil)
list(TRANSFORM ZLIB_FILES REPLACE "(.+)" "${zlib_SOURCE_DIR}/\\1.c")
add_foreign_library(zlib_part ${ZLIB_FILES})
target_include_directories(zlib_part SYSTEM PUBLIC ${zlib_SOURCE_DIR})

set(PNG_FILES png pngerror pngget pngmem pngpread pngread pngrio pngrtran pngrutil pngset pngtrans pngwio pngwrite pngwtran pngwutil)
list(TRANSFORM PNG_FILES REPLACE "(.+)" "${png_SOURCE_DIR}/\\1.c")
configure_file(${png_SOURCE_DIR}/scripts/pnglibconf.h.prebuilt ${CMAKE_BINARY_DIR}/png_settings/pnglibconf.h COPYONLY)
add_foreign_library(png_part ${PNG_FILES})
target_include_directories(png_part SYSTEM PUBLIC ${png_SOURCE_DIR} ${CMAKE_BINARY_DIR}/png_settings)
target_link_libraries(png_part PUBLIC zlib_part)

set(JPEG_FILES jcapimin jcapistd jccoefct jccolor jcdctmgr jchuff jcinit jcmainct jcmarker jcmaster jcomapi jcparam jcphuff jcprepct jcsample jctrans
    jdapimin jdapistd jdatadst jdatasrc jdcoefct jdcolor jddctmgr jdhuff jdinput jdmainct jdmarker jdmaster jdmerge jdphuff jdpostct jdsample jdtrans
    jerror jfdctflt jfdctfst jfdctint jidctflt jidctfst jidctint jidctred jquant1 jquant2 jutils jmemmgr jmemnobs)
list(TRANSFORM JPEG_FILES REPLACE "(.+)" "${jpeg_SOURCE_DIR}/\\1.c")
configure_file(${jpeg_SOURCE_DIR}/jconfig.vc ${CMAKE_BINARY_DIR}/jpeg_settings/jconfig.h COPYONLY)
add_foreign_library(jpeg_part ${JPEG_FILES})
target_include_directories(jpeg_part SYSTEM PUBLIC ${jpeg_SOURCE_DIR} ${CMAKE_BINARY_DIR}/jpeg_settings)

add_foreign_library(ogg_part ${ogg_SOURCE_DIR}/src/bitwise.c ${ogg_SOURCE_DIR}/src/framing.c)
target_include_directories(ogg_part SYSTEM PUBLIC ${ogg_SOURCE_DIR}/include)
if(NOT WIN32 AND NOT APPLE)  # for these two Ogg knows the widths of numbers by itself
    set(INCLUDE_INTTYPES_H 1)
    set(INCLUDE_STDINT_H 1)
    set(INCLUDE_SYS_TYPES_H 1)
    foreach(width 16 32 64)
        set(SIZE${width} int${width}_t)
        set(USIZE${width} uint${width}_t)
    endforeach()
    configure_file(${ogg_SOURCE_DIR}/include/ogg/config_types.h.in ${CMAKE_BINARY_DIR}/ogg_settings/ogg/config_types.h @ONLY)
    target_include_directories(ogg_part SYSTEM PUBLIC ${CMAKE_BINARY_DIR}/ogg_settings)
endif()
set(TREMOR_FILES block codebook floor0 floor1 info mapping0 mdct registry res012 sharedbook synthesis vorbisfile window)
list(TRANSFORM TREMOR_FILES REPLACE "(.+)" "${tremor_SOURCE_DIR}/\\1.c")
add_foreign_library(tremor_part ${TREMOR_FILES})
target_include_directories(tremor_part SYSTEM PUBLIC ${tremor_SOURCE_DIR})
target_link_libraries(tremor_part PUBLIC ogg_part)

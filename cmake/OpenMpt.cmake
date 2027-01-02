# libopenmpt (BSD licence): plays the game's scores (src/portable/music.cpp), in place of bass.dll, which there is for Windows with 32 bits only.
# Its own build is for make, so the sources are named here as its Makefile does, with the small unpackers that it brings along.
include(FetchContent)
enable_language(C)

FetchContent_Declare(openmpt
    URL https://lib.openmpt.org/files/libopenmpt/src/libopenmpt-0.8.11+release.makefile.tar.gz
    URL_HASH SHA256=ae4066f3b1d2d1dd7989d6cefd94a01a3b4c4ef486a534e4bdb3a70eaad755ca
    DOWNLOAD_EXTRACT_TIMESTAMP ON
    SOURCE_SUBDIR none)
FetchContent_MakeAvailable(openmpt)

set(OPENMPT_FOLDERS src/openmpt/all src/openmpt/base src/openmpt/logging src/openmpt/random src/openmpt/fileformat_base src/openmpt/soundbase src/openmpt/soundfile_data
    common soundlib soundlib/plugins soundlib/plugins/dmo sounddsp libopenmpt)
list(TRANSFORM OPENMPT_FOLDERS REPLACE "(.+)" "${openmpt_SOURCE_DIR}/\\1/*.cpp")
file(GLOB OPENMPT_FILES ${OPENMPT_FOLDERS})
list(FILTER OPENMPT_FILES EXCLUDE REGEX "libopenmpt_(test|plugin)|in_openmpt|xmp-openmpt")
add_library(openmpt_part STATIC ${OPENMPT_FILES}
    ${openmpt_SOURCE_DIR}/include/miniz/miniz.c ${openmpt_SOURCE_DIR}/include/minimp3/minimp3.c ${openmpt_SOURCE_DIR}/include/stb_vorbis/stb_vorbis.c)
target_include_directories(openmpt_part SYSTEM PUBLIC ${openmpt_SOURCE_DIR})
target_include_directories(openmpt_part PRIVATE ${openmpt_SOURCE_DIR}/src ${openmpt_SOURCE_DIR}/common ${openmpt_SOURCE_DIR}/include)
target_compile_definitions(openmpt_part PRIVATE LIBOPENMPT_BUILD MPT_WITH_MINIZ MPT_WITH_MINIMP3 MPT_WITH_STBVORBIS STB_VORBIS_NO_PULLDATA_API STB_VORBIS_NO_STDIO)
if(MSVC)
    target_compile_definitions(openmpt_part PRIVATE NOMINMAX _CRT_SECURE_NO_WARNINGS)
    target_compile_options(openmpt_part PRIVATE /w /MP4 /utf-8 $<$<COMPILE_LANGUAGE:CXX>:/permissive- /Zc:__cplusplus /EHsc>)
    target_link_libraries(openmpt_part PUBLIC rpcrt4)
else()
    target_compile_options(openmpt_part PRIVATE -w)
endif()

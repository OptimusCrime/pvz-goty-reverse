cmake_minimum_required(VERSION 3.25)
project(pvz_observer LANGUAGES CXX)
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "The observer loads into a 32-bit game: cmake --preset x86")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
include(cmake/Detours.cmake)
add_library(observer SHARED src/observer/observer.cpp)
target_include_directories(observer PRIVATE src)
target_link_libraries(observer PRIVATE detours)
add_executable(launcher src/launcher/launcher.cpp)
target_include_directories(launcher PRIVATE src)
add_executable(selftest_target src/observer/selftest_target.cpp)
target_include_directories(selftest_target PRIVATE src)

# The reimplementation. The game code itself is plain C++; x87 arithmetic, because the original's results come from it.
if(PVZRE_FILES)  # tools/build.py: only these, for work side by side
  set(PVZRE_SOURCES ${PVZRE_FILES})
else()
  file(GLOB_RECURSE PVZRE_SOURCES CONFIGURE_DEPENDS src/pvzre/*.cpp src/pvzre/*.h)
endif()
add_library(pvzre SHARED ${PVZRE_SOURCES})
target_include_directories(pvzre PRIVATE src src/pvzre)
target_link_libraries(pvzre PRIVATE detours)
target_compile_definitions(pvzre PRIVATE _CRT_SECURE_NO_WARNINGS)  # strcpy_s exists only in Microsoft's library
# C4201: records with unnamed parts. C4324: records are as wide as the original's, gaps included; static_assert checks them.
target_compile_options(pvzre PRIVATE /MP /W4 /wd4201 /wd4324 /arch:IA32 /fp:precise /GS- /permissive-)
target_link_options(pvzre PRIVATE /OPT:NOREF /OPT:NOICF)

# Stands in for the game when tools/check_pvzre.py tries the DLL.
add_executable(pvzre_host src/pvzre_host/host.cpp)
target_include_directories(pvzre_host PRIVATE src src/pvzre)
target_link_options(pvzre_host PRIVATE /BASE:0x300000 /FIXED /DYNAMICBASE:NO /SECTION:.game,ERW)

# Answers tools/check_library.py with the C library of the program of its own, calculated the same way as our functions do.
add_executable(library_check src/library_check/library_check.cpp src/pvzre/framework/library_own.cpp)
target_include_directories(library_check PRIVATE src src/pvzre)
target_compile_definitions(library_check PRIVATE PVZRE_OWN_PROGRAM _CRT_SECURE_NO_WARNINGS)
target_compile_options(library_check PRIVATE /W4 /wd4611 /arch:IA32 /fp:precise /permissive-)

# Unpacks pictures and sounds with today's libraries for tools/check_unpacking.py. Fetches them, so only when asked for.
option(PVZRE_LIBRARIES "build with png, jpeg, zlib and Tremor" OFF)
if(PVZRE_LIBRARIES)
    include(cmake/Libraries.cmake)
    add_executable(unpack_check src/library_check/unpack_check.cpp src/pvzre/framework/library_own.cpp src/pvzre/framework/misc/file_libraries_own.cpp
        src/pvzre/framework/misc/resource_png.cpp src/pvzre/framework/misc/resource_jpeg.cpp)
    target_include_directories(unpack_check PRIVATE src src/pvzre)
    target_compile_definitions(unpack_check PRIVATE PVZRE_OWN_PROGRAM _CRT_SECURE_NO_WARNINGS)
    target_compile_options(unpack_check PRIVATE /W4 /wd4201 /wd4324 /arch:IA32 /fp:precise /permissive-)
    target_link_libraries(unpack_check PRIVATE png_part jpeg_part tremor_part)
    # All our functions compiled as for the program of its own: no such program yet, but whatever breaks its side of a header is seen here.
    file(GLOB_RECURSE OWN_SOURCES CONFIGURE_DEPENDS src/pvzre/framework/*.cpp src/pvzre/game/*.cpp)
    add_library(own_parts STATIC EXCLUDE_FROM_ALL ${OWN_SOURCES})
    target_include_directories(own_parts PRIVATE src src/pvzre)
    target_compile_definitions(own_parts PRIVATE PVZRE_OWN_PROGRAM _CRT_SECURE_NO_WARNINGS)
    target_compile_options(own_parts PRIVATE /MP4 /W4 /wd4201 /wd4324 /arch:IA32 /fp:precise /GS- /permissive-)
    target_link_libraries(own_parts PRIVATE png_part jpeg_part tremor_part)
endif()

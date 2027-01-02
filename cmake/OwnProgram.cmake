# Unpacks pictures and sounds with today's libraries for tools/check_unpacking.py.
add_executable(unpack_check EXCLUDE_FROM_ALL src/library_check/unpack_check.cpp src/pvzre/framework/guarded_memory.cpp src/pvzre/framework/library_own.cpp src/pvzre/framework/misc/file_libraries_own.cpp
    src/pvzre/framework/misc/resource_png.cpp src/pvzre/framework/misc/resource_jpeg.cpp)
target_include_directories(unpack_check PRIVATE src src/pvzre)
target_compile_definitions(unpack_check PRIVATE PVZRE_OWN_PROGRAM)
target_link_libraries(unpack_check PRIVATE our_ways png_part jpeg_part tremor_part)

# The program of its own (docs/own_program.md): all our functions without the original's code. It plays only when Steam says that the game is owned.
option(PVZRE_PORTABLE "window, sound and files through SDL and the C++ library instead of Windows (docs/portable_plan.md); 64 bits only" OFF)
option(PVZRE_OWN_PLACES "the variables in room of their own instead of at the original's addresses (src/pvzre/game_data.h)" OFF)
if(NOT WIN32)
    set(PVZRE_PORTABLE ON)
endif()
if(PVZRE_PORTABLE)
    set(PVZRE_OWN_PLACES ON)
endif()

file(GLOB_RECURSE OWN_SOURCES CONFIGURE_DEPENDS src/pvzre/framework/*.cpp src/pvzre/framework/*.h src/pvzre/game/*.cpp src/pvzre/game/*.h src/pvzre/replay/*.cpp src/pvzre/replay/*.h)
list(APPEND OWN_SOURCES src/own_program/crash_log.h src/own_program/game.cpp src/own_program/game.h src/own_program/hooks.cpp src/own_program/imports.h src/own_program/partner_file.cpp
    src/own_program/player_copy.cpp src/own_program/player_copy.h src/own_program/program_file.h src/own_program/sha256.cpp src/own_program/sha256.h src/own_program/steam.cpp src/own_program/steam.h
    src/own_program/steam_functions.cpp src/own_program/surroundings.cpp src/own_program/surroundings.h)
if(WIN32)  # the functions in a library, so that pvz.exe can keep the original's addresses free before it is loaded
    add_library(pvz_game SHARED EXCLUDE_FROM_ALL ${OWN_SOURCES} src/own_program/crash_log.cpp)
    target_compile_options(pvz_game PRIVATE /GS-)
    target_link_options(pvz_game PRIVATE /OPT:NOREF /OPT:NOICF /MAP)  # the map: where tools/own_dll.py finds the library's functions
else()
    add_executable(pvz_game EXCLUDE_FROM_ALL ${OWN_SOURCES} src/own_program/crash_log_portable.cpp src/own_program/main_portable.cpp)
    set_target_properties(pvz_game PROPERTIES OUTPUT_NAME pvz)
    target_link_libraries(pvz_game PRIVATE ${CMAKE_DL_LIBS})
endif()
target_include_directories(pvz_game PRIVATE src src/pvzre)
target_compile_definitions(pvz_game PRIVATE PVZRE_OWN_PROGRAM $<$<BOOL:${PVZRE_OWN_PLACES}>:PVZRE_OWN_PLACES>)
target_link_libraries(pvz_game PRIVATE our_ways png_part jpeg_part tremor_part)

if(PVZRE_PORTABLE)
    include(cmake/Sdl.cmake)
    include(cmake/OpenMpt.cmake)
    file(GLOB PORTABLE_SOURCES CONFIGURE_DEPENDS src/portable/*.cpp src/portable/*.h)
    target_sources(pvz_game PRIVATE ${PORTABLE_SOURCES} src/own_program/imports_portable.cpp)
    target_compile_definitions(pvz_game PRIVATE PVZRE_PORTABLE)
    target_link_libraries(pvz_game PRIVATE SDL3::SDL3-static openmpt_part)
else()
    target_sources(pvz_game PRIVATE src/own_program/imports_windows.cpp src/own_program/silent_music.cpp src/own_program/silent_music.h)
endif()

if(WIN32)
    add_executable(pvz WIN32 EXCLUDE_FROM_ALL src/own_program/main.cpp src/own_program/pvz.manifest)
    target_compile_definitions(pvz PRIVATE $<$<BOOL:${PVZRE_OWN_PLACES}>:PVZRE_OWN_PLACES>)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4 AND PVZRE_OWN_PLACES)
        target_link_options(pvz PRIVATE /SUBSYSTEM:WINDOWS,5.01)
    elseif(CMAKE_SIZEOF_VOID_P EQUAL 4)
        # It lies below the original's addresses, and its empty section over them. The version as in the original: Windows tells programs for a newer one other sizes of a window's frame.
        target_link_options(pvz PRIVATE /BASE:0x300000 /FIXED /DYNAMICBASE:NO /SUBSYSTEM:WINDOWS,5.01)
    else()
        target_link_options(pvz PRIVATE /SUBSYSTEM:WINDOWS,5.02)
        option(PVZRE_LOW "64 bits, but every address below 2 GB: what goes wrong then is no address cut in half (docs/64bit_plan.md)" OFF)
        if(PVZRE_LOW)
            target_link_options(pvz PRIVATE /LARGEADDRESSAWARE:NO)
        endif()
    endif()
    add_dependencies(pvz pvz_game)
else()
    add_custom_target(pvz DEPENDS pvz_game)
endif()

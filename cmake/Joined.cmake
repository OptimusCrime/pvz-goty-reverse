# What lives in the process of the original, or is compared with it: observer, launcher, pvzre.dll and their checks. Only for 32 bits.
include(cmake/Detours.cmake)
add_library(observer SHARED src/observer/observer.cpp)
target_include_directories(observer PRIVATE src)
target_link_libraries(observer PRIVATE detours)
add_executable(launcher src/launcher/launcher.cpp)
target_include_directories(launcher PRIVATE src)
add_executable(selftest_target src/observer/selftest_target.cpp)
target_include_directories(selftest_target PRIVATE src)
target_link_options(selftest_target PRIVATE /BASE:0x400000 /FIXED /DYNAMICBASE:NO)  # where the game lies; Windows may choose a place so low that Detours finds no room near it

# The reimplementation. The game code itself is plain C++; x87 arithmetic, because the original's results come from it.
if(PVZRE_FILES)  # tools/build.py: only these, for work side by side
  set(PVZRE_SOURCES ${PVZRE_FILES})
else()
  file(GLOB_RECURSE PVZRE_SOURCES CONFIGURE_DEPENDS src/pvzre/*.cpp src/pvzre/*.h)
  list(FILTER PVZRE_SOURCES EXCLUDE REGEX "/tables/(our|fill)_.*[.]cpp$")  # in the original's process its own tables of functions stay (framework/tables/own_table.h)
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
add_executable(library_check src/library_check/library_check.cpp src/pvzre/framework/guarded_memory.cpp src/pvzre/framework/library_own.cpp)
target_include_directories(library_check PRIVATE src src/pvzre)
target_compile_definitions(library_check PRIVATE PVZRE_OWN_PROGRAM _CRT_SECURE_NO_WARNINGS)
target_compile_options(library_check PRIVATE /W4 /wd4611 /arch:IA32 /fp:precise /permissive-)

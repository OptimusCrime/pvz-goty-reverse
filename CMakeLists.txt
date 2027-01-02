cmake_minimum_required(VERSION 3.25)
project(pvz LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)  # what joins the original, which has 32 bits
    include(cmake/Joined.cmake)
endif()

# Warnings and arithmetic for our own sources.
add_library(our_ways INTERFACE)
if(MSVC)
    # In 32 bits the x87 calculates as the original does it. In 64 bits there is no such switch (src/pvzre/real.h).
    target_compile_options(our_ways INTERFACE /MP4 /W4 /wd4201 /wd4324 /fp:precise /permissive- $<$<EQUAL:${CMAKE_SIZEOF_VOID_P},4>:/arch:IA32>)
    target_compile_definitions(our_ways INTERFACE NOMINMAX _CRT_SECURE_NO_WARNINGS)
else()
    # Every step of a calculation is rounded by itself, a letter has a sign on every processor, records are looked at through other views of them (src/pvzre/replace.h, Same),
    # and a function may be asked of an object that is not there, as in the original: its question for that must stay.
    target_compile_options(our_ways INTERFACE -Wall -Wno-unknown-pragmas -Wno-invalid-offsetof -Wno-tautological-undefined-compare -Wno-bitwise-op-parentheses
        -ffp-contract=off -fsigned-char -fno-strict-aliasing -fno-delete-null-pointer-checks)
endif()

# The program of its own and the check of the unpacking: with libraries that are fetched, so only when asked for.
option(PVZRE_LIBRARIES "build with png, jpeg, zlib and Tremor" OFF)
if(PVZRE_LIBRARIES)
    include(cmake/Libraries.cmake)
    include(cmake/OwnProgram.cmake)
endif()

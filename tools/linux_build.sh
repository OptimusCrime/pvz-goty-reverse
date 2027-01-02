#!/bin/bash
# Builds the program of its own with clang under WSL, in the home folder there (docs/portable_plan.md). From Windows:
#   MSYS_NO_PATHCONV=1 wsl -d Ubuntu -- bash tools/linux_build.sh [target] [most lines of errors]
# It downloads nothing: the libraries are those that the portable build on Windows has fetched (PVZRE_BUILD=portable python tools/build.py pvz), and CMake is kept from fetching.
# Large downloads in WSL may be what makes the Wi-Fi driver of this computer stop Windows. JOBS limits the work side by side.
set -e
here=$(cd "$(dirname "$0")/.." && pwd); place=~/pvz; fetched=$here/build/portable/_deps
mkdir -p $place/src $place/libraries
rsync -a --delete "$here"/{src,cmake,CMakeLists.txt,CMakePresets.json} $place/src/
own=()
for name in png zlib jpeg ogg tremor sdl openmpt; do
    [ -d "$fetched/$name-src" ] || { echo "$name is missing in $fetched: build the portable program on Windows first"; exit 1; }
    rsync -a --delete --exclude .git "$fetched/$name-src/" "$place/libraries/$name/"
    own+=("-DFETCHCONTENT_SOURCE_DIR_${name^^}=$place/libraries/$name")
done
cd $place
CC=clang CXX=clang++ cmake -S src -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DPVZRE_LIBRARIES=ON -DFETCHCONTENT_FULLY_DISCONNECTED=ON "${own[@]}" > cmake.txt 2>&1 || { tail -40 cmake.txt; exit 1; }
result=0; ninja -C build -j "${JOBS:-8}" -k 0 "${1:-pvz}" > build.txt 2>&1 || result=$?
grep -E "error:|undefined reference|warning:" build.txt | sed "s#$place/src/##" | sort | uniq -c | sort -rn | head -"${2:-60}" || true
tail -1 build.txt; exit $result

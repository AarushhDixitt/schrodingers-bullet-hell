#!/bin/bash
# Builds the game on Linux.   ./build.sh           for this PC, into build/
#                             ./build.sh windows   the Windows .exe, into build-windows/ (needs mingw-w64)
#                             ./build.sh android   the Android app, into build-android/release/ (what it needs: tools/android/build.sh)
#                             ./build.sh web       the browser version, into build-web/release/ (needs Emscripten: tools/web/build.sh)
#                             ./build.sh test-storm   one of the tests
#                             ./build.sh mac       on a Mac: the app, into build-mac/release/ (tools/mac/build.sh)
# SDL_LINUX and SDL_WINDOWS can point to folders with SDL already built; otherwise it is downloaded.
cd "$(dirname "$0")" || exit 1
[ "$1" = android ] && exec tools/android/build.sh
[ "$1" = web ] && exec tools/web/build.sh
[ "$1" = mac ] && exec tools/mac/build.sh
kind=linux; [ "$1" = windows ] && { kind=windows; shift; }
if [ $kind = windows ]; then dir=build-windows; flags="-DCMAKE_TOOLCHAIN_FILE=tools/cmake/windows.cmake ${SDL_WINDOWS:+-DSDL_DIR=$SDL_WINDOWS}"; else dir=build; flags="${SDL_LINUX:+-DSDL_DIR=$SDL_LINUX}"; fi
[ -f $dir/build.ninja ] || cmake -S . -B $dir -G Ninja -DCMAKE_BUILD_TYPE=Release $flags || exit 1
cmake --build $dir ${1:+--target "$1"}

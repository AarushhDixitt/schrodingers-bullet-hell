#!/bin/bash
# Makes the browser version, build-web/release/: a folder that any web server can hand out. Started by "./build.sh web".
# It needs Emscripten, which turns C++ into something a browser can run:
#   git clone https://github.com/emscripten-core/emsdk; emsdk/emsdk install latest; emsdk/emsdk activate latest; source emsdk/emsdk_env.sh
# SDL_WEB can point to a folder with SDL already built; otherwise it is downloaded.
set -e; cd "$(dirname "$0")/../.."
command -v emcmake > /dev/null || { echo "Emscripten is missing: source emsdk/emsdk_env.sh first"; exit 1; }
[ -f build-web/build.ninja ] || emcmake cmake -S . -B build-web -G Ninja -DCMAKE_BUILD_TYPE=Release ${SDL_WEB:+-DSDL_DIR=$SDL_WEB}
cmake --build build-web --target web sound
OUT=build-web/release; rm -rf $OUT; mkdir -p $OUT
cp build-web/game.js build-web/game.wasm build-web/sound.js build-web/sound.wasm tools/web/speaker.js tools/web/app.webmanifest $OUT/
cp -r tools/web/icons $OUT/
STAMP=$(cat $OUT/*.js $OUT/*.wasm | sha256sum | cut -c1-8) # the name of this build: other files, other name
sed "s/@STAMP@/$STAMP/g" tools/web/page.html > $OUT/index.html; sed "s/@STAMP@/$STAMP/g" tools/web/offline.js > $OUT/offline.js

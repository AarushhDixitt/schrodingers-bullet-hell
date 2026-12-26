#!/bin/bash
# Puts the finished Windows program and its data into one zip: tools/pack.sh <folder for the zip>. Build with ./build.sh windows first
set -e; cd "$(dirname "$0")/.."; out=$(realpath "$1"); v=$(sed -n 's/^project(.*VERSION \([0-9]*\.[0-9]*\)\..*/\1/p' CMakeLists.txt); [[ $v == 0.* ]] && name=SBH_NativeEdition-live-v$v || name=SBH_NativeEdition-v$v
work=$(mktemp -d); to=$work/SBH_NativeEdition; mkdir "$to"; cp build-windows/SchrodingersBulletHell.exe "$to/"; x86_64-w64-mingw32-strip "$to/SchrodingersBulletHell.exe"; cp -r data "$to/"
cat > "$to/README.txt" <<T
Schrödinger's Bullet Hell, Native Edition, $([[ $v == 0.* ]] && echo live )version $v

Unpack the whole folder, then start SchrodingersBulletHell.exe. It needs the data folder beside it.
Windows may warn about an unknown app: choose "More info", then "Run anyway".

Move WASD - Aim with the mouse - Split Space - Fold Q - Focus Shift - Sprint Alt - Pause Esc - Full screen F11

Your progress is kept in %APPDATA%\\SchrodingersBulletHell, so a newer version finds it again.
If something goes wrong, log.txt in that folder says what.
T
rm -f "$out/$name.zip"; (cd "$work" && zip -qr9 "$out/$name.zip" SBH_NativeEdition); rm -r "$work"; ls -la "$out/$name.zip"

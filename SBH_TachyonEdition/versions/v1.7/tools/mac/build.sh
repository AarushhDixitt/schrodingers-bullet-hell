#!/bin/bash
# Makes the Mac app, build-mac/release/SBH_TachyonEdition.dmg. Started by "./build.sh mac", on a Mac with Xcode (or its command
# line tools), CMake and Ninja. GitHub's Macs do it too: .github/workflows/mac.yml
#
# A .dmg is a disk in a file. It opens like a USB stick, and the player drags the app from it into Applications.
#   SBH_ARCHS   for which processors: "arm64;x86_64" is Apple's own and Intel's, in one app
set -e; cd "$(dirname "$0")/../.."
OUT=$PWD/build-mac; NAME="Schrödinger's Bullet Hell"; mkdir -p "$OUT/release"
[ -f "$OUT/build.ninja" ] || cmake -S . -B "$OUT" -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_OSX_ARCHITECTURES=${SBH_ARCHS:-arm64;x86_64}"
cmake --build "$OUT" --target SchrodingersBulletHell

rm -rf "$OUT/disk"; mkdir "$OUT/disk"; APP="$OUT/disk/$NAME.app"
ditto "$OUT/SchrodingersBulletHell.app" "$APP"; strip -x "$APP/Contents/MacOS/SchrodingersBulletHell"
codesign --force --sign - "$APP" # "-" is a signature without a name: Apple's chips run nothing that has none at all. A name would need Apple's developer program
codesign --verify --strict "$APP"
ln -s /Applications "$OUT/disk/Applications"; cp "mac/How to open it.txt" "$OUT/disk/"
for try in 1 2 3 4 5; do hdiutil create -quiet -ov -fs HFS+ -format UDZO -volname "$NAME" -srcfolder "$OUT/disk" "$OUT/release/SBH_TachyonEdition.dmg" && break; [ $try = 5 ] && exit 1; sleep 3; done # sometimes the system still has a hand on the files
ls -l "$OUT/release/SBH_TachyonEdition.dmg"; shasum -a 256 "$OUT/release/SBH_TachyonEdition.dmg"; lipo -archs "$APP/Contents/MacOS/SchrodingersBulletHell"

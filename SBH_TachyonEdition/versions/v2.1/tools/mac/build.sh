#!/bin/bash
# Makes the two Mac files in build-mac/release: SBH_TachyonEdition-Launcher.dmg, which is what players download, and
# SBH_TachyonEdition.dmg, the game alone, which the launcher fetches. Started by "./build.sh mac", on a Mac with Xcode (or its
# command line tools), CMake and Ninja. GitHub's Macs do it too: .github/workflows/mac.yml
#
# A .dmg is a disk in a file. It opens like a USB stick, and the player drags the app from it into Applications.
#   SBH_ARCHS   for which processors: "arm64;x86_64" is Apple's own and Intel's, in one app
set -e; cd "$(dirname "$0")/../.."
OUT=$PWD/build-mac; NAME="Schrödinger's Bullet Hell"; mkdir -p "$OUT/release"
[ -f "$OUT/build.ninja" ] || cmake -S . -B "$OUT" -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_OSX_ARCHITECTURES=${SBH_ARCHS:-arm64;x86_64}"
cmake --build "$OUT" --target SchrodingersBulletHell Launcher

pack() { # which app from the build folder, the text beside it, and the name of the .dmg
  local disk=$OUT/disk file=$OUT/release/$3 app; rm -rf "$disk"; mkdir "$disk"; app="$disk/$NAME.app"
  ditto "$OUT/$1.app" "$app"; strip -x "$app/Contents/MacOS/$1"
  codesign --force --sign - "$app" # "-" is a signature without a name: Apple's chips run nothing that has none at all. A name would need Apple's developer program
  codesign --verify --strict "$app"; lipo -archs "$app/Contents/MacOS/$1"
  ln -s /Applications "$disk/Applications"; cp "$2" "$disk/How to open it.txt"
  for try in 1 2 3 4 5; do hdiutil create -quiet -ov -fs HFS+ -format UDZO -volname "$NAME" -srcfolder "$disk" "$file" && break; [ $try = 5 ] && exit 1; sleep 3; done # sometimes the system still has a hand on the files
  echo "$(shasum -a 256 "$file" | cut -c1-64) $(stat -f %z "$file")" > "$file.sha256" # its fingerprint and size, for the launcher (mine() in launcher/shelf.cpp)
}
pack SchrodingersBulletHell "mac/How to open it.txt" SBH_TachyonEdition.dmg
pack Launcher "mac/How to open the launcher.txt" SBH_TachyonEdition-Launcher.dmg
ls -l "$OUT/release"; cat "$OUT/release"/*.sha256

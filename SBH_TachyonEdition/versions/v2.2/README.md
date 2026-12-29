# Tachyon Edition 2.2: the source

How to install and play is in [the main README](../../README.md). This page is about the code.

## Building it yourself

**On Windows:** install [Visual Studio](https://visualstudio.microsoft.com/) with "Desktop development with C++"
(it brings CMake along). Then double-click `build.bat`. The first time it downloads SDL, which takes a few minutes.
The game is then in `build\Release\`. The launcher is beside it as `Launcher.exe`. `build.bat release` also makes the zip and the installer, in `build\release\`.

**On Linux:** `./build.sh` makes a Linux program in `build/`. `./build.sh windows release` makes the Windows zip and
installer in `build-windows/release/` (needs `mingw-w64`). For the Linux program, SDL needs the X11 or Wayland developer packages of your Linux.

**For Android:** `./build.sh android` on Linux makes `build-android/release/SBH_TachyonEdition.apk`. It needs Java and Android's own tools, and
[`tools/android/build.sh`](tools/android/build.sh) says which ones and what each step does. Android only accepts an update that is signed with the same key
as the version before, so an app you build yourself can't be installed over a downloaded one.

**For a Mac:** `./build.sh mac` on a Mac makes `SBH_TachyonEdition-Launcher.dmg` and `SBH_TachyonEdition.dmg`, the game alone, in `build-mac/release/`. It needs Xcode, CMake and Ninja (`brew install cmake ninja`).
Without a Mac, GitHub can do it: [`mac.yml`](../../../.github/workflows/mac.yml) builds both on one of GitHub's Macs, tries them there and takes pictures. In a copy
of this repository, open Actions, "Mac app", "Run workflow".

**For a browser:** `./build.sh web` on Linux makes `build-web/release/`, a folder for any web server. It needs Emscripten, and
[`tools/web/build.sh`](tools/web/build.sh) says how to get it. The copy that people play is in [`../../play/`](../../play/).

Many things can be changed without building: the numbers, texts and looks in `data/` are read when the game starts.

## What is where

| Folder | What it holds |
|---|---|
| `src/` | the game. [HOW-IT-WORKS.md](HOW-IT-WORKS.md) is a tour through it |
| `data/` | numbers of enemies, bosses and laws, all texts, drawings, fonts, music, sounds |
| `launcher/` | the small window that opens first: it starts the game and fetches new and old versions |
| `android/` | what only the Android app has: its description for the phone, the icon, and a little Java |
| `mac/` | what only the Mac has: the descriptions of its two apps, the icon, and the notes on how to open them |
| `src/web/`, `tools/web/` | what only the browser version has: its sound, which runs beside the game, and the page around it |
| `installer/` | the installer and the icon |
| `tests/` | small programs that try out parts of the game |
| `tools/` | scripts that carry data over from `v6/` and compare the two versions |
| `libs/` | `dr_mp3.h`, which reads mp3 files |

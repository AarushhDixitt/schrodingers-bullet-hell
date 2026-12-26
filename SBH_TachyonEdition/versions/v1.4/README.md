# Tachyon Edition 1.4: the source

How to install and play is in [the main README](../../README.md). This page is about the code.

## Building it yourself

**On Windows:** install [Visual Studio](https://visualstudio.microsoft.com/) with "Desktop development with C++"
(it brings CMake along). Then double-click `build.bat`. The first time it downloads SDL, which takes a few minutes.
The game is then in `build\Release\`. The launcher is beside it as `Launcher.exe`. `build.bat release` also makes the zip and the installer, in `build\release\`.

**On Linux:** `./build.sh` makes a Linux program in `build/`. `./build.sh windows release` makes the Windows zip and
installer in `build-windows/release/` (needs `mingw-w64`). For the Linux program, SDL needs the X11 or Wayland developer packages of your Linux.

Many things can be changed without building: the numbers, texts and looks in `data/` are read when the game starts.

## What is where

| Folder | What it holds |
|---|---|
| `src/` | the game. [HOW-IT-WORKS.md](HOW-IT-WORKS.md) is a tour through it |
| `data/` | numbers of enemies, bosses and laws, all texts, drawings, fonts, music, sounds |
| `launcher/` | the small window that opens first: it starts the game and fetches new and old versions |
| `installer/` | the installer and the icon |
| `tests/` | small programs that try out parts of the game |
| `tools/` | scripts that carry data over from `v6/` and compare the two versions |
| `libs/` | `dr_mp3.h`, which reads mp3 files |

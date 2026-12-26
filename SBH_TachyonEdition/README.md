# Schrödinger's Bullet Hell: Tachyon Edition

The game as a Windows program, written in C++. Same rules, looks, music and saves as version 6 of the web game (the Cloud
Edition), without a browser in between. Built on Carbon Lattice.

Why Tachyon? In physics c is the speed of light, so C++ is a little more than that. A tachyon is a particle that is faster than
light.

![The title page: an arXiv paper with the game running in Figure 1](docs/title.jpg)

What changed in each version is in [VERSIONS.md](VERSIONS.md).

## Playing

Both downloads are on the [Releases page](https://github.com/AarushhDixitt/schrodingers-bullet-hell/releases/latest).

- **Installer:** `SBH_TachyonEdition-setup.exe`. Choose a folder, get a shortcut on the desktop and in the Start menu.
  It needs no internet. If you choose a protected folder such as Program Files, Windows asks for your permission. To remove the game: Windows Settings, Apps.
- **Zip:** `SBH_TachyonEdition.zip`. Unpack it anywhere and start `SchrodingersBulletHell.exe`.
- **From the terminal:** paste this into PowerShell. It downloads the newest version and installs it straight away, with the usual folder and shortcuts.

```powershell
irm https://raw.githubusercontent.com/AarushhDixitt/schrodingers-bullet-hell/main/SBH_TachyonEdition/install.ps1 | iex
```

To update, run a newer installer or the same command again. Your progress stays.

Windows may warn about an unknown app, because the program isn't signed: "More info", then "Run anyway".

Progress is kept in `%APPDATA%\SchrodingersBulletHell`. To bring it over from the web version: Settings, Save, Export
there, then Import here. It works the other way round too. The codes start with `QCAT5-`, so the web version has to be new enough to write those.

It needs 64-bit Windows 10 or 11 and a graphics card with OpenGL 3.3 (nearly every one since 2010). F3 shows how fast it runs;
Settings, Display has the quality.

## Building it yourself

**On Windows:** install [Visual Studio](https://visualstudio.microsoft.com/) with "Desktop development with C++"
(it brings CMake along). Then double-click `build.bat`. The first time it downloads SDL, which takes a few minutes.
The game is then in `build\Release\`. `build.bat release` also makes the zip and the installer, in `build\release\`.

**On Linux:** `./build.sh` makes a Linux program in `build/`. `./build.sh windows release` makes the Windows zip and
installer in `build-windows/release/` (needs `mingw-w64`). For the Linux program, SDL needs the X11 or Wayland developer packages of your Linux.

Many things can be changed without building: the numbers, texts and looks in `data/` are read when the game starts.

## What is where

| Folder | What it holds |
|---|---|
| `src/` | the game. [HOW-IT-WORKS.md](HOW-IT-WORKS.md) is a tour through it |
| `data/` | numbers of enemies, bosses and laws, all texts, drawings, fonts, music, sounds |
| `install.ps1` | what the terminal command runs |
| `docs/` | the picture on this page |
| `installer/` | the installer and the icon |
| `tests/` | small programs that try out parts of the game |
| `tools/` | scripts that carry data over from `v6/` and compare the two versions |
| `libs/` | `dr_mp3.h`, which reads mp3 files |

## Made with

[SDL 3](https://libsdl.org) (window, keyboard, controller, loudspeakers; zlib licence) and
[dr_mp3](https://github.com/mackron/dr_libs) by David Reid (public domain or MIT-0). Everything else, from drawing to the
music player, is Carbon Lattice, the engine written for this game.

Fonts: STIX Two, Playfair Display, Chakra Petch, Martian Mono, Caveat, Reenie Beanie, all under the SIL Open Font License
(`data/fonts/licence-*.txt`). Instruments: VSCO 2 Community Edition (CC0) and Fluid R3 by Frank Wen (MIT,
`data/sound/orchestra/`). All recordings and their makers are in the game: References, Credits.

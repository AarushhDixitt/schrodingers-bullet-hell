# Schrödinger's Bullet Hell: Tachyon Edition

The game as a Windows program, written in C++. Same rules, looks, music and saves as version 6 of the web game (the Cloud
Edition), without a browser in between. Built on Carbon Lattice.

Why Tachyon? In physics c is the speed of light, so C++ is a little more than that. A tachyon is a particle that is faster than
light.

![The title page: an arXiv paper with the game running in Figure 1](docs/title.jpg)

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

## Versions and source code

Every version has its whole source in a folder of its own, so that you can compare them or build an old one.

| Folder | Version |
|---|---|
| [`versions/v1.2/`](versions/v1.2/README.md) | the newest: nothing cut off, eleven kinds of tape in the lab notes |
| [`versions/v1.1/`](versions/v1.1/README.md) | a way out, red confirm buttons, new save codes, bug fixes |
| [`versions/v1.0/`](versions/v1.0/README.md) | the first finished version, with an installer |
| `versions/v0.9/` | a test version: checked against Cloud Edition, and much faster |
| `versions/v0.8/` | a test version: the first with every page. 0.8 and 0.9 were still called Native Edition |

[VERSIONS.md](VERSIONS.md) says what changed in each. To study the code, begin with the tour,
[HOW-IT-WORKS.md](versions/v1.2/HOW-IT-WORKS.md). To build the game, see [the README of v1.2](versions/v1.2/README.md).

`install.ps1` is what the terminal command runs, and `docs/` has the picture on this page.

## Made with

[SDL 3](https://libsdl.org) (window, keyboard, controller, loudspeakers; zlib licence) and
[dr_mp3](https://github.com/mackron/dr_libs) by David Reid (public domain or MIT-0). Everything else, from drawing to the
music player, is Carbon Lattice, the engine written for this game.

Fonts: STIX Two, Playfair Display, Chakra Petch, Martian Mono, Caveat, Reenie Beanie, all under the SIL Open Font License
(`versions/v1.2/data/fonts/licence-*.txt`). Instruments: VSCO 2 Community Edition (CC0) and Fluid R3 by Frank Wen (MIT,
`versions/v1.2/data/sound/orchestra/`). All recordings and their makers are in the game: References, Credits.

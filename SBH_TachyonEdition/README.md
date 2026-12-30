# Schrödinger's Bullet Hell: Tachyon Edition

The game as a Windows program, a Mac app, an Android app and a page for iPhones and iPads, written in C++. Same rules, looks, music and saves as version 6 of
the web game (the Cloud Edition). Built on Carbon Lattice.

Why Tachyon? In physics c is the speed of light, so C++ is a little more than that. A tachyon is a particle that is faster than
light.

![The title page: an arXiv paper with the game running in Figure 1](docs/title.jpg)

## Playing

| Your device | What to get |
|---|---|
| Windows 10 or 11 | [the installer](https://github.com/AarushhDixitt/schrodingers-bullet-hell/releases/latest/download/SBH_TachyonEdition-Installer.exe) |
| Android 8 or newer | [the app](https://github.com/AarushhDixitt/schrodingers-bullet-hell/releases/latest/download/SBH_TachyonEdition.apk) |
| Mac with macOS 11 or newer | [the launcher](https://github.com/AarushhDixitt/schrodingers-bullet-hell/releases/latest/download/SBH_TachyonEdition-Launcher.dmg) |
| iPhone, iPad, anything else | [play in the browser](https://aarushhdixitt.github.io/schrodingers-bullet-hell/SBH_TachyonEdition/play/) |

All downloads, also the older versions, are on the [Releases page](https://github.com/AarushhDixitt/schrodingers-bullet-hell/releases/latest).

- **Installer:** `SBH_TachyonEdition-Installer.exe`, 2 MB. It downloads the launcher and the newest version of the game (about 14 MB) into the folder you choose, with a shortcut on the desktop and in
  the Start menu. After that you don't need it any more: the shortcut opens the launcher, PLAY starts the game, and the launcher gets every new version. If you choose a protected folder such as Program Files, Windows asks for your permission. To remove the game: Windows Settings, Apps.
- **Zip:** `SBH_TachyonEdition.zip`, the game without the launcher, also for a PC without internet. Unpack it anywhere and start `SchrodingersBulletHell.exe`.
- **From the terminal:** paste this into PowerShell. It downloads the newest version and installs it straight away, with the usual folder and shortcuts.

```powershell
irm https://raw.githubusercontent.com/AarushhDixitt/schrodingers-bullet-hell/main/SBH_TachyonEdition/install.ps1 | iex
```

### On an Android phone

`SBH_TachyonEdition.apk`, on the same page. Open it on the phone and allow your browser to install apps when Android asks. It needs Android 8 or newer.
A new version is installed over the old one, and your progress stays. To bring progress over from the PC or the web game, use the save code in the settings.

### On a Mac

`SBH_TachyonEdition-Launcher.dmg`, on the same page. It runs on Apple's own chips and on Intel, with macOS 11 or newer.

1. Open it and drag the launcher onto the Applications folder beside it.
2. Open it from Applications. The first time, macOS says that it can't check it, because the game isn't registered with Apple. Choose "Done".
3. Open System Settings, Privacy & Security, scroll down, and click "Open Anyway" beside the game's name. The button is there for about an hour.
4. Press INSTALL. The launcher downloads the game (about 12 MB), and PLAY starts it.

"Open Anyway" is only for the launcher, and only once. From then on the launcher gets every new version, of the game and of itself. The game goes into
`~/Library/Application Support/SchrodingersBulletHell`, beside your progress, unless you press "Change" before the first download. Sprint is on Option.
If you had the game from before, the launcher takes its place in Applications, and your progress stays.

`SBH_TachyonEdition.dmg` is the game alone, for a Mac without internet.
If you would rather not install anything, the browser version below works on a Mac too.

### On an iPhone or iPad

Open [aarushhdixitt.github.io/schrodingers-bullet-hell/SBH_TachyonEdition/play/](https://aarushhdixitt.github.io/schrodingers-bullet-hell/SBH_TachyonEdition/play/) in Safari and tap "Tap to start". It is the same C++ game, turned into
something a browser can run (WebAssembly). To play it like an app: Share, "Add to Home Screen". After the first
time it also starts without a connection. It works in Chrome, Edge and Firefox too.

It keeps its own progress in the browser. The app on the Home Screen has its own as well, so use a save code to bring yours along: Settings, Save.
Browsers can't make an iPhone vibrate, so there the game doesn't buzz.

### The launcher

![The launcher: a small window with a card, a PLAY button and a neon cat coming out of a box](docs/launcher.jpg)

It looks for a new version each time it opens and installs it with one click. Under "Submission history" are the older versions, which you
can install next to the new one. Each version has its own progress, and an update takes yours along. The launcher also shows today's daily and your best result. Behind the gear are copies of your progress,
a repair for damaged files, and a switch to skip the launcher and go straight to the game.

The only thing it asks the internet for is this repository's list of versions, [`versions.json`](versions.json), and the downloads. It sends nothing about you.

If the launcher can't update, run a newer download or the same command again. Your progress comes along either way.

Windows may warn about an unknown app, because the program isn't signed: "More info", then "Run anyway".

Progress is kept in `%APPDATA%\SchrodingersBulletHell`. To bring it over from the web version: Settings, Save, Export
there, then Import here. It works the other way round too. The codes start with `QCAT5-`, so the web version has to be new enough to write those.

It needs 64-bit Windows 10 or 11 and a graphics card with OpenGL 3.3 (nearly every one since 2010). F3 shows how fast it runs;
Settings, Display has the quality.

## Versions and source code

Every version has its whole source in a folder of its own, so that you can compare them or build an old one.

| Folder | Version |
|---|---|
| [`versions/v2.3/`](versions/v2.3/README.md) | the newest: real weights, three suns that follow Newton, clearer boss fights |
| [`versions/v2.2/`](versions/v2.2/README.md) | signs in the fights, a new tutorial, black holes that merge by themselves, a paper about every run |
| [`versions/v2.1/`](versions/v2.1/README.md) | the launcher for Mac |
| [`versions/v2.0/`](versions/v2.0/README.md) | black holes from Einstein's equations, more cheats in the Laboratory, a much smaller installer |
| [`versions/v1.7/`](versions/v1.7/README.md) | a Mac app, and a button in the launcher that looks for new versions |
| [`versions/v1.6/`](versions/v1.6/README.md) | in the browser too, a new title page, working links |
| [`versions/v1.5/`](versions/v1.5/README.md) | the Android app, and a clearer panel for Superdeterminism |
| [`versions/v1.4/`](versions/v1.4/README.md) | a darker box for the older versions in the launcher |
| [`versions/v1.3/`](versions/v1.3/README.md) | the launcher |
| [`versions/v1.2/`](versions/v1.2/README.md) | nothing cut off, eleven kinds of tape in the lab notes |
| [`versions/v1.1/`](versions/v1.1/README.md) | a way out, red confirm buttons, new save codes, bug fixes |
| [`versions/v1.0/`](versions/v1.0/README.md) | the first finished version, with an installer |
| `versions/v0.9/` | a test version: checked against Cloud Edition, and much faster |
| `versions/v0.8/` | a test version: the first with every page. 0.8 and 0.9 were still called Native Edition |

[VERSIONS.md](VERSIONS.md) says what changed in each. To study the code, begin with the tour,
[HOW-IT-WORKS.md](versions/v2.3/HOW-IT-WORKS.md). To build the game, see [the README of v2.3](versions/v2.3/README.md).

`install.ps1` is what the terminal command runs, `versions.json` is the list the launcher reads (made by `versions/v2.3/tools/versions.py`), `play/` is the browser version (made by `./build.sh web`), and `docs/` has the pictures on this page.

## Made with

[SDL 3](https://libsdl.org) (window, keyboard, controller, loudspeakers; zlib licence) and
[dr_mp3](https://github.com/mackron/dr_libs) by David Reid (public domain or MIT-0). Everything else, from drawing to the
music player, is Carbon Lattice, the engine written for this game.

Fonts: STIX Two, Playfair Display, Chakra Petch, Martian Mono, Caveat, Reenie Beanie, all under the SIL Open Font License
(`versions/v2.3/data/fonts/licence-*.txt`). Instruments: VSCO 2 Community Edition (CC0) and Fluid R3 by Frank Wen (MIT,
`versions/v2.3/data/sound/orchestra/`). All recordings and their makers are in the game: References, Credits.

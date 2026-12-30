# How it works

A tour for reading the code. Every file starts with a few lines about what it's for, so this page only shows how the
pieces fit together and where to begin.

All the engines together are called **Carbon Lattice**. Carbon atoms locked in a lattice are what a diamond is, and the C hints at
C++. In the picture of the building below, everything from `core/` up to `page/`, without `game/` and `meta/`, is Carbon Lattice.
The rest is this one game.

## Four words

- **Engine:** a part that can do one job for anybody. The sound engine plays any song; it doesn't know what a cat is.
- **Framework:** a half-finished thing with holes to fill. The boss framework runs the fight; a new boss only fills in its attacks.
- **Pipeline:** steps that always come in the same order, each using what the last one made.
- **Module:** a folder or file with one job and a short list of what others may ask of it. That list is its `.h` file; how it's
  done is in the `.cpp` file with the same name. Read the `.h` first.

## The floors of the building

Each floor uses only the ones below it.

```
screens/   the menus: title, settings, lab notes, cabinet ...
page/      page engine: boxes, text and buttons from data/pages (like a tiny browser)
meta/      what stays between runs: save, medals, grants, publications, daily run
game/      the rules: cat, waves, enemies, bosses, laws, HUD
space/     bullets, black holes, mass, the grid, particles
look/      colours, cats, drawings that are painted once and reused
sound/     sound engine, music player, orchestra
draw/      drawing engine: shapes and letters to triangles to the graphics card
platform/  window, clock, keyboard, controller, touch (through SDL); phone and buzz: what only a phone or a browser can do
web/       only in the browser: the sound is a program of its own there, and the game sends it orders
core/      maths, colours, dice, files, JSON, events
```

## One picture, from key press to screen

`src/main.cpp` does this 60 or more times a second:

1. **Hands** (`platform/input`): keys, mouse and controller become a `Steering`: which way, aim where, split or not.
2. **Rules** (`Game::frame` in `game/game.cpp`): the time since the last picture is cut into steps of at most 1/120 of a
   second, and `Game::step` moves the world once for each. `step` is the best page to read first. In about 15 lines it shows
   the order of everything: cats, laws, black holes, enemies, bullets, hits.
3. **Drawing** (`game/scene.cpp`): grid, holes, bullets, enemies, cats. Nothing is sent to the graphics card yet; it's
   collected as triangles (`draw/gpu`).
4. **After-effects** (`draw/post`): glow, flashes, colour shifts.
5. **HUD and menus** (`game/hud`, `page`) on top.
6. The whole pile goes to the graphics card in a handful of calls.

Why small steps? A bullet that flies fast could otherwise jump right through a cat on a slow PC. And the game plays the same
at 60, 144 or 30 pictures a second.

## Why it's fast

- Bullets, particles and triangles lie in long rows, packed, and are reused when they're gone. Nothing is asked from Windows
  in the middle of a fight.
- To find out what a bullet touches, the arena is divided into squares, and only the enemies in the same square are looked at.
- Glows, cats and letters are painted once into one big picture (the atlas, `draw/atlas`). Drawing one is then two triangles.
- The code that runs thousands of times a second is plain. The flexible, comfortable code is where things happen once.

Try it: `SchrodingersBulletHell --speedtest` plays nine busy scenes and writes `speed.txt` into the save folder.

## The engines

| Engine | Where | In one line |
|---|---|---|
| Drawing | `draw/canvas.h`, `gpu`, `soft`, `raster` | a browser-like canvas with two painters: one for the graphics card, one exact one for sprites |
| Pages | `page/` | reads a small part of HTML and CSS, works out where everything goes |
| Sound | `sound/mixer`, `dsp`, `reverb` | up to 400 voices, rooms made of real echoes |
| Music | `sound/score`, `player`, `orchestra` | plays scores from `data/sound/scores`; more instruments join when it gets dangerous |
| Mass and gravity | `space/gravity`, `mass`, `holes`, `inspiral`, `fields` | everything has a mass, and every pull goes through one place |
| Particles | `space/particles` | sparks, rings and debris, up to a few thousand |

## The frameworks: adding something

**An enemy.** Give it a row in `data/enemies.json`: size, health, speed, how it moves, what it fires. If it should do something
special, hang a function onto that row in one of the files in `game/enemies/`:

```cpp
edit("proton").draw = [](Enemy& e, Canvas& c, double x, double y) { ... };
```

**A boss** is a class in `game/bosses/`, made of a `think` (how it moves) and moves, which are dealt out like cards. How long
each lasts and how often it fires is in `data/bosses.json`. The comment on top of `bosses/kit.h` explains it with an example.

**A law of physics** is a small class in `game/laws/`. It fills in only what it changes: `update` for every step,
`onAdd` when an enemy arrives, `onKill` when one dies, `drawUnder` to paint something. Name, equation and explanation are in
`data/laws.json`.

**A page** is a piece of `data/pages/`, and its buttons are filled in by a file in `screens/`. `style.css` comes from the web version;
`own.css` holds what only this edition has. The box that opens at the start is no page: `screens/boot.cpp` draws it.
The revision history is `data/text/history.json`.

The laboratory finds new enemies and laws by itself.

## The launcher

`launcher/` is a second program. It uses the page engine for its own page, `launcher/data/pages/launcher.html`, so it's also a small
example of how to build something new with Carbon Lattice. Behind the page is the picture of the version picker, drawn by the
graphics card (`cat.glsl`).

Every version of the game has a folder of its own, `versions/1.3/`, so that they never mix. Which versions
exist is in [`versions.json`](../../versions.json) on GitHub, and the launcher reads it each time it opens:

1. It fetches the zip of a version (`net.cpp`) and works out its fingerprint, SHA-256 (`sum.cpp`). If that isn't the one in the list,
   the zip is thrown away.
2. It unpacks everything into `versions/1.4.part/`. When all of it is there, the folder gets its real name. So half a version can
   never be started (`shelf.cpp`).
3. The new files go into `installed.txt`, so that the uninstaller finds them.

Downloads run beside the window. When one is finished, it leaves a note with `tasks::later`, and the window picks that up at its
next picture. That way two parts of the program never touch the same list at once.

If the launcher itself is out of date, it fetches the new installer instead, starts it and closes. The installer
(`installer/work.cpp`) waits for that, swaps the files and opens the launcher again.

On a Mac there is no installer. The launcher is an app that the player drags into Applications, and each version is a `.dmg`, a disk in
a file with the game on it. `fromDisk()` in `shelf.cpp` opens that disk, copies the app out and checks its signature. For a new
launcher, `update()` in `system.cpp` leaves a small script behind, which swaps the app once the old one has closed. GitHub's Macs only
make the `.dmg` files after a version is out, so the list doesn't know their fingerprints. They are in a small file beside each one,
`.dmg.sha256`. `tools/mac/pretend.sh` tries all of this on Linux, `tools/mac/try-launcher.sh` on a real Mac.

The Windows installer itself is small, because it brings nothing along. It reads the same list, downloads the launcher and the newest version
of the game (it shares `shelf.cpp` with the launcher), checks both fingerprints, and only then puts anything into the folder you chose.
A copy of it stays there as `Uninstall.exe`.

Each version has its own progress, but all of them look for it in the same place. So before a version starts, `saves.cpp` puts that
version's progress there and stores the other one in `progress/1.2/`. Only an update gets a copy of the newest progress.

## Events: how the parts talk

When a cat is hit, the rules only say so: `events::send(...)`. Who cares, listens: the sound plays, the lab notes write it
down, medals are counted, the controller shakes. The rules don't know any of them, so each can be changed alone.
The things that can be said are in `game/say.h`.

A note at the edge of the screen (`note(...)`) never comes in the middle of a fight. It waits until `Game::calm()` says that there is a
moment to read, and what has waited comes together (`nextSlip` in `screens/screens.cpp`). `screens::toast` is for answers to a press and doesn't wait.

## Two kinds of dice

`rnd()` belongs to the rules. In a daily run it starts from the date, so everybody meets the same run. `looks()` is for things
that only look nice, like sparks. If a spark used the first kind, the daily run would be different for everyone.

## Laws of the house

- The rules use `double` (exact, like the web version). Things that exist by the thousand use `float` (half the memory).
- Numbers for tuning and all texts belong into `data/`, not into the code.
- A comment says why. What it does should be readable from the names.
- One line is one thought. Lines may be long.

## Checking that it still works

`./build.sh test-monkey` builds a test into `build/` (on Windows: `cmake --build build --config Release --target test-monkey`).

| Test | What it does |
|---|---|
| `test-monkey 1 9000` | presses everything at random; finds crashes |
| `test-numbers` with `tools/compare/numbers.mjs` | are the waves, enemies and prices the same as in v6? |
| `test-codes tools/compare/codes.json`, and with `node tools/compare/codes.mjs` | does this edition write and read the same save codes as the web version? How a code is made: `meta/codes.cpp` |
| `test-clearer`, with a folder for pictures | the Observer’s first gaze, notes that wait, auto-aim on the Local Realist, the corners around the cat a fold lands on |
| `test-signs`, with a folder for pictures | do the signs keep their word: are the bullets at their dot when the ring closes? |
| `test-paper`, with a folder for pictures | does every kind of run get whole sentences in its paper and its obituary, and does the page fit? |
| `test-labcode` | does every Laboratory setup come back out of its code, and is a wrong letter noticed? |
| `test-newrules` | the logical qubit, timed folds, earned rerolls and specialisations: do they do what their texts say, and are they saved with a run? |
| `test-rules` | small experiments, each of them once a mistake: what killed you, wormholes, two laws at once ... |
| `test-gravity` | do the equations of gravity give what they should? And does one cat get away from every hole? |
| `test-mergers` | do black holes that circle each other become one, as the equations say, with time to fold? |
| `test-suns` | do the suns of the Three-Body Problem follow Newton, and are its attacks fair? |
| `test-tutorial` | can the tutorial be played to the end, on a computer and on a phone held either way? |
| `test-balance 3 1 40` | an autopilot plays all waves three times and writes down how it went |
| `test-launcher` | installing, repairing and removing versions in a folder made for the test |
| `test-storm` | the drawing engine with far more than the game ever has |
| `test-tune` | plays songs and effects into .wav files |

## Where to begin

1. `src/main.cpp`: short, and shows the whole order.
2. `Game::step` in `src/game/game.cpp`.
3. `src/game/laws/matter.cpp`: many small classes, each one an idea from physics. The friendliest place to change something.
4. `data/config.json`: change a number, start the game, see what happens.
5. `src/space/mass.h`, then one boss, for example `src/game/bosses/slit.cpp`.

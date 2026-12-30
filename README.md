# Schrödinger's Bullet Hell

A twin-stick bullet hell where you play a cat in quantum superposition. Split into many copies, fold back into one, and survive being measured: every bullet that touches you is a measurement, and whether you live follows the Born rule.

There are two editions of the same game, with the same rules and numbers. Save codes work in both.

| Edition | Where it runs | How to play |
|---|---|---|
| **Cloud Edition**, written in JavaScript | any browser, also on phones | https://aarushhdixitt.github.io/schrodingers-bullet-hell/ (it can be installed as an app from there), or open `index.html` (or any `vN/index.html`) in a browser. Each version is one file; there is nothing to install. |
| **Tachyon Edition**, written in C++ | Windows 10 and 11, macOS 11 and newer, Android 8 and newer, and browsers on iPhone, iPad and any computer | in the browser: https://aarushhdixitt.github.io/schrodingers-bullet-hell/SBH_TachyonEdition/play/ (add it to the Home Screen to play it like an app). As a program: the Windows launcher, the zip, the Mac app or the Android app on the [Releases page](https://github.com/AarushhDixitt/schrodingers-bullet-hell/releases/latest), or one command in the terminal. More in [`SBH_TachyonEdition/`](SBH_TachyonEdition/README.md) |

> **I did not make this.** The game was written by Claude (Anthropic's AI) in conversation with me. I designed, suggested ideas and played it; Claude wrote the code, the art, the music, the physics notes and the text. I'm sharing it so people can play it.

## Versions of Cloud Edition

Tachyon Edition has [its own list](SBH_TachyonEdition/VERSIONS.md).

| Folder | What changed |
|---|---|
| `v1/` | The first version: a cat in a box, splitting and folding, one arena. |
| `v2/` | Bosses, discoveries, a grant office and the paper-style title screen. |
| `v3/` | Six difficulties, elites, space weather, sized black holes, more laws of physics, interpretations of quantum mechanics, medals, touch controls. |
| `v4/` | A tenth experiment on nonlocality ending in a Bell-test boss, realistic black hole masses and mergers, entangled enemies, sprinting, a Research Programme mode with branching maps, Lab Notes (a notebook of everything you observe, with the real physics behind it), and a lineage of named cats. |
| `v5/` | A clearer HUD in fights, a camera that keeps the boss in view, Undergrad as the starting difficulty, the Research programme open after your first boss. A daily experiment (one seeded run a day, the same for everyone; `v5/?daily` opens it), an installable offline app, link previews and phone sharing. Also less reading, more playing: one announcer in the middle of the screen at a time, short wave cards, a control strip and power-up tray, a tutorial you play instead of read, hints only when a move would help, a pause panel that explains what is happening, a death report (which bullet, which cat, what odds), veteran cards and family trees, tagged footnotes, photo-mode image saving, and safer save import with undo. December 2026 added a short boot animation (a box opens, two cats become one), vibration and a click for every control, a drag-and-pinch Apparatus layout for moving the touch buttons and HUD, settings laid out as a lab notebook, a new title theme with a calmer sound mix, and wave cards that hold the run still while you read them. The last updates to v5 brought a one-page title screen with a live Figure 1, runs you can continue, black holes that pull by mass, 26 new cats, new trails and palettes, recorded sounds and real meows, and orchestral music for every chapter and boss. |
| `v6/` | The latest, now called Cloud Edition. It starts from the finished v5, and everything new goes here: a fifth interpretation (Superdeterminism), discoveries with a price, and veteran cats that are each good at one thing. The version picker, its Daily button and the installable app open it, and apps installed as v5 offer to update (`v6/?daily` opens the daily). |

`v1/` is the game file only; its source wasn't kept separately. `v2/`–`v6/` each have `index.html` (the game) and `source/` (how it's built).

## How it fits together

Both editions are built from the same parts. Under each part: where it is in Cloud Edition (JS, in `v6/source/src/js/`) and in Tachyon Edition (C++, in `src/` of its newest version). A step is at most 1/120 of a second, so the game plays the same at any frame rate, and save codes carry progress from one edition to the other.

Each edition has a guide to its code: [Cloud Edition](v6/source/HOW-IT-WORKS.md), [Tachyon Edition](SBH_TachyonEdition/versions/v2.2/HOW-IT-WORKS.md).

```mermaid
flowchart TD
  picker(["<b>Version picker</b><br/>index.html"])
  picker -->|play| cloud["<b>Cloud Edition</b><br/>JavaScript, in v6/<br/>any browser"]
  picker -->|play or download| tachyon["<b>Tachyon Edition</b><br/>C++, SBH_TachyonEdition/<br/>browser, PC, Mac, Android"]
  cloud --> game
  tachyon --> game

  subgraph game["Inside both editions"]
    direction TB
    menus["<b>Menus and Lab Notes</b><br/>JS: screens/<br/>C++: screens/, page/"]
    save[("<b>Save</b><br/>JS and C++: meta/")]
    controls["<b>Controls</b><br/>JS: input/<br/>C++: platform/input"]
    loop["<b>Game loop</b><br/>JS: game/12_game<br/>C++: game/game"]
    rules["<b>Waves, suspended laws</b><br/>JS and C++: game/"]
    space["<b>Black holes, gravity</b><br/>JS and C++: space/"]
    world["<b>Cats, enemies, bosses</b><br/>JS and C++: game/"]
    draw["<b>Drawing, glow, lensing</b><br/>JS: draw/<br/>C++: game/scene, draw/"]
    sound["<b>Sound, orchestra</b><br/>JS and C++: sound/"]

    menus <-->|medals, settings, runs| save
    menus -->|start a run| loop
    controls -->|steer, aim, split, fold| loop
    loop -->|every step| rules
    loop -->|every step| space
    rules -->|new enemies and rules| world
    space -->|pull, bend, swallow| world
    loop -->|every picture| draw
    world -->|what to draw| draw
    world -->|hits, shots, music| sound
  end

  classDef door fill:#2a0f2e,stroke:#ff3fb4,color:#ffffff
  classDef js fill:#0f3a4a,stroke:#4cf2ff,color:#ffffff
  classDef cpp fill:#4a3a08,stroke:#ffcf4a,color:#ffffff
  classDef part fill:#1d1a3a,stroke:#a78bfa,color:#ffffff
  class picker door
  class cloud js
  class tachyon cpp
  class menus,save,controls,loop,rules,space,world,draw,sound part
  style game fill:none,stroke:#a78bfa
```

## Building from source

Tachyon Edition: see [its README](SBH_TachyonEdition/versions/v2.2/README.md#building-it-yourself). The rest of this part is about `v2/` to `v6/`.

The source is plain JavaScript split into modules (`source/src/js/`, sorted into folders by job in `v6/`) and one HTML/CSS template (`source/src/template.html`). `build.mjs` joins them into a single self-contained HTML file in `source/dist/`.

```sh
cd v6/source
npm install
npm run build:fast   # skips font subsetting and minifying: quick, readable output
npm run build        # full build; needs Python's fonttools (pip install fonttools brotli) for pyftsubset
```

The `test/` scripts drive the game in a headless browser with Playwright (`npx playwright install chromium` first).

## Credits

- **Creative direction & playtesting:** Aarush Dixit ("Risen", AarushhDixitt): concept, design decisions, feature ideas, testing and feedback.
- **Code, art, music and writing:** Claude (Anthropic).
- **Fonts:** STIX Two, Playfair Display (the title), Chakra Petch (text during a run), Martian Mono, Caveat, Reenie Beanie (SIL Open Font License, see `source/fonts/`).
- **Recordings:** the meows, camera shutter, glass, dice and cardboard box come from people on Freesound (CC0 and CC BY 4.0). [`v5/source/sounds/`](v5/source/sounds/README.md) says whose they are.
- **Orchestra:** real recorded instruments from VSCO 2 Community Edition by Versilian Studios (CC0) and the Fluid (R3) GM soundfont by Frank Wen (MIT), plus war drums and a gong from Freesound. [`v6/source/orchestra/`](v6/source/orchestra/README.md) has the details.
- **Instruments:** the orchestra is mostly VSCO 2 Community Edition by Versilian Studios (CC0), with a choir, organ and other instruments from Fluid (R3) GM by Frank Wen (MIT), and drums and a gong from people on Freesound. [`v5/source/orchestra/`](v5/source/orchestra/README.md) lists them all.
- Physics quotes and references are to the real people and papers named.

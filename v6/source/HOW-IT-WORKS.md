# How it works

A tour for reading the code of Cloud Edition. Every file starts with a few lines about what it's for, so this page only
shows how the pieces fit together and where to begin. Tachyon Edition has [a tour of its own](../../SBH_TachyonEdition/versions/v2.1/HOW-IT-WORKS.md).

The game is plain JavaScript, with no framework and no library. `build.mjs` joins everything here (code, page, fonts, sounds,
orchestra) into one HTML file, which is the whole game.

## Where things are

`src/template.html` holds the page itself: every menu as HTML, and all the CSS. The code is in `src/js/`, one folder for each job:

```
screens/        the menus: title, setup, settings, lab notes, photo mode ...
game/           the rules: the cats, waves, suspended laws, the Research programme, tutorial, autopilot
game/enemies/   ordinary enemies, elites, entangled pairs
game/bosses/    the boss kit and all ten bosses
meta/           what stays between runs: save, save codes, lab notes, daily run, continued runs, lineage
space/          bullets, black holes, mass, gravity, the grid, particles
look/           cats, trails, palettes, cursors, icons
draw/           the scene and the HUD, then the glow and the bent light
sound/          effects, music, orchestra, announcer
input/          keyboard, mouse, touch, controller, vibration
core/           maths, dice, every number for tuning, start and main loop
```

**The number in front of a file name** decides the order in which the files are joined: `00_util.js` first, `17_main.js` last.
The folder makes no difference to that. A new file in any folder is picked up by itself; just give it a number that comes after
what it needs while loading, and a name no other file has.

All files end up inside one big function, so they share their names. `Player` in `06_player.js` can be used anywhere, without an
`import`. The price: two files can't both have a `const` with the same name at the top.

## One picture, from key press to screen

`loop` in `core/17_main.js` runs once for every picture and calls `Game.frame` in `game/12_game.js`:

1. **Hands** (`input/02_input`): keys, mouse, fingers or controller become one answer: which way, aim where, split or not. When the
   autopilot plays, `Bot.think` gives that answer instead.
2. **Rules** (`Game.step`): the time since the last picture is cut into steps of at most 1/120 of a second, and `step` moves the
   world once for each. It's the best place to read first, because it shows the order of everything: cats, laws, black holes,
   waves, enemies, bullets, hits.
3. **Around it:** the grid settles, the camera follows, the sound catches up.
4. **Drawing** (`draw/14_draw`): grid, holes, enemies, cats and bullets, painted onto an ordinary canvas.
5. **After-effects** (`draw/03_render`): the graphics card takes that picture, adds glow and bends the light around black holes.
6. **HUD** on a second canvas on top, so it stays sharp. The menus are ordinary HTML above both.

Why small steps? A fast bullet could otherwise jump right through a cat on a slow phone. And the game plays the same at 30, 60 or
144 pictures a second.

## Why it's fast

- Bullets and particles lie in long rows of numbers (`Pool` in `core/00_util`) and are reused when they're gone, so the browser has
  nothing to tidy up in the middle of a fight.
- To find out what a bullet touches, the arena is divided into squares (`EGrid`), and only enemies nearby are looked at.
- Cats are painted once and then copied.
- If pictures still take too long, the game lowers its sharpness by itself (`adaptQuality`).

## Adding something

Most things are a row in a table. The comment on top of each table explains its fields.

| What | Table | File |
|---|---|---|
| Enemy | `ET` | `game/enemies/08_enemies` |
| Which enemies come together, and when | `GROUPS` | `game/11_waves` |
| Boss | `BOSS_DEFS` | `game/bosses/`; the kit is explained on top of `09_bosses` |
| Suspended law of physics | `LAWS` | `game/10_laws` |
| Space weather | `EVENTS` | `game/10c_events` |
| Lab notes about any of them | `NOTE_SRC` | `meta/05e_notes_text` |
| Discovery, interpretation, specialisation | `PERKS`, `SCHOOLS`, `SPECS` | `meta/01b_save` |
| Setting | `SETTINGS_UI` | `screens/16b_screens`, with its first value in `Settings` in `game/12_game` |
| Sound effect | `SFX` | `sound/15_audio` |
| Number for tuning, difficulty, chapter | `CFG`, `DIFFS`, `CHAPTERS` | `core/01_config` |

**An enemy** can be this short:

```js
axion: {
  r: 9, hp: 2, score: 80, col: 'violet', mass: 0.2, info: ['Axion', 'Nobody has seen one yet.'],
  move: { chase: 70, acc: 1.5, wob: [60, 2] },
  fire: { first: [1, 2], every: [3, 4], pat: 'ring', n: 6, speed: 120, b: { col: 'violet', r: 5 } },
  draw(e, ctx, x, y) { ctx.strokeStyle = PAL_CSS[e.col]; ctx.lineWidth = 2; ring(ctx, x, y, 9); ctx.stroke(); },
},
```

It moves, shoots and falls into black holes. It joins the waves once a group in `GROUPS` names it, and gets a button in the
laboratory with one more line in `buildLab` (`screens/16_ui`). A new law gets its button by itself.
`tick(e, dt)` is for whatever the fields can't say.

**A law** fills in only what it changes: `start`, `stop`, `update` for every step, `onAdd` when an enemy arrives, `onKill` when one
dies, `drawUnder` to paint something.

**Anything that pulls, bends, slows or swallows** goes through `Fields` in `space/07_bullets`, and how heavy a thing is through
`Mass` in `space/07a_mass`. So a new force works on cats, enemies and bullets at once.

## Two kinds of dice

`Seeded.g('name')` gives the dice for everything that decides a run: waves, laws, power-ups, measurements. In a daily run each of them
starts from the date, so everybody meets the same run. `Math.random` is for things that only look nice, like sparks.

## The two editions

Cloud Edition and Tachyon Edition should play the same. A change to a number, a rule or a text here has to be made there too.
Both write and read the same save codes (`meta/01e_codes`) and lab codes (`meta/01f_labcode`). The files in `src/data/` (the texts of the
paper about a run, the numbers in a lab code) are the same in both, to the letter: the build puts them in as `PAPER` and `LAB_IDS`.

## Building

```sh
npm install
npm run build:fast   # quick, and the code stays readable
npm run build        # as it is on the site; needs pip install fonttools brotli
```

Open `dist/schrodinger.html` to play it. The page on the site is that file with a few lines about link previews and the app
around it:

```sh
python3 pages/wrap.py dist/schrodinger.html ../index.html ../ game
```

Installed apps keep a copy of the game. They only fetch a new one when `CACHE` in `pages/sw.js` (and its copy `sw.js` at the top of the
repository) has a new name.

## Checking that it still works

Build first. The tests open `test/harness.html` in a browser without a window and play through `window.QCAT`, which has the parts of the game and
a few shortcuts such as `QCAT.debug.boss('slit')`. Each is started with `node test/<name>.mjs`.

| Test | What it does |
|---|---|
| `smoke` | the autopilot plays every campaign wave, law and boss |
| `gravity`, `mass` | do the equations give what they should? Does one cat get away from every hole? Is what is heavier in reality heavier here? |
| `editions` | do Cloud Edition and the newest Tachyon Edition still have the same numbers? Needs no build |
| `mergers` | do black holes that circle each other become one, as the equations say, with time to fold? |
| `fixes` | small experiments, each of them once a mistake |
| `daily` | do two runs of the same day meet the same things? |
| `qol` | continuing a run, pausing, second presses, controller buttons |
| `codes` | does every save come back out of its code? |
| `medals` | what pays, and that it pays once |
| `signs` | do the bosses' signs keep their word? Also logical qubits, late folds, earned rerolls, specialisations |
| `tutorial` | plays every step of the tutorial, once well and once badly |
| `clearer` | messages that wait for a calm moment, the marker where a fold lands |
| `paper` | does every kind of run get whole sentences in its paper? Do lab codes come back as they were? |
| `layout`, `hudfit` | does everything fit on phones and computers, with no text on top of other text? |

## Where to begin

1. `src/js/core/17_main.js`: short, and starts everything.
2. `Game.step` in `src/js/game/12_game.js`.
3. `src/js/game/10_laws.js`: many small ideas from physics, one after another. The friendliest place to change something.
4. `src/js/core/01_config.js`: change a number, build, see what happens.
5. `src/js/space/07a_mass.js`, then one boss, for example the Double Slit in `src/js/game/bosses/09b_bosses.js`.

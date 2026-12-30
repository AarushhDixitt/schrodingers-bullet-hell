# The orchestra

The recorded instruments the music is played with. `orchestra.json` lists them (the fields are explained at the top of
`src/js/sound/15a_orchestra.js`), and the scores are in `src/js/sound/15a2_scores.js`. All mono; most are 32 kHz, 48 kbit/s.

Most of it is [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE) by Versilian Studios (Samuel Gossner and
contributors), [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/), taken from the [tiny-orchestra](https://github.com/MarianBecher/tiny-orchestra) package 0.2.0:
violins, violas, celli, basses, violinsPizz, celliPizz, harp, flute, oboe, clarinet, bassoon, horn, trumpet, trombone, tuba,
glockenspiel, marimba, timpani, timpaniRoll, cymbal, bassdrum, snare, snareRoll, triangle, woodblock.

The upright `piano` is VSCO 2 CE too, from the npm package @minicut/music-samples 1.0.0.

`choir`, `oohs`, `organ`, `celesta`, `vibes`, `harpsichord`, `upright` (bass), `epiano`, `musicbox`, `tubular` (bells), `tremolo` (strings),
`muted` (trumpet) and `perc` (brushes, ride, congas and other small ones) are cut from [Fluid (R3) GM](https://packages.ubuntu.com/noble/fluid-soundfont-gm), a
SoundFont by Frank Wen, under the MIT licence: Copyright (c) 2000-2002, 2008 Frank Wen (the whole text is in `LICENSE-Fluid.txt`).

Every held note was evened out, so that it doesn't surge or go dull while it lasts, and loops without a seam.

The drums and the gong come from recordings Lord collected on [Freesound](https://freesound.org). The game's Credits tab is made
from this table and the one in `sounds/README.md`. The build stops if an instrument isn't named here, or a recording from
Freesound isn't CC0 or CC BY.

| Files | Instrument | Made from | Licence |
|---|---|---|---|
| `taiko-big-*.mp3` | big war drum | [TAIKO DRUM 001.wav](https://freesound.org/people/sandyrb/sounds/82712/) by sandyrb | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| `taiko-hit-*.mp3` | small war drum | [detuned frame drum bass.WAV](https://freesound.org/people/HarpDave/sounds/518943/) by HarpDave, pitch lowered | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) |
| `gong-big-*.mp3` | gong | [French gong 2](https://freesound.org/people/Logicogonist/sounds/735855/) by Logicogonist | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) |

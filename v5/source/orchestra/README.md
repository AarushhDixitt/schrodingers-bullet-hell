# The orchestra

The recorded instruments the music is played with. `orchestra.json` lists them (the fields are explained at the top of
`src/js/15a_orchestra.js`), and the scores are in `src/js/15a2_scores.js`. All mono; most are 32 kHz, 48 kbit/s.

Most of it is [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE) by Versilian Studios (Samuel Gossner and
contributors), [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/), taken from the [tiny-orchestra](https://github.com/MarianBecher/tiny-orchestra) package 0.2.0:
violins, violas, celli, basses, violinsPizz, celliPizz, harp, flute, oboe, clarinet, bassoon, horn, trumpet, trombone, tuba,
glockenspiel, marimba, timpani, timpaniRoll, cymbal, bassdrum, snare, snareRoll, triangle, woodblock.

`organ` is made from scratch: seven ranks of pipes, built out of sine waves.

The rest comes from recordings Lord collected on [Freesound](https://freesound.org). `women` and `men` are choirs built from
two of them: how loud each overtone of the voices is and how much breath is between them was measured, and then sung again at
the pitches the music needs, by many slightly different voices. The game's Credits tab is made from this table and the one in
`sounds/README.md`. The build stops if an instrument isn't named here, or a recording here isn't CC0 or CC BY.

| Files | Instrument | Made from | Licence |
|---|---|---|---|
| `women-*.mp3` | women of the choir | [Redemption Choir.wav](https://freesound.org/people/AaronGNP/sounds/54622/) by AaronGNP, rebuilt note by note | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| `men-*.mp3` | men of the choir | [Men Choir.wav](https://freesound.org/people/liezen3/sounds/479941/) by liezen3, rebuilt note by note | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| `taiko-big-*.mp3` | big war drum | [TAIKO DRUM 001.wav](https://freesound.org/people/sandyrb/sounds/82712/) by sandyrb | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| `taiko-hit-*.mp3` | small war drum | [detuned frame drum bass.WAV](https://freesound.org/people/HarpDave/sounds/518943/) by HarpDave, pitch lowered | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) |
| `gong-big-*.mp3` | gong | [French gong 2](https://freesound.org/people/Logicogonist/sounds/735855/) by Logicogonist | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) |

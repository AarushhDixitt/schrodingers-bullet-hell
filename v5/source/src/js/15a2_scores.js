// ---------- the scores ----------
// The title's tune (TRACKS.menu.mel) runs through the whole game: every chapter plays its own version of it, in its own key,
// scale, speed and colours. A boss has a theme of its own, with the tune's opening hidden in it. compileScore says how to read these.
const SCORES = {
  // Superposition: the tune in full. Harp and clarinet at dawn; flute and clarinet, the cat's two states; the strings; a dark
  // middle over a falling bass; everyone; and one oboe left at the end.
  menu: { name: 'menu', bpm: 84, bar: 16, root: 45, scale: 'minor', form: ['dawn', 'tune', 'strings', 'deep', 'grand', 'fall'], sec: {
    dawn: { ch: 'Am|%|Fmaj7|%|C|%|G|Em7', p: [
      ['ost', 'harp', '0.1.2.1.3.2.1.2.', { lo: 57, v: 0.42, len: 6 }], ['pad', 'violas:1 celli:2', '', { lo: 45, hi: 67, v: 0.36, a: 6 }],
      ['bass', 'basses', '=...............', { lo: 28, v: 0.4, a: 3 }], ['bass', 'celliPizz', 'x.....7.........', { lo: 40, v: 0.5 }],
      ['mel', 'clarinet', 'r:64 | E4:6 D4:2 C4:4 E4:4 | G4:12 r:4 | D4:6 C4:2 B3:4 D4:4 | E4:12 r:4', { v: 0.45 }],
      ['hit', 'triangle.hit', 'x............... ................ ................ ................', { v: 0.3 }] ] },
    tune: { ch: 'Am|%|Fmaj7|%|C|%|G|%', p: [
      ['theme', 'flute', '', { o: 24, v: 0.62 }], ['theme', 'clarinet', '', { o: 12, second: 1, v: 0.5 }],
      ['ost', 'harp', '0.1.2.1.3.2.1.2.', { lo: 57, v: 0.4, len: 6 }], ['pad', 'violas:2 celli:1', '', { lo: 48, hi: 69, v: 0.38, a: 4 }],
      ['bass', 'basses', '=...............', { lo: 28, v: 0.42, a: 2 }], ['bass', 'celliPizz', 'x.....7...6.....', { lo: 40, v: 0.55 }],
      ['hit', 'triangle.hit', '................ ............x...', { v: 0.25 }], ['hit', 'h', '..2...1...2...1.', { v: 0.5 }] ] },
    strings: { ch: 'Am|Am/G|F|Dm7|C/E|C|G|E7sus4 E7/G#', p: [
      ['theme', 'violins', '', { o: 24, v: 0.72 }], ['theme', 'violas', '', { o: 12, v: 0.5 }], ['theme', 'flute', '', { o: 24, second: 1, v: 0.35 }],
      ['mel', 'horn', 'A3:8 C4:8 | E4:12 D4:4 | C4:8 F4:8 | D4:12 C4:4 | C4:8 E4:8 | G4:12 E4:4 | D4:8 G4:8 | B3:8 D4:8', { v: 0.5 }],
      ['ost', 'harp', '0123432101234321', { lo: 57, v: 0.33, len: 4 }], ['pad', 'celli:2', '', { lo: 45, hi: 62, v: 0.42, a: 2 }],
      ['bass', 'basses', '=.......=.......', { lo: 28, v: 0.55 }], ['bass', 'celliPizz', 'x.....7.x...6...', { lo: 40, v: 0.6 }], ['bass', 'timpani', 'x...............', { lo: 40, v: 0.45 }],
      ['mel', 'glockenspiel', 'r:16 | A6:8 E6:8 | r:16 | C6:16 | r:16 | C7:8 G6:8 | r:16 | D6:16', { v: 0.32 }], ['hit', 'bassdrum.soft', 'x...............', { v: 0.6 }],
      ['hit', 'cymbal.soft', 'x............... ' + '................ '.repeat(7), { v: 0.5 }], ['hit', 'h', '..2...1...2...1.', { v: 0.6 }],
      ['pad', 'women:2', '', { lo: 60, hi: 77, v: 0.3, a: 6 }] ] },
    deep: { ch: 'Dm|Am/C|Bb|F/A|Gm|Dm/F|E7sus4|E7', p: [
      ['mel', 'celli bassoon', 'A3:6 G3:2 F3:4 A3:4 | E4:8 D4:4 C4:4 | D4:6 C4:2 Bb3:4 D4:4 | F4:12 E4:4 | D4:6 C4:2 Bb3:4 D4:4 | A4:12 F4:4 | E4:12 F4:4 | E4:16', { v: 0.68 }],
      ['mel', 'flute', 'r:16 | r:8 C5:4 E5:4 | r:16 | r:4 C5:4 F5:4 A5:4 | r:16 | r:4 A5:4 F5:4 D5:4 | r:32', { v: 0.42 }],
      ['mel', 'violins', 'r:112 | E4:4 G#4:4 B4:4 D5:4', { v: 0.6 }], ['pad', 'violins:2 violas:1', '', { lo: 57, hi: 81, v: 0.34, a: 6 }],
      ['bass', 'basses tuba', '=...............', { lo: 28, v: 0.55, a: 1 }], ['bass', 'harp', 'x.......x.......', { lo: 41, v: 0.5, len: 8 }], ['hit', 'bassdrum.soft', 'x............... ................', { v: 0.7 }],
      ['mel', 'timpaniRoll', 'r:96 | E2:32', { v: 0.55, cr: 0.15 }], ['hit', 'cymbal.swell', '................ '.repeat(6) + '......x......... ................', { v: 0.5 }],
      ['pad', 'men:2', '', { lo: 43, hi: 60, v: 0.42, a: 5 }], ['mel', 'women', 'r:64 | Bb4:16 | A4:16 | A4:16 | G#4:16', { v: 0.36, a: 6 }] ] },
    grand: { ch: 'Am|Am/G|F|Dm7|C/E|C|G|E7sus4 E7/G#', p: [
      ['theme', 'violins trumpet', '', { o: 24, v: 0.74 }], ['theme', 'horn', '', { o: 12, v: 0.7 }], ['theme', 'oboe', '', { o: 24, second: 1, v: 0.5 }],
      ['mel', 'violas celli', 'A3:8 C4:8 | E4:12 D4:4 | C4:8 F4:8 | D4:12 C4:4 | C4:8 E4:8 | G4:12 E4:4 | D4:8 G4:8 | B3:8 D4:8', { v: 0.6 }],
      ['pad', 'trombone:2', '', { lo: 45, hi: 62, v: 0.5, a: 1 }], ['bass', 'basses tuba', '=.......=.......', { lo: 28, v: 0.62 }],
      ['ost', 'harp marimba', '0123432101234321', { lo: 57, v: 0.42, len: 3 }], ['bass', 'timpani', 'x.....7.x...5.7.', { lo: 40, v: 0.6 }], ['hit', 'bassdrum.hit', 'x.......5.......', { v: 0.6 }],
      ['hit', 'cymbal.crash', 'x............... ................ ................ ................', { v: 0.62 }], ['hit', 'snare', '....3.......3.34', { v: 0.6 }],
      ['mel', 'glockenspiel', 'E6:8 r:8 | A6:8 E6:8 | F6:8 r:8 | C6:16 | G6:8 r:8 | C7:8 G6:8 | B6:8 r:8 | D6:16', { v: 0.36 }],
      ['pad', 'women:3 men:2', '', { lo: 46, hi: 78, v: 0.55, a: 1 }], ['pad', 'organ:3', '', { lo: 48, hi: 72, v: 0.34, a: 0.5, x: 1 }], ['bass', 'organ', '=...............', { lo: 33, v: 0.42 }], ['hit', 'taiko.big', 'x............... ................', { v: 0.62 }], ['hit', 'taiko.hit', '......5...6...7. ......5.....4.78', { v: 0.5 }], ['hit', 'gong', 'x............... ' + '................ '.repeat(7), { v: 0.4 }] ] },
    fall: { ch: 'Am|%|Fmaj7|%|Dm7|Em7|Am|%', p: [
      ['mel', 'oboe', 'E5:6 D5:2 C5:4 E5:4 | A5:12 r:4 | C5:6 B4:2 A4:4 C5:4 | E5:12 r:4 | F5:4 E5:4 D5:4 C5:4 | B4:8 G4:4 B4:4 | A4:16 | r:16', { v: 0.5 }],
      ['pad', 'violins:1 violas:1 celli:1', '', { lo: 48, hi: 74, v: 0.36, a: 6 }], ['ost', 'harp', '0.1.2.1.3.2.1.2.', { lo: 57, v: 0.36, len: 6 }],
      ['bass', 'basses', '=...............', { lo: 28, v: 0.4, a: 2 }], ['mel', 'horn', 'r:96 | E4:8 C4:8 | A3:16', { v: 0.32 }],
      ['pad', 'women:2', '', { lo: 57, hi: 74, v: 0.28, a: 6 }] ] },
  } },

  // Chapter I, Measurement: the detector ticks, the tune arrives over a restless pulse, sinks into loops of three, five and
  // seven steps that never line up, comes back as a canon with itself, and then all at once.
  ch1: { name: 'ch1', bpm: 96, bar: 16, root: 40, scale: 'phrygian', form: ['probe', 'theme', 'run', 'deep', 'canon', 'full'], loop: 1, sec: {
    probe: { ch: 'Em|%|F/E|%|Em|F/E|%|Em', p: [
      ['hit', 'woodblock.claves', 'x.3.5.3.7.3.5.3.', { v: 0.42 }], ['ost', 'celliPizz', '0.....0.2...1...', { lo: 40, v: 0.6, len: 3 }], ['bass', 'basses', '=...............', { lo: 28, v: 0.45, a: 2 }],
      ['mel', 'clarinet', 'B3:6 A3:2 G3:4 B3:4 | E4:12 r:4 | r:32 | B3:6 A3:2 G3:4 B3:4 | F4:12 E4:4 | r:32', { v: 0.55 }],
      ['mel', 'flute', 'r:32 | A5:4 G5:2 F5:2 r:8 | r:48 | C6:4 A5:2 F5:2 r:8 | r:16', { v: 0.36 }], ['pad', 'violas:2', '', { lo: 52, hi: 69, v: 0.32, a: 4 }],
      ['ost', 'violas', '0.0.1.0.0.0.2.0.', { lo: 52, v: 0.55, at: 2 }], ['hit', 'k', 'x.......x..x....', { v: 0.55, at: 2 }], ['hit', 's', '....x.......x...', { v: 0.32, at: 2 }], ['bass', 'timpani', 'x.........5.....', { lo: 40, v: 0.5, at: 3 }] ] },
    theme: { ch: 'Em|%|C|%|G|%|Dm|Am', p: [
      ['theme', 'oboe', '', { o: 24, v: 0.62 }], ['theme', 'clarinet', '', { o: 12, second: 1, v: 0.45 }], ['theme', 'violins', '', { o: 24, v: 0.55, at: 2 }],
      ['pad', 'violas:2 celli:1', '', { lo: 47, hi: 69, v: 0.36, a: 3 }], ['bass', 'basses celliPizz', 'x.....x...x.....', { lo: 28, v: 0.6, len: 4 }],
      ['ost', 'celli', '0..2..0.2..0..2.', { lo: 40, v: 0.6, at: 2 }], ['ost', 'violas', '0.1.0.2.0.1.0.2.', { lo: 55, v: 0.5, at: 2 }], ['pad', 'horn:2', '', { lo: 50, hi: 65, v: 0.45, at: 3, a: 2 }],
      ['hit', 'woodblock.claves', 'x.3.5.3.7.3.5.3.', { v: 0.32 }], ['hit', 'k', 'x.......x..x....', { v: 0.6, at: 2 }], ['hit', 's', '....x.......x...', { v: 0.4, at: 2 }], ['hit', 'h', '..5...5...5...5.', { v: 0.5, at: 2 }],
      ['bass', 'timpani', 'x.......x.7.....', { lo: 40, v: 0.55, at: 3 }], ['ost', 'harp', '3.4.5.4.', { lo: 52, v: 0.36, len: 4, q: 2 }], ['hit', 'cymbal.soft', 'x............... ' + '................ '.repeat(7), { v: 0.5 }] ] },
    run: { ch: 'Em|Em/D|C|Am7|G/B|G|Dm/F|Esus4', p: [
      ['theme', 'violins', '', { o: 24, v: 0.74 }], ['theme', 'flute', '', { o: 24, second: 1, v: 0.45 }], ['theme', 'trumpet', '', { o: 24, v: 0.5, at: 3 }],
      ['mel', 'horn', 'G3:8 B3:8 | B3:8 G3:8 | E3:8 G3:8 | C4:12 B3:4 | B3:8 D4:8 | D4:12 B3:4 | A3:8 D4:8 | B3:8 A3:8', { v: 0.55 }],
      ['ost', 'violas', '0120210201202102', { lo: 52, v: 0.5, at: 2 }], ['ost', 'celli', '0..0..0.0..0..0.', { lo: 40, v: 0.62, at: 2 }], ['pad', 'violas:1 celli:1', '', { lo: 45, hi: 64, v: 0.42, to: 1 }],
      ['bass', 'basses', '=.....x...x.....', { lo: 28, v: 0.62, len: 4 }], ['bass', 'celliPizz', 'x.....x...x.....', { lo: 40, v: 0.6 }], ['pad', 'trombone:2', '', { lo: 45, hi: 60, v: 0.42, at: 3 }],
      ['hit', 'k', 'x.......x..x....', { v: 0.62, at: 2 }], ['hit', 's', '....x.......x...', { v: 0.45, at: 2 }], ['hit', 'h', '..5...5...5...5.', { v: 0.5, at: 2 }], ['bass', 'timpani', 'x.......x.7.....', { lo: 40, v: 0.6, at: 3 }],
      ['ost', 'harp', '3.4.5.6.', { lo: 52, v: 0.36, len: 4, q: 2 }], ['mel', 'glockenspiel', 'r:16 | E6:8 B5:8 | r:16 | G5:16 | r:16 | G6:8 D6:8 | r:16 | A5:16', { v: 0.32, q: 2 }] ] },
    deep: { ch: 'Em|%|F|%|G|%|Am|B7', p: [
      ['ost', 'marimba', '0..1..2..1..', { lo: 52, v: 0.5, len: 3 }], ['ost', 'harp', '3..2...', { lo: 52, v: 0.42, len: 5 }], ['dice', 'glockenspiel', '....x.....', { lo: 79, v: 0.26, at: 2 }], ['ost', 'violinsPizz', '3.4..', { lo: 55, v: 0.4, at: 2 }],
      ['mel', 'bassoon celli', 'B2:12 A2:4 | G2:8 B2:8 | C3:12 B2:4 | A2:8 C3:8 | D3:12 C3:4 | B2:8 D3:8 | E3:8 C3:8 | D#3:8 F#3:8', { v: 0.72 }], ['mel', 'horn', 'B3:12 A3:4 | G3:8 B3:8 | C4:12 B3:4 | A3:8 C4:8 | D4:12 C4:4 | B3:8 D4:8 | E4:8 C4:8 | D#4:8 F#4:8', { v: 0.55, at: 2 }],
      ['bass', 'basses tuba', '=...............', { lo: 28, v: 0.6 }], ['pad', 'violins:2', '', { lo: 67, hi: 83, v: 0.36, a: 6 }], ['hit', 'bassdrum.hit', 'x.........5.....', { v: 0.55, at: 2 }], ['hit', 'woodblock.claves', 'x.3.5.3.7.3.5.3.', { v: 0.3 }],
      ['hit', 'k', 'x.......x.......', { v: 0.5, at: 2 }], ['mel', 'snareRoll', 'r:96 | C4:32', { v: 0.5, cr: 0.1, at: 2 }], ['hit', 'cymbal.swell', '................ '.repeat(6) + '......x......... ................', { v: 0.5 }],
      ['pad', 'men:2', '', { lo: 43, hi: 59, v: 0.4, a: 6 }] ] },
    canon: { ch: 'Em|%|C|%|G|%|Dm|%', p: [
      ['theme', 'violins', '', { o: 24, v: 0.66 }], ['theme', 'celli', '', { o: 12, late: 16, v: 0.66 }], ['theme', 'bassoon', '', { o: 12, late: 16, v: 0.5, at: 2 }], ['theme', 'oboe', '', { o: 24, v: 0.42, at: 2 }],
      ['ost', 'harp', '0.1.2.1.3.2.1.2.', { lo: 52, v: 0.4, len: 5 }], ['bass', 'basses', '=.......=.......', { lo: 28, v: 0.55 }], ['ost', 'violinsPizz', '..2...1...3...2.', { lo: 55, v: 0.45 }], ['pad', 'violas:2', '', { lo: 52, hi: 67, v: 0.34, a: 4 }],
      ['hit', 'k', 'x.......x..x....', { v: 0.55, at: 2 }], ['hit', 's', '....x.......x...', { v: 0.34, at: 2 }], ['ost', 'violas', '0.0.1.0.0.0.2.0.', { lo: 52, v: 0.45, at: 2 }], ['hit', 'h', '..5...5...5...5.', { v: 0.45, at: 2 }], ['bass', 'timpani', 'x.......x.......', { lo: 40, v: 0.5, at: 3 }],
      ['pad', 'women:2', '', { lo: 60, hi: 77, v: 0.34, a: 5, at: 2 }] ] },
    full: { ch: 'Em|Em/D|C|Am7|G/B|G|Dm/F|Esus4', p: [
      ['theme', 'violins', '', { o: 24, v: 0.78 }], ['theme', 'trumpet', '', { o: 24, v: 0.62, at: 2 }], ['theme', 'horn', '', { o: 12, v: 0.68 }], ['theme', 'flute', '', { o: 24, second: 1, v: 0.5 }],
      ['ost', 'violas', '0120210201202102', { lo: 52, v: 0.55 }], ['ost', 'celli', '0.0202.00.0202.0', { lo: 40, v: 0.64, at: 2 }], ['pad', 'trombone:2', '', { lo: 45, hi: 60, v: 0.5, at: 2 }], ['pad', 'celli:1 violas:1', '', { lo: 45, hi: 64, v: 0.42, to: 1 }],
      ['bass', 'basses tuba', '=.....x...x.....', { lo: 28, v: 0.66, len: 4 }], ['bass', 'timpani', 'x.....7.x.x...7.', { lo: 40, v: 0.6, at: 2 }], ['hit', 'k', 'x.....x.x..x....', { v: 0.66, at: 2 }], ['hit', 's', '....x.......x..5', { v: 0.5, at: 2 }], ['hit', 'snare', '..3...3...3.3.45', { v: 0.5, at: 3 }],
      ['hit', 'h', '..5...5...5...5.', { v: 0.5, at: 2 }], ['hit', 'cymbal.crash', 'x............... ................ ................ ................', { v: 0.55, at: 2 }], ['ost', 'harp', '0123432101234321', { lo: 52, v: 0.36, len: 3, q: 2 }],
      ['mel', 'glockenspiel', 'B5:8 r:8 | E6:8 B5:8 | C6:8 r:8 | G5:16 | D6:8 r:8 | G6:8 D6:8 | F6:8 r:8 | A5:16', { v: 0.36 }],
      ['pad', 'women:3 men:2', '', { lo: 46, hi: 78, v: 0.5, a: 1.5, at: 2 }], ['hit', 'taiko.big', 'x............... ..........6.....', { v: 0.6, at: 2 }], ['hit', 'taiko.hit', '......4...5..6.. ......4.....5.67', { v: 0.5, at: 3 }] ] },
  } },

  // The Celestial Die: every bar throws the same figure, short, LONG, two quick ones, and each throw leaps further than the last,
  // through keys that have no business being next to each other. The glockenspiel rolls its notes at random. Each phase jumps
  // ahead; the last one lifts the whole orchestra a tone, into the title's own key.
  'boss:die': { name: 'boss:die', bpm: 120, div: 3, bar: 12, root: 43, scale: 'minor', form: ['roll', 'cast', 'chase', 'cosmos', 'climb', 'full'], loop: 1, jump: { 2: 'climb', 3: 'full' }, lift: { 3: 2 }, sec: {
    roll: { ch: 'Gm|%|Eb/G|D7/F#', p: [
      ['mel', 'timpani', 'G2:6 G2:3 D3:3 | G2:3 r:3 G2:3 D3:3 | G2:6 G2:3 D3:3 | F#2:3 F#2:3 A2:3 D3:3', { v: 0.75 }], ['hit', 'bassdrum.hit', 'x.....x.....|x.....x..x..|x.....x.....|x..x..x..x..', { v: 0.75 }],
      ['mel', 'tuba trombone', 'G2:12 | Bb2:9 A2:3 | G2:12 | F#2:12', { v: 0.75, o: 0 }], ['mel', 'horn', 'G3:12 | D4:9 C4:3 | Bb3:12 | C4:12', { v: 0.72, cr: 0.4 }],
      ['ost', 'celli', '0.00.02.20.2', { lo: 43, v: 0.66 }], ['ost', 'violas', '0.00.02.20.2', { lo: 55, v: 0.5 }], ['bass', 'basses', '=...........', { lo: 28, v: 0.65 }],
      ['hit', 'cymbal.crash', 'x...........|............|............|............', { v: 0.7 }], ['mel', 'snareRoll', 'r:24 | C4:24', { v: 0.6, cr: 0.1 }], ['dice', 'glockenspiel', 'x..x..x..x..', { lo: 79, v: 0.34 }], ['hit', 'k', 'x.....x.....', { v: 0.7 }],
      ['hit', 'gong', 'x...........|............|............|............', { v: 0.62 }], ['hit', 'taiko.big', 'x...........|x...........|x.....x.....|x..x..x..x..', { v: 0.8 }], ['hit', 'taiko.hit', '......x..6..|......x..6..|...4.5...678|.45.45.67789', { v: 0.7 }], ['mel', 'men', 'G2+G3:12 | Bb2+Bb3:9 A2+A3:3 | G2+G3:12 | F#2+A3:12', { v: 0.72, a: 0.4 }] ] },
    cast: { ch: 'Gm|%|Eb|F|Bbm|Gb|D/F#|D7', p: [
      ['mel', 'horn trombone', 'G3:3 D4:6 C4:2 Bb3:1 | A3:3 Bb3:3 G3:6 | G3:3 Eb4:6 D4:2 C4:1 | A3:3 C4:3 F4:6 | Bb3:3 F4:6 Eb4:2 Db4:1 | Bb3:3 Db4:3 Gb4:6 | A3:3 F#4:6 E4:2 D4:1 | C4:3 Eb4:3 D4:6', { v: 0.76 }],
      ['mel', 'trumpet', 'G4:3 D5:6 C5:2 Bb4:1 | A4:3 Bb4:3 G4:6 | G4:3 Eb5:6 D5:2 C5:1 | A4:3 C5:3 F5:6 | Bb4:3 F5:6 Eb5:2 Db5:1 | Bb4:3 Db5:3 Gb5:6 | A4:3 F#5:6 E5:2 D5:1 | C5:3 Eb5:3 D5:6', { v: 0.6, at: 2 }],
      ['ost', 'celli', '0.00.02.20.2', { lo: 43, v: 0.66 }], ['ost', 'violas', '0.10.21.20.1', { lo: 55, v: 0.56 }], ['bass', 'basses tuba', '=.....x..x..', { lo: 28, v: 0.66, len: 3 }],
      ['pad', 'violins:2', '', { lo: 67, hi: 84, v: 0.46, a: 1 }], ['bass', 'timpani', 'x.....x.x...', { lo: 41, v: 0.62 }], ['hit', 'bassdrum.hit', 'x.....6.....', { v: 0.66 }],
      ['hit', 'k', 'x.....x.....', { v: 0.72 }], ['hit', 's', '...x.....x..', { v: 0.5 }], ['hit', 'snare', '...5..3..7.4', { v: 0.62, at: 2 }], ['hit', 'h', '..5..5..5..5', { v: 0.5, at: 2 }],
      ['hit', 'cymbal.crash', 'x...........|............|............|............', { v: 0.6 }], ['dice', 'glockenspiel', 'x.....x..x..', { lo: 79, v: 0.3 }],
      ['hit', 'taiko.big', 'x...........', { v: 0.7 }], ['hit', 'taiko.hit', '......x..5.6', { v: 0.6 }], ['pad', 'men:2', '', { lo: 43, hi: 60, v: 0.52, a: 1, at: 2 }] ] },
    chase: { ch: 'Gm|%|Eb|F|Bbm|Gb|D/F#|D7', p: [
      ['mel', 'violins', 'G4:3 D5:6 C5:2 Bb4:1 | A4:3 Bb4:3 G4:6 | G4:3 Eb5:6 D5:2 C5:1 | A4:3 C5:3 F5:6 | Bb4:3 F5:6 Eb5:2 Db5:1 | Bb4:3 Db5:3 Gb5:6 | A4:3 F#5:6 E5:2 D5:1 | C5:3 Eb5:3 D5:6', { v: 0.8 }],
      ['mel', 'trumpet', 'G4:3 D5:6 C5:2 Bb4:1 | A4:3 Bb4:3 G4:6 | G4:3 Eb5:6 D5:2 C5:1 | A4:3 C5:3 F5:6 | Bb4:3 F5:6 Eb5:2 Db5:1 | Bb4:3 Db5:3 Gb5:6 | A4:3 F#5:6 E5:2 D5:1 | C5:3 Eb5:3 D5:6', { v: 0.58, at: 2 }],
      ['mel', 'horn', 'D4:12 | Bb3:6 D4:6 | Eb4:12 | C4:6 A3:6 | Db4:12 | Bb3:6 Db4:6 | D4:6 A3:6 | F#3:6 A3:6', { v: 0.62 }], ['pad', 'trombone:2', '', { lo: 45, hi: 62, v: 0.5 }],
      ['ost', 'flute', '012321012321', { lo: 67, v: 0.36, x: 1 }], ['ost', 'clarinet', '210123210123', { lo: 62, v: 0.36, x: 1 }], ['ost', 'celli', '0.00.02.20.2', { lo: 43, v: 0.68 }], ['ost', 'violas', '0.10.21.20.1', { lo: 55, v: 0.56 }],
      ['bass', 'basses tuba', '=.....x..x..', { lo: 28, v: 0.68, len: 3 }], ['bass', 'timpani', 'x..5..x.x.5.', { lo: 41, v: 0.64 }], ['hit', 'bassdrum.hit', 'x.....6..4..', { v: 0.68 }],
      ['hit', 'k', 'x.....x.....', { v: 0.74 }], ['hit', 's', '...x.....x..', { v: 0.55 }], ['hit', 'snare', '...5..3..7.4', { v: 0.62 }], ['hit', 'h', '..5..5..5..5', { v: 0.5 }],
      ['hit', 'cymbal.crash', 'x...........|............|............|............', { v: 0.6 }], ['dice', 'glockenspiel', 'x..x..x..x..', { lo: 79, v: 0.3 }],
      ['hit', 'taiko.big', 'x.....7.....', { v: 0.72 }], ['hit', 'taiko.hit', '...5.5..x5.6', { v: 0.6 }], ['pad', 'women:2 men:2', '', { lo: 46, hi: 76, v: 0.52, a: 1 }] ] },
    cosmos: { ch: 'Gm|Eb|Bb|F|Gm|Eb|Cm7|D7sus4 D7', p: [
      ['mel', 'violins flute', 'D5:5 C5:1 Bb4:3 D5:3 | G5:9 D5:3 | F5:5 Eb5:1 D5:3 F5:3 | A5:9 F5:3 | Bb5:6 A5:3 G5:3 | D5:9 G5:3 | Eb5:6 D5:3 C5:3 | G5:6 F#5:6', { v: 0.62 }],
      ['ost', 'harp', '012345654321', { lo: 55, v: 0.42, len: 4 }], ['pad', 'violas:2 celli:1 horn:1', '', { lo: 46, hi: 70, v: 0.42, a: 3 }], ['bass', 'basses', '=...........', { lo: 28, v: 0.55, a: 1 }],
      ['dice', 'glockenspiel', 'x..x..x..x..', { lo: 79, v: 0.34 }], ['ost', 'celliPizz', '0..2..0..2..', { lo: 43, v: 0.55 }], ['hit', 'bassdrum.soft', 'x...........', { v: 0.8 }], ['ost', 'marimba', '0.10.21.20.1', { lo: 55, v: 0.42, at: 2, x: 1 }], ['hit', 'k', 'x.....x.....', { v: 0.55, at: 2 }],
      ['mel', 'timpaniRoll', 'r:72 | C3:12 | D3:12', { v: 0.55, cr: 0.2 }], ['hit', 'cymbal.swell', '............ '.repeat(6) + '......x..... ............', { v: 0.55 }],
      ['pad', 'men:2', '', { lo: 43, hi: 60, v: 0.5, a: 4 }], ['mel', 'women', 'Bb4:12 | Bb4:12 | D5:12 | C5:12 | D5:12 | G4:12 | G4:9 Bb4:3 | A4:6 A4:6', { v: 0.55, a: 2 }], ['mel', 'women', 'G4:12 | G4:12 | Bb4:12 | A4:12 | Bb4:12 | Eb4:12 | Eb4:12 | G4:6 F#4:6', { v: 0.45, a: 2 }], ['bass', 'organ', '=...........', { lo: 31, v: 0.34 }], ['hit', 'gong', 'x...........' + '............'.repeat(7), { v: 0.42 }] ] },
    climb: { ch: 'Gm|Ab|Bbm|B|Cm|Db|D7|%', p: [
      ['mel', 'violins', 'G4:3 D5:6 C5:2 Bb4:1 | Ab4:3 Eb5:6 Db5:2 C5:1 | Bb4:3 F5:6 Eb5:2 Db5:1 | B4:3 F#5:6 E5:2 D#5:1 | C5:3 G5:6 F5:2 Eb5:1 | Db5:3 Ab5:6 Gb5:2 F5:1 | D5:3 A5:9 | C6:6 A5:3 F#5:3', { v: 0.78 }],
      ['mel', 'horn', 'G3:3 D4:6 C4:2 Bb3:1 | Ab3:3 Eb4:6 Db4:2 C4:1 | Bb3:3 F4:6 Eb4:2 Db4:1 | B3:3 F#4:6 E4:2 D#4:1 | C4:3 G4:6 F4:2 Eb4:1 | Db4:3 Ab4:6 Gb4:2 F4:1 | D4:3 A4:9 | F#4:6 A4:3 C5:3', { v: 0.72 }],
      ['pad', 'trombone:2 trumpet:1', '', { lo: 48, hi: 74, v: 0.55, at: 2 }], ['ost', 'violas celli', '000000000000', { lo: 43, v: 0.6 }], ['ost', 'clarinet oboe', '0.12.30.12.3', { lo: 62, v: 0.4, x: 1 }],
      ['bass', 'basses tuba', 'x..x..x..x..', { lo: 28, v: 0.68, len: 3 }], ['bass', 'timpani', 'x..x..x..x..', { lo: 41, v: 0.6 }], ['hit', 'bassdrum.hit', 'x.....x.....', { v: 0.7 }], ['hit', 'k', 'x..x..x..x..', { v: 0.66 }],
      ['hit', 'snare', '..3..3..3..3|..3..3..3.33|..4..4..4..4|..4..4..4.44|.45.45.45.45|.55.55.55.55|566566566566|677677788999', { v: 0.7 }], ['mel', 'timpaniRoll', 'r:72 | D3:24', { v: 0.7, cr: 0.2 }], ['hit', 'cymbal.swell', '............ '.repeat(6) + 'x........... ............', { v: 0.7 }], ['hit', 'cymbal.crash', 'x...........' + '............'.repeat(7), { v: 0.6 }],
      ['pad', 'women:3 men:2', '', { lo: 46, hi: 78, v: 0.6, a: 1 }], ['pad', 'organ:3', '', { lo: 50, hi: 74, v: 0.46, x: 1 }], ['bass', 'organ', '=...........', { lo: 31, v: 0.5 }], ['hit', 'taiko.big', 'x.....x.....', { v: 0.74 }], ['hit', 'taiko.hit', '...5..5..5..|...5..5..5..|...6..6..6..|...6..6..6..|..67..67..67|..67..67..67|.78.78.78.78|787878889999', { v: 0.7 }] ] },
    full: { ch: 'Gm|%|Eb|F|Bbm|Gb|D/F#|D7', p: [
      ['mel', 'violins', 'G5:3 D5:6 C5:2 Bb4:1 | A5:3 Bb5:3 G5:6 | G5:3 Eb5:6 D5:2 C5:1 | A5:3 C6:3 F5:6 | Bb5:3 F5:6 Eb5:2 Db5:1 | Bb5:3 Db6:3 Gb5:6 | A5:3 F#5:6 E5:2 D5:1 | C6:3 Eb6:3 D6:6', { v: 0.78 }],
      ['mel', 'trumpet', 'G4:3 D5:6 C5:2 Bb4:1 | A4:3 Bb4:3 G4:6 | G4:3 Eb5:6 D5:2 C5:1 | A4:3 C5:3 F5:6 | Bb4:3 F5:6 Eb5:2 Db5:1 | Bb4:3 Db5:3 Gb5:6 | A4:3 F#5:6 E5:2 D5:1 | C5:3 Eb5:3 D5:6', { v: 0.72 }],
      ['mel', 'horn', 'D4:5 C4:1 Bb3:3 D4:3 | G4:12 | Bb3:5 Ab3:1 G3:3 Bb3:3 | C4:12 | Db4:5 C4:1 Bb3:3 Db4:3 | Gb4:12 | F#4:6 A4:6 | C4:6 F#4:6', { v: 0.72 }], ['pad', 'trombone:2', '', { lo: 45, hi: 62, v: 0.6 }],
      ['ost', 'flute', '012321012321', { lo: 67, v: 0.42, x: 1 }], ['ost', 'clarinet oboe', '210123210123', { lo: 62, v: 0.4, x: 1 }], ['ost', 'celli', '0.00.02.20.2', { lo: 43, v: 0.7 }], ['ost', 'violas', '0.10.21.20.1', { lo: 55, v: 0.6 }],
      ['bass', 'basses tuba', '=.....x..x..', { lo: 28, v: 0.72, len: 3 }], ['bass', 'timpani', 'x..5..x.x.x.', { lo: 41, v: 0.7 }], ['hit', 'bassdrum.hit', 'x.....x..5..', { v: 0.75 }],
      ['hit', 'k', 'x.....x.....', { v: 0.8 }], ['hit', 's', '...x.....x..', { v: 0.6 }], ['hit', 'snare', '..45..3.47.5', { v: 0.66 }], ['hit', 'h', '..5..5..5..5', { v: 0.55 }],
      ['hit', 'cymbal.crash', 'x...........|............', { v: 0.62 }], ['dice', 'glockenspiel', 'x..x..x..x..', { lo: 79, v: 0.36 }], ['ost', 'harp', '012345678765', { lo: 43, v: 0.4, len: 3, x: 1 }],
      ['pad', 'women:3 men:2', '', { lo: 46, hi: 78, v: 0.68, a: 0.6 }], ['pad', 'organ:3', '', { lo: 50, hi: 74, v: 0.5, x: 1 }], ['bass', 'organ', '=...........', { lo: 31, v: 0.55 }], ['hit', 'taiko.big', 'x.....x.....', { v: 0.8 }], ['hit', 'taiko.hit', '...6.6..x6.7', { v: 0.68 }], ['hit', 'gong', 'x...........' + '............'.repeat(7), { v: 0.55 }] ] },
  } },
};

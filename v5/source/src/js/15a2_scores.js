// ---------- the scores ----------
// The title's tune (TRACKS.menu.mel) runs through the whole game: every chapter plays its own version of it, in its own key,
// scale, speed and colours. A boss has a theme of its own, with the tune's opening hidden in it. Everywhere, real instruments
// share the room with the laboratory: a Geiger counter, a soft sequencer, blips and a theremin. compileScore says how to read these.
const ONCE = n => ('.'.repeat(n) + ' ').repeat(7); // the other seven bars, for something that sounds once in eight
// the Celestial Die's own theme: short, LONG, two quick ones, and each throw leaps further than the last
const CAST = 'G4:3 D5:6 C5:2 Bb4:1 | A4:3 Bb4:3 G4:6 | G4:3 Eb5:6 D5:2 C5:1 | A4:3 C5:3 F5:6 | Bb4:3 F5:6 Eb5:2 Db5:1 | Bb4:3 Db5:3 Gb5:6 | A4:3 F#5:6 E5:2 D5:1 | C5:3 Eb5:3 D5:6';
const SCORES = {
  // Superposition: a quiet evening in the lab. A counter ticks and an upright piano remembers the tune; a clarinet takes it for a
  // stroll on tiptoe; a theremin sings to itself in the dark; everyone plays it warmly, low and close; the piano is left alone.
  menu: { name: 'menu', bpm: 76, bar: 16, root: 45, scale: 'minor', form: ['lab', 'tune', 'stroll', 'deep', 'warm', 'rest'], sec: {
    lab: { ch: 'Am7|%|Fmaj7|%|Am7|%|Fmaj7|Em7', p: [
      ['hit', 'tick', '2.1.3.1.2.1.4.1.', { v: 0.9 }], ['ost', 'blip', '....4.......7.......5.......4...', { lo: 57, v: 0.36 }],
      ['ost', 'piano', '0...2...4...3...', { lo: 45, v: 0.42, len: 8 }], ['mel', 'piano', 'r:32 | r:32 | E5:6 D5:2 C5:4 E5:4 | A5:12 r:4 | F5:6 E5:2 C5:4 A4:4 | B4:12 r:4', { v: 0.42 }],
      ['pad', 'oohs:2', '', { lo: 57, hi: 72, v: 0.4, a: 4 }], ['pad', 'violas:1 celli:1', '', { lo: 45, hi: 64, v: 0.34, a: 4 }], ['bass', 'basses', '=...............', { lo: 28, v: 0.4, a: 3 }] ] },
    tune: { ch: 'Am7|%|Fmaj7|%|Cadd9|%|G|Em7', p: [
      ['theme', 'piano', '', { o: 24, v: 0.56 }], ['theme', 'vibes', '', { o: 12, second: 1, v: 0.42 }], ['ost', 'piano', '0.2.4.3.2.4.3.2.', { lo: 45, v: 0.38, len: 5 }],
      ['pad', 'oohs:2', '', { lo: 57, hi: 72, v: 0.4, a: 3 }], ['pad', 'violas:1 celli:1', '', { lo: 45, hi: 64, v: 0.36, a: 3 }], ['bass', 'basses', '=...............', { lo: 28, v: 0.42, a: 2 }],
      ['bass', 'celliPizz', 'x.......7.......', { lo: 40, v: 0.5 }], ['ost', 'pulse', '0...0.0.2...0.0.', { lo: 45, v: 0.32 }], ['ost', 'blip', '..4.......5.......7.......5.....', { lo: 57, v: 0.32 }], ['hit', 'tick', '2.1.2.1.3.1.2.1.', { v: 0.8 }] ] },
    stroll: { ch: 'Am7|D7/F#|Fmaj7|Dm7|C|Am7|Dm7 G7|E7sus4 E7', p: [
      ['theme', 'clarinet', '', { o: 12, v: 0.64 }], ['theme', 'flute', '', { o: 12, second: 1, v: 0.46 }],
      ['mel', 'bassoon', 'A2:2 r:2 C3:2 r:2 E3:2 r:2 D#3:1 E3:3 | F#2:2 r:2 A2:2 r:2 D3:4 C3:4 | F2:2 r:2 A2:2 r:2 C3:2 r:2 B2:1 C3:3 | D3:2 r:2 F3:2 r:2 A2:4 r:4 | C3:2 r:2 E3:2 r:2 G3:2 r:2 F#3:1 G3:3 | A2:2 r:2 C3:2 r:2 E3:4 D3:4 | D3:2 r:2 F3:2 r:2 G2:2 r:2 B2:2 r:2 | E3:2 r:2 B2:2 r:2 E3:4 r:4', { v: 0.5 }],
      ['ost', 'celliPizz', '0...2...3...2...', { lo: 40, v: 0.62, len: 2 }], ['ost', 'violinsPizz', '..3...3...4...3.', { lo: 57, v: 0.5 }], ['ost', 'marimba', '..4..5..4..5..3.', { lo: 52, v: 0.4 }],
      ['mel', 'celesta', 'r:48 | r:4 F5:2 A5:2 C6:4 A5:4 | r:48 | r:8 E5:2 G#5:2 B5:4', { v: 0.5 }], ['pad', 'violas:2 oohs:1', '', { lo: 50, hi: 69, v: 0.34, a: 3 }],
      ['ost', 'pulse', '0.0.3.0.0.2.0.3.', { lo: 45, v: 0.34 }], ['hit', 'h', '..3...2...3...2.', { v: 0.6 }], ['hit', 'k', 'x.......x.......', { v: 0.28 }], ['hit', 'woodblock.claves', '......4.......3.', { v: 0.3 }], ['hit', 'tick', '1.1.1.1.1.1.2.1.', { v: 0.8 }] ] },
    deep: { ch: 'Dm|Bbmaj7|Gm|A7sus4 A7|Dm|F|Bb|E7sus4 E7', p: [
      ['mel', 'theremin', 'A4:6 G4:2 F4:4 A4:4 | D5:12 C5:4 | Bb4:6 A4:2 G4:4 Bb4:4 | A4:14 r:2 | A4:6 G4:2 F4:4 A4:4 | C5:12 A4:4 | Bb4:8 D5:8 | E5:8 D5:4 B4:4', { v: 0.56 }],
      ['mel', 'celli', 'D3:16 | F3:8 D3:8 | Bb3:12 A3:4 | G3:8 C#3:8 | D3:12 E3:4 | F3:8 A3:8 | Bb3:8 F3:8 | A3:8 G#3:8', { v: 0.55, a: 1 }], ['ost', 'vibes', '0.2.4.3.5.4.3.2.', { lo: 50, v: 0.42, len: 6 }],
      ['pad', 'oohs:3', '', { lo: 55, hi: 74, v: 0.46, a: 2 }], ['pad', 'choir:2', '', { lo: 43, hi: 58, v: 0.4, a: 2 }], ['bass', 'basses', '=...............', { lo: 28, v: 0.48, a: 1 }], ['ost', 'harp', '0123456......... ................', { lo: 50, v: 0.34, len: 8 }],
      ['hit', 'bassdrum.soft', 'x............... ................', { v: 0.5 }], ['ost', 'pulse', '0.......0.0.....', { lo: 38, v: 0.36 }], ['ost', 'blip', '4.......7..5....', { lo: 57, v: 0.3 }], ['hit', 'tick', '5.2.4.2.6.2.4.3.', { v: 0.9 }] ] },
    warm: { ch: 'Am7|Am/G|Fmaj7|Dm7|C/E|C|G|E7sus4 E7/G#', p: [
      ['theme', 'celli horn', '', { o: 12, v: 0.64 }], ['theme', 'violins', '', { o: 12, v: 0.56 }], ['theme', 'vibes', '', { o: 24, second: 1, v: 0.36 }], ['theme', 'piano', '', { o: 24, v: 0.44 }],
      ['ost', 'piano', '0.2.4.5.6.5.4.2.', { lo: 45, v: 0.44, len: 5 }], ['ost', 'harp', '..3...5...4...6.', { lo: 57, v: 0.34, len: 5 }], ['pad', 'choir:3', '', { lo: 48, hi: 72, v: 0.56, a: 2 }], ['pad', 'violas:2', '', { lo: 50, hi: 67, v: 0.42, a: 2 }], ['pad', 'organ:2', '', { lo: 45, hi: 62, v: 0.26, a: 2, x: 1 }],
      ['bass', 'basses', '=.......=.......', { lo: 28, v: 0.52, a: 0.5 }], ['bass', 'celliPizz', 'x.....7.x...6...', { lo: 40, v: 0.52 }], ['bass', 'timpani', 'x...............', { lo: 40, v: 0.36 }], ['hit', 'bassdrum.soft', 'x...............', { v: 0.5 }], ['hit', 'cymbal.soft', 'x............... ' + ONCE(16), { v: 0.4 }],
      ['mel', 'celesta', 'r:48 | r:8 C6:4 A5:4 | r:48 | r:8 B5:4 G#5:4', { v: 0.46 }], ['ost', 'pulse', '0.0.3.0.2.0.3.2.', { lo: 45, v: 0.34 }], ['ost', 'blip', '..4.......5.......7.......5.....', { lo: 57, v: 0.28 }], ['hit', 'h', '..2...2...2...2.', { v: 0.55 }], ['hit', 'tick', '1.1.2.1.1.1.2.1.', { v: 0.8 }] ] },
    rest: { ch: 'Am7|%|Fmaj7|%|Dm7|Em7|Am|%', p: [
      ['mel', 'piano', 'E5:6 D5:2 C5:4 E5:4 | A5:12 r:4 | C5:6 B4:2 A4:4 C5:4 | E5:12 r:4 | F5:4 E5:4 D5:4 C5:4 | B4:8 G4:4 B4:4 | A4:16 | r:16', { v: 0.46 }], ['ost', 'piano', '0...2...4...3...', { lo: 45, v: 0.38, len: 8 }],
      ['mel', 'celesta', 'r:16 | r:8 E6:2 C6:2 A5:4 | r:16 | r:8 C6:2 A5:2 F5:4 | r:32 | r:4 E5:2 A5:2 C6:4 E6:4 | r:16', { v: 0.42 }], ['pad', 'oohs:2', '', { lo: 57, hi: 72, v: 0.38, a: 2 }], ['pad', 'violas:1 celli:1', '', { lo: 45, hi: 64, v: 0.34, a: 2 }],
      ['bass', 'basses', '=...............', { lo: 28, v: 0.42, a: 1 }], ['ost', 'blip', '....4.......7.......5.......4...', { lo: 57, v: 0.3 }], ['hit', 'tick', '2.1.2.1.2.1.3.1.', { v: 0.9 }] ] },
  } },

  // Chapter I, Measurement: the detector is on. The tune arrives over a restless pulse, sinks into loops of three, five and seven
  // steps that never line up while a theremin sings above them, comes back as a canon with itself, and then all at once.
  ch1: { name: 'ch1', bpm: 96, bar: 16, root: 40, scale: 'phrygian', form: ['probe', 'theme', 'run', 'deep', 'canon', 'full'], loop: 1, sec: {
    probe: { ch: 'Em|%|F/E|%|Em|F/E|%|Em', p: [
      ['hit', 'tick', '5.3.5.3.7.3.5.3.', { v: 0.9 }], ['ost', 'blip', '4.....5.....4...', { lo: 52, v: 0.42 }], ['ost', 'piano', '0.....0.2...1...', { lo: 40, v: 0.52, len: 4 }], ['ost', 'celliPizz', '0.....0.2...1...', { lo: 40, v: 0.52, len: 3 }], ['bass', 'basses', '=...............', { lo: 28, v: 0.45, a: 2 }],
      ['mel', 'clarinet', 'B3:6 A3:2 G3:4 B3:4 | E4:12 r:4 | r:32 | B3:6 A3:2 G3:4 B3:4 | F4:12 E4:4 | r:32', { v: 0.6 }], ['mel', 'celesta', 'r:32 | A5:4 G5:2 F5:2 r:8 | r:48 | C6:4 A5:2 F5:2 r:8 | r:16', { v: 0.44 }],
      ['pad', 'oohs:2 violas:1', '', { lo: 52, hi: 69, v: 0.4, a: 3 }], ['ost', 'pulse', '0.0.1.0.0.0.2.0.', { lo: 40, v: 0.42 }],
      ['ost', 'violas', '0.0.1.0.0.0.2.0.', { lo: 52, v: 0.5, at: 2 }], ['hit', 'k', 'x.......x..x....', { v: 0.5, at: 2 }], ['hit', 's', '....x.......x...', { v: 0.28, at: 2 }], ['bass', 'timpani', 'x.........5.....', { lo: 40, v: 0.45, at: 3 }] ] },
    theme: { ch: 'Em|%|C|%|G|%|Dm|Am', p: [
      ['theme', 'oboe', '', { o: 24, v: 0.56 }], ['theme', 'clarinet', '', { o: 12, second: 1, v: 0.5 }], ['theme', 'violins', '', { o: 24, v: 0.52, at: 2 }],
      ['pad', 'violas:2 celli:1', '', { lo: 47, hi: 69, v: 0.38, a: 2 }], ['pad', 'choir:2', '', { lo: 52, hi: 69, v: 0.46, a: 2 }], ['bass', 'basses celliPizz', 'x.....x...x.....', { lo: 28, v: 0.56, len: 4 }],
      ['ost', 'pulse', '0.0.2.0.0.1.0.2.', { lo: 40, v: 0.42 }], ['ost', 'blip', '..4.......5.....', { lo: 52, v: 0.34 }], ['hit', 'tick', '3.2.3.2.5.2.3.2.', { v: 0.9 }],
      ['ost', 'celli', '0..2..0.2..0..2.', { lo: 40, v: 0.56, at: 2 }], ['ost', 'violas', '0.1.0.2.0.1.0.2.', { lo: 55, v: 0.45, at: 2 }], ['pad', 'horn:2', '', { lo: 50, hi: 65, v: 0.45, at: 3, a: 2 }],
      ['hit', 'k', 'x.......x..x....', { v: 0.55, at: 2 }], ['hit', 's', '....x.......x...', { v: 0.36, at: 2 }], ['hit', 'h', '..4...4...4...4.', { v: 0.5, at: 2 }],
      ['bass', 'timpani', 'x.......x.7.....', { lo: 40, v: 0.5, at: 3 }], ['ost', 'harp', '3.4.5.4.', { lo: 52, v: 0.36, len: 4, q: 2 }], ['hit', 'cymbal.soft', 'x............... ' + ONCE(16), { v: 0.42 }] ] },
    run: { ch: 'Em|Em/D|C|Am7|G/B|G|Dm/F|Esus4', p: [
      ['theme', 'violins', '', { o: 24, v: 0.66 }], ['theme', 'horn', '', { o: 12, v: 0.5 }], ['theme', 'vibes', '', { o: 24, second: 1, v: 0.42 }], ['theme', 'trumpet', '', { o: 12, v: 0.52, at: 3 }],
      ['mel', 'violas', 'G3:8 B3:8 | B3:8 G3:8 | E3:8 G3:8 | C4:12 B3:4 | B3:8 D4:8 | D4:12 B3:4 | A3:8 D4:8 | B3:8 A3:8', { v: 0.55, a: 1 }],
      ['ost', 'piano', '0..0..0.0..0..0.', { lo: 40, v: 0.5, len: 2 }], ['ost', 'celli', '0..0..0.0..0..0.', { lo: 40, v: 0.55, at: 2 }], ['ost', 'pulse', '0020010200200102', { lo: 40, v: 0.42 }], ['pad', 'choir:3', '', { lo: 48, hi: 69, v: 0.52, a: 1.5 }],
      ['bass', 'basses', '=.....x...x.....', { lo: 28, v: 0.56, len: 4 }], ['bass', 'celliPizz', 'x.....x...x.....', { lo: 40, v: 0.55 }], ['pad', 'trombone:2', '', { lo: 45, hi: 60, v: 0.42, at: 3, a: 1 }],
      ['hit', 'k', 'x.......x..x....', { v: 0.58, at: 2 }], ['hit', 's', '....x.......x...', { v: 0.4, at: 2 }], ['hit', 'h', '..4...4...4...4.', { v: 0.5, at: 2 }], ['bass', 'timpani', 'x.......x.7.....', { lo: 40, v: 0.52, at: 3 }], ['hit', 'tick', '3.2.3.2.4.2.3.2.', { v: 0.9 }],
      ['ost', 'harp', '3.4.5.6.', { lo: 52, v: 0.36, len: 4, q: 2 }], ['mel', 'celesta', 'r:16 | E5:8 B5:8 | r:16 | G5:16 | r:16 | G5:8 D6:8 | r:16 | A5:16', { v: 0.44, q: 2 }] ] },
    deep: { ch: 'Em|%|F|%|G|%|Am|B7', p: [
      ['ost', 'marimba', '0..1..2..1..', { lo: 52, v: 0.5, len: 3 }], ['ost', 'harp', '3..2...', { lo: 52, v: 0.42, len: 5 }], ['dice', 'blip', '....x.....', { lo: 64, v: 0.38 }], ['ost', 'violinsPizz', '3.4..', { lo: 55, v: 0.42, at: 2 }],
      ['mel', 'theremin', 'B4:12 A4:4 | G4:8 B4:8 | C5:12 B4:4 | A4:8 C5:8 | D5:12 C5:4 | B4:8 D5:8 | E5:8 C5:8 | D#5:8 F#5:8', { v: 0.52 }],
      ['mel', 'bassoon celli', 'B2:12 A2:4 | G2:8 B2:8 | C3:12 B2:4 | A2:8 C3:8 | D3:12 C3:4 | B2:8 D3:8 | E3:8 C3:8 | D#3:8 F#3:8', { v: 0.62 }], ['mel', 'horn', 'B3:12 A3:4 | G3:8 B3:8 | C4:12 B3:4 | A3:8 C4:8 | D4:12 C4:4 | B3:8 D4:8 | E4:8 C4:8 | D#4:8 F#4:8', { v: 0.52, at: 2 }],
      ['bass', 'basses tuba', '=...............', { lo: 28, v: 0.52, a: 0.5 }], ['pad', 'oohs:3', '', { lo: 55, hi: 74, v: 0.46, a: 3 }], ['pad', 'choir:2', '', { lo: 43, hi: 59, v: 0.42, a: 3 }], ['hit', 'bassdrum.hit', 'x.........5.....', { v: 0.5, at: 2 }], ['hit', 'tick', '6.3.6.3.8.3.6.3.', { v: 0.9 }],
      ['hit', 'k', 'x.......x.......', { v: 0.45, at: 2 }], ['mel', 'snareRoll', 'r:96 | C4:32', { v: 0.4, cr: 0.1, at: 2 }], ['hit', 'cymbal.swell', '................ '.repeat(6) + '......x......... ................', { v: 0.42 }] ] },
    canon: { ch: 'Em|%|C|%|G|%|Dm|%', p: [
      ['theme', 'violins', '', { o: 24, v: 0.6 }], ['theme', 'celli', '', { o: 12, late: 16, v: 0.62 }], ['theme', 'bassoon', '', { o: 12, late: 16, v: 0.45, at: 2 }], ['theme', 'oboe', '', { o: 24, v: 0.38, at: 2 }],
      ['ost', 'piano', '0.1.2.1.3.2.1.2.', { lo: 52, v: 0.42, len: 4 }], ['bass', 'basses', '=.......=.......', { lo: 28, v: 0.5, a: 0.5 }], ['ost', 'violinsPizz', '..2...1...3...2.', { lo: 55, v: 0.45 }], ['pad', 'oohs:2 violas:1', '', { lo: 52, hi: 70, v: 0.44, a: 3 }], ['ost', 'pulse', '0...0.0.1...0.2.', { lo: 40, v: 0.4 }], ['ost', 'blip', '....5.......4...', { lo: 52, v: 0.32 }],
      ['hit', 'k', 'x.......x..x....', { v: 0.5, at: 2 }], ['hit', 's', '....x.......x...', { v: 0.32, at: 2 }], ['ost', 'violas', '0.0.1.0.0.0.2.0.', { lo: 52, v: 0.4, at: 2 }], ['hit', 'h', '..4...4...4...4.', { v: 0.45, at: 2 }], ['bass', 'timpani', 'x.......x.......', { lo: 40, v: 0.45, at: 3 }], ['hit', 'tick', '3.2.3.2.4.2.3.2.', { v: 0.8 }] ] },
    full: { ch: 'Em|Em/D|C|Am7|G/B|G|Dm/F|Esus4', p: [
      ['theme', 'violins', '', { o: 24, v: 0.72 }], ['theme', 'trumpet', '', { o: 12, v: 0.6, at: 2 }], ['theme', 'horn', '', { o: 12, v: 0.62 }], ['theme', 'vibes', '', { o: 24, second: 1, v: 0.44 }],
      ['pad', 'choir:4', '', { lo: 48, hi: 74, v: 0.66, a: 1 }], ['pad', 'organ:2', '', { lo: 45, hi: 62, v: 0.4, at: 3, a: 1, x: 1 }], ['ost', 'violas', '0120210201202102', { lo: 52, v: 0.5 }], ['ost', 'celli piano', '0.0202.00.0202.0', { lo: 40, v: 0.56, at: 2 }], ['pad', 'trombone:2', '', { lo: 45, hi: 60, v: 0.48, at: 2, a: 0.5 }],
      ['bass', 'basses tuba', '=.....x...x.....', { lo: 28, v: 0.6, len: 4 }], ['bass', 'timpani', 'x.....7.x.x...7.', { lo: 40, v: 0.52, at: 2 }], ['ost', 'pulse', '0020010200200102', { lo: 40, v: 0.44 }], ['hit', 'k', 'x.....x.x..x....', { v: 0.6, at: 2 }], ['hit', 's', '....x.......x..5', { v: 0.45, at: 2 }], ['hit', 'snare', '..3...3...3.3.45', { v: 0.42, at: 3 }],
      ['hit', 'taiko.big', 'x............... ..........6.....', { v: 0.55, at: 2 }], ['hit', 'taiko.hit', '......4...5..6.. ......4.....5.67', { v: 0.45, at: 3 }], ['hit', 'h', '..4...4...4...4.', { v: 0.5, at: 2 }], ['hit', 'cymbal.crash', 'x............... ' + ONCE(16), { v: 0.42, at: 2 }], ['hit', 'tick', '3.2.3.2.4.2.3.2.', { v: 0.9 }],
      ['ost', 'harp', '0123432101234321', { lo: 52, v: 0.36, len: 3, q: 2 }], ['mel', 'celesta', 'B5:8 r:8 | E5:8 B5:8 | C6:8 r:8 | G5:16 | D6:8 r:8 | G5:8 D6:8 | F5:8 r:8 | A5:16', { v: 0.44 }] ] },
  } },

  // The Celestial Die: every bar throws the same figure through keys that have no business being next to each other, while a readout
  // rolls random numbers. Each phase jumps ahead; the last one lifts the whole orchestra a tone, into the title's own key.
  'boss:die': { name: 'boss:die', bpm: 120, div: 3, bar: 12, root: 43, scale: 'minor', form: ['roll', 'cast', 'chase', 'cosmos', 'climb', 'full'], loop: 1, jump: { 2: 'climb', 3: 'full' }, lift: { 3: 2 }, sec: {
    roll: { ch: 'Gm|%|Eb/G|D7/F#', p: [
      ['mel', 'timpani', 'G2:6 G2:3 D3:3 | G2:3 r:3 G2:3 D3:3 | G2:6 G2:3 D3:3 | F#2:3 F#2:3 A2:3 D3:3', { v: 0.66 }], ['hit', 'gong', 'x...........|............|............|............', { v: 0.6 }],
      ['hit', 'taiko.big', 'x...........|x...........|x.....x.....|x..x..x..x..', { v: 0.72 }], ['hit', 'taiko.hit', '......x..6..|......x..6..|...4.5...678|.45.45.67789', { v: 0.6 }], ['hit', 'bassdrum.hit', 'x.....x.....', { v: 0.55 }],
      ['mel', 'choir', 'G3+D4:12 | Bb3+D4:9 A3+C4:3 | G3+Eb4:12 | A3+C4:12', { v: 0.8, a: 0.4 }], ['mel', 'tuba trombone', 'G2:12 | Bb2:9 A2:3 | G2:12 | F#2:12', { v: 0.62 }], ['mel', 'piano', 'G1+G2:12 | Bb1+Bb2:9 A1+A2:3 | G1+G2:12 | F#1+F#2:12', { v: 0.72 }], ['mel', 'horn', 'G3:12 | D4:9 C4:3 | Bb3:12 | C4:12', { v: 0.62, cr: 0.4 }],
      ['ost', 'celli', '0.00.02.20.2', { lo: 43, v: 0.6 }], ['ost', 'violas', '0.00.02.20.2', { lo: 55, v: 0.45 }], ['ost', 'pulse', '0.00.02.20.2', { lo: 43, v: 0.46 }], ['bass', 'basses', '=...........', { lo: 28, v: 0.58 }],
      ['dice', 'blip', 'x..x..x..x..', { lo: 67, v: 0.42 }], ['mel', 'snareRoll', 'r:24 | C4:24', { v: 0.42, cr: 0.1 }], ['hit', 'k', 'x.....x.....', { v: 0.6 }] ] },
    cast: { ch: 'Gm|%|Eb|F|Bbm|Gb|D/F#|D7', p: [
      ['mel', 'horn trombone', CAST, { o: -12, v: 0.72 }], ['mel', 'trumpet', CAST, { o: -12, v: 0.55, at: 2 }], ['pad', 'choir:3', '', { lo: 50, hi: 72, v: 0.6, a: 1 }],
      ['ost', 'celli piano', '0.00.02.20.2', { lo: 43, v: 0.58 }], ['ost', 'violas', '0.10.21.20.1', { lo: 55, v: 0.5 }], ['ost', 'pulse', '0.00.02.20.2', { lo: 43, v: 0.44 }], ['bass', 'basses tuba', '=.....x..x..', { lo: 28, v: 0.6, len: 3 }],
      ['pad', 'violins:2', '', { lo: 62, hi: 77, v: 0.42, a: 1 }], ['bass', 'timpani', 'x.....x.x...', { lo: 41, v: 0.55 }], ['hit', 'taiko.big', 'x...........', { v: 0.66 }], ['hit', 'taiko.hit', '......x..5.6', { v: 0.52 }],
      ['hit', 'k', 'x.....x.....', { v: 0.62 }], ['hit', 's', '...x.....x..', { v: 0.42 }], ['hit', 'snare', '...5..3..7.4', { v: 0.5, at: 2 }], ['hit', 'h', '..4..4..4..4', { v: 0.5, at: 2 }], ['hit', 'cymbal.crash', 'x........... ' + ONCE(12), { v: 0.46 }], ['dice', 'blip', 'x.....x..x..', { lo: 67, v: 0.38 }] ] },
    chase: { ch: 'Gm|%|Eb|F|Bbm|Gb|D/F#|D7', p: [
      ['mel', 'violins', CAST, { v: 0.76 }], ['mel', 'trumpet', CAST, { o: -12, v: 0.62, at: 2 }], ['mel', 'horn', 'D4:12 | Bb3:6 D4:6 | Eb4:12 | C4:6 A3:6 | Db4:12 | Bb3:6 Db4:6 | D4:6 A3:6 | F#3:6 A3:6', { v: 0.58 }], ['pad', 'choir:4', '', { lo: 48, hi: 74, v: 0.64, a: 0.8 }], ['pad', 'trombone:2', '', { lo: 45, hi: 62, v: 0.45, a: 0.5 }],
      ['ost', 'clarinet', '012321012321', { lo: 55, v: 0.42, x: 1 }], ['ost', 'celli piano', '0.00.02.20.2', { lo: 43, v: 0.6 }], ['ost', 'violas', '0.10.21.20.1', { lo: 55, v: 0.5 }], ['ost', 'pulse', '010210310210', { lo: 43, v: 0.44 }],
      ['bass', 'basses tuba', '=.....x..x..', { lo: 28, v: 0.62, len: 3 }], ['bass', 'timpani', 'x..5..x.x.5.', { lo: 41, v: 0.56 }], ['hit', 'taiko.big', 'x.....7.....', { v: 0.68 }], ['hit', 'taiko.hit', '...5.5..x5.6', { v: 0.54 }],
      ['hit', 'k', 'x.....x.....', { v: 0.64 }], ['hit', 's', '...x.....x..', { v: 0.45 }], ['hit', 'snare', '...5..3..7.4', { v: 0.5 }], ['hit', 'h', '..4..4..4..4', { v: 0.5 }], ['hit', 'cymbal.crash', 'x........... ' + ONCE(12), { v: 0.46 }], ['dice', 'blip', 'x..x..x..x..', { lo: 67, v: 0.36 }] ] },
    cosmos: { ch: 'Gm|Eb|Bb|F|Gm|Eb|Cm7|D7sus4 D7', p: [
      ['mel', 'theremin', 'D5:5 C5:1 Bb4:3 D5:3 | G5:9 D5:3 | F5:5 Eb5:1 D5:3 F5:3 | A5:9 F5:3 | Bb5:6 A5:3 G5:3 | D5:9 G5:3 | Eb5:6 D5:3 C5:3 | G5:6 F#5:6', { o: -12, v: 0.6 }], ['mel', 'violins', 'D5:5 C5:1 Bb4:3 D5:3 | G5:9 D5:3 | F5:5 Eb5:1 D5:3 F5:3 | A5:9 F5:3 | Bb5:6 A5:3 G5:3 | D5:9 G5:3 | Eb5:6 D5:3 C5:3 | G5:6 F#5:6', { v: 0.42, at: 2 }],
      ['mel', 'choir', 'G4+Bb4:12 | G4+Bb4:12 | Bb4+D5:12 | A4+C5:12 | Bb4+D5:12 | G4+Bb4:12 | Eb4+G4:9 G4+Bb4:3 | G4+A4:6 F#4+A4:6', { v: 0.62, a: 1.5 }], ['pad', 'choir:2', '', { lo: 43, hi: 58, v: 0.5, a: 2 }], ['ost', 'harp', '012345654321', { lo: 50, v: 0.42, len: 4 }], ['ost', 'piano', '0.....2.....', { lo: 31, v: 0.5, len: 6 }],
      ['pad', 'violas:2 celli:1', '', { lo: 46, hi: 67, v: 0.4, a: 2 }], ['bass', 'basses organ', '=...........', { lo: 31, v: 0.46, a: 0.5 }], ['dice', 'celesta', 'x..x..x..x..', { lo: 67, v: 0.46 }], ['ost', 'pulse', '0..2..0..2..', { lo: 43, v: 0.4 }], ['hit', 'bassdrum.soft', 'x...........', { v: 0.65 }], ['ost', 'marimba', '0.10.21.20.1', { lo: 55, v: 0.4, at: 2, x: 1 }], ['hit', 'k', 'x.....x.....', { v: 0.45, at: 2 }],
      ['hit', 'gong', 'x........... ' + ONCE(12), { v: 0.4 }], ['hit', 'tick', '4..3..4..5..', { v: 0.9 }], ['mel', 'timpaniRoll', 'r:72 | C3:12 | D3:12', { v: 0.5, cr: 0.2 }], ['hit', 'cymbal.swell', '............ '.repeat(6) + '......x..... ............', { v: 0.45 }] ] },
    climb: { ch: 'Gm|Ab|Bbm|B|Cm|Db|D7|%', p: [
      ['mel', 'violins', 'G4:3 D5:6 C5:2 Bb4:1 | Ab4:3 Eb5:6 Db5:2 C5:1 | Bb4:3 F5:6 Eb5:2 Db5:1 | B4:3 F#5:6 E5:2 D#5:1 | C5:3 G5:6 F5:2 Eb5:1 | Db5:3 Ab5:6 Gb5:2 F5:1 | D5:3 A5:9 | C6:6 A5:3 F#5:3', { v: 0.68 }],
      ['mel', 'horn trumpet', 'G3:3 D4:6 C4:2 Bb3:1 | Ab3:3 Eb4:6 Db4:2 C4:1 | Bb3:3 F4:6 Eb4:2 Db4:1 | B3:3 F#4:6 E4:2 D#4:1 | C4:3 G4:6 F4:2 Eb4:1 | Db4:3 Ab4:6 Gb4:2 F4:1 | D4:3 A4:9 | F#4:6 A4:3 C5:3', { v: 0.66 }],
      ['pad', 'choir:4', '', { lo: 48, hi: 74, v: 0.72, a: 0.6 }], ['pad', 'organ:3', '', { lo: 50, hi: 69, v: 0.5, x: 1 }], ['bass', 'organ', '=...........', { lo: 36, v: 0.5 }], ['pad', 'trombone:2', '', { lo: 45, hi: 62, v: 0.5, at: 2 }], ['ost', 'violas celli', '000000000000', { lo: 43, v: 0.55 }], ['ost', 'pulse', '012012012012', { lo: 43, v: 0.46 }],
      ['bass', 'basses tuba piano', 'x..x..x..x..', { lo: 28, v: 0.6, len: 3 }], ['bass', 'timpani', 'x..x..x..x..', { lo: 41, v: 0.52 }], ['hit', 'taiko.big', 'x.....x.....', { v: 0.68 }], ['hit', 'taiko.hit', '...5..5..5..|...5..5..5..|...6..6..6..|...6..6..6..|..67..67..67|..67..67..67|.78.78.78.78|787878889999', { v: 0.58 }], ['hit', 'k', 'x..x..x..x..', { v: 0.55 }],
      ['hit', 'snare', '..3..3..3..3|..3..3..3.33|..4..4..4..4|..4..4..4.44|.45.45.45.45|.55.55.55.55|566566566566|677677788999', { v: 0.5 }], ['dice', 'blip', 'x..x..x..x..', { lo: 67, v: 0.36 }], ['mel', 'timpaniRoll', 'r:72 | D3:24', { v: 0.6, cr: 0.2 }], ['hit', 'cymbal.swell', '............ '.repeat(6) + 'x........... ............', { v: 0.5 }], ['hit', 'cymbal.crash', 'x........... ' + ONCE(12), { v: 0.44 }] ] },
    full: { ch: 'Gm|%|Eb|F|Bbm|Gb|D/F#|D7', p: [
      ['mel', 'violins', CAST, { v: 0.8 }], ['mel', 'trumpet', CAST, { o: -12, v: 0.68 }], ['mel', 'horn', 'D4:5 C4:1 Bb3:3 D4:3 | G4:12 | Bb3:5 Ab3:1 G3:3 Bb3:3 | C4:12 | Db4:5 C4:1 Bb3:3 Db4:3 | Gb4:12 | F#4:6 A4:6 | C4:6 F#4:6', { v: 0.64 }],
      ['mel', 'choir', 'G4:12 | Bb4:9 A4:3 | G4:12 | A4:9 C5:3 | Bb4:12 | Db5:9 Bb4:3 | A4:12 | C5:6 D5:6', { v: 0.8, a: 0.5 }], ['pad', 'choir:3', '', { lo: 46, hi: 67, v: 0.7, a: 0.5 }], ['pad', 'organ:3', '', { lo: 50, hi: 69, v: 0.5, x: 1 }], ['bass', 'organ', '=...........', { lo: 36, v: 0.52 }], ['pad', 'trombone:2', '', { lo: 45, hi: 62, v: 0.54 }],
      ['ost', 'clarinet oboe', '012321012321', { lo: 55, v: 0.4, x: 1 }], ['ost', 'celli piano', '0.00.02.20.2', { lo: 43, v: 0.62 }], ['ost', 'violas', '0.10.21.20.1', { lo: 55, v: 0.52 }], ['ost', 'pulse', '010210310210', { lo: 43, v: 0.48 }],
      ['bass', 'basses tuba', '=.....x..x..', { lo: 28, v: 0.64, len: 3 }], ['bass', 'timpani', 'x..5..x.x.x.', { lo: 41, v: 0.6 }], ['hit', 'taiko.big', 'x.....x.....', { v: 0.74 }], ['hit', 'taiko.hit', '...6.6..x6.7', { v: 0.58 }], ['hit', 'gong', 'x........... ' + ONCE(12), { v: 0.5 }],
      ['hit', 'k', 'x.....x.....', { v: 0.7 }], ['hit', 's', '...x.....x..', { v: 0.5 }], ['hit', 'snare', '..45..3.47.5', { v: 0.5 }], ['hit', 'h', '..4..4..4..4', { v: 0.5 }], ['hit', 'cymbal.crash', 'x...........|............|............|............', { v: 0.46 }], ['dice', 'blip', 'x..x..x..x..', { lo: 67, v: 0.4 }], ['ost', 'harp', '012345678765', { lo: 43, v: 0.38, len: 3, x: 1 }] ] },
  } },
};

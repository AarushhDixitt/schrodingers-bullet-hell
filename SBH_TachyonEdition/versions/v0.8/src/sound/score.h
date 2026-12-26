// Scores: how a song is written down (data/sound/scores/*.json), and what becomes of it: a list of notes for every step.
//
//   { "bpm", "div": steps in a beat, "bar": steps in a bar, "root": the key note (MIDI), "scale", "swing": how much later every second step comes,
//     "form": names of the sections in playing order, "loop": where it goes back to at the end,
//     "jump": { boss phase: section }, "lift": { boss phase: semitones up }, "sec": { name: { "ch": chords, "p": parts } } }
// ch: bars split by |; the chords of a bar share it evenly; % holds the last one.   A part is [kind, instruments, what, options]:
//   mel    notes, "E5:6 r:2 G5+B5:8" (length in steps, ! for an accent). A bare number is a note of the scale, 1 its root; plus: -2 adds a
//          voice that many scale notes away; late: so many steps behind (a canon)
//   theme  the title's tune in this song's key and scale. o: semitones up, second: its other voice
//   pad    the chords, held. "violins:2 violas:1" says how many notes each takes; lo, hi: the range
//   comp   the chords, struck together at every x
//   ost    notes of the chord by number, 0 the root, climbing through the octaves; lo: the lowest root, n: 4 with the seventh too
//   bass   the chord's bass note at every x; = holds it to the next one
//   hit    unpitched: "cymbal.crash", or k s h for kick, snare and hat. x or 1 to 9: how hard (for tick: how likely)
//   dice   a random one of six notes of the chord at every x
// options: v how hard (0 to 1), at and to the lowest and highest level it plays at, q cats in superposition needed, len, a attack, cr crescendo, x left out on phones
#pragma once
#include "core/json.h"

struct Strike {
  int who = 0; float note = 0, len = 1, v = 0.5f, attack = -1, swell = -1, from = 0; float six[6]; bool dice = false, big = false; u8 at = 1, to = 9, cats = 0; // who: see Orchestra. from: the note before, for instruments that slide. big: not on phones
  string what;                                           // the kind of beat ("crash" in "cymbal.crash")
};
struct Section { string name; int len = 0; vector<vector<Strike>> at; };
struct Score {
  string id; double bpm = 90, swing = 0; int div = 4, bar = 16, root = 45, loop = 0; vector<Section> sections; vector<int> form; int jump[4] = {-1, -1, -1, -1}, lift[4] = {0, 0, 0, 0}; // by boss phase. jump: a place in the form
  vector<int> players;                                   // every instrument that plays in it
};
namespace scores { std::shared_ptr<Score> read(const string& id); } // "ch3", "boss:die"
inline double hertz(double midi) { return 440 * std::exp2((midi - 69) / 12); }

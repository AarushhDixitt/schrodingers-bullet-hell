// The orchestra: recorded instruments, the machines of the laboratory (made on the spot), and a drum kit.
#pragma once
#include "sound/mixer.h"
#include "core/rng.h"

struct Instrument {
  string name; double loud = 1, attack = 0, release = 0.3, rings = 0; bool unpitched = false; vector<std::unique_ptr<Recording>> takes; // rings: how long a plucked note sounds at least
  enum Kind : u8 { Recorded, Machine, Drum } kind = Recorded; float pan = 0, hall = 0.5f; bool echoes = false;
};
struct Played { double note = 0, t = 0, length = 0.3, v = 0.5, attack = -1, swell = -1, from = 0; const string* what = nullptr; u8 band = 0; double beat = 1.5; }; // beat: beats a second, for the wobble

namespace orchestra {
void load();                                             // the list. The recordings come later
int find(const string& name);                            // its number, or -1
Instrument& at(int i); int count();
void fetch(const vector<int>& who);                      // starts reading their recordings, if that hasn't happened yet
bool loaded(const vector<int>& who);                     // are they all there?
void read(Recording& r, const string& folder);           // in the background
void play(int who, const Played& p, Rng& rng);           // on the sound thread
}

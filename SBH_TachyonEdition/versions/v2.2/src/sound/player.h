// The player reads a score step by step and lets the orchestra play it. How many instruments join in follows the fight:
// more in a crowded fight, and with every phase of a boss. One Song is one piece that is playing.
#pragma once
#include "sound/mixer.h"
#include "sound/score.h"
#include "core/rng.h"
#include <atomic>

struct Tape { vector<i16> v; int rate = 48000; std::atomic<bool> ready{false}; string file; }; // left, right, left, right

struct Song {
  std::shared_ptr<Tape> tape; double tapeAt = 0;         // one of the player's own files instead of a score
  void play(); 
  std::shared_ptr<Score> score; bool boss = false, calm = false;       // calm: not a run's music, so it grows by itself with every round
  void step();                                           // plays the next step, at `next`, and moves on
  double stepLength() const;                             // in seconds, with everything that changes the speed
  void begin(double t, double seconds); void leave(double t, double tau);
  double next = 0, from = 0, end = 1e18; bool started = false; u8 band = 0; Curve gain; // from: when it began. end: it is over then
  Block out, hall, kit, echo; vector<float> delay[2]; int delayAt = 0; double delayFor = 0.3; Filter dull;
 private:
  int section = 0, k = 0, round = 0, level = 1, low = 0, lift = 0, phase = 1; bool roll = false; Rng rng;
  int wanted() const; void note(const Strike& n, double t, double spb);
};

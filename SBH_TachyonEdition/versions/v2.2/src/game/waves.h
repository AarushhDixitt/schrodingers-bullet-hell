// Waves: which laws, enemies and bosses come when. waves.cpp decides what a wave holds, the director plays it out.
#pragma once
#include "core/rng.h"

struct WaveDef { int n = 1, chapter = 1, cycle = 0, elites = 0; double level = 1, hpMul = 1, budgetMul = 1; vector<string> laws; string boss, name; bool endless = false, weather = false; string room, last; }; // last: a flock that comes when all the others are nearly gone

struct Flock {                                            // enemies that arrive together, from data/enemies.json
  string id, kind, shape, extra; double cost = 3, minLevel = 1, weight = 1, gap = 0, a = 0, b = 0, extraR = 0, extraT = 0; int lo = 1, hi = 1, extraN = 0; double (*weightAt)(double level) = nullptr; // shape: ring, row, cloud, edge, stream
};
bool hardEnough();                                        // from Graduate on: elites and space weather
struct Law;

namespace waves {
void load();
extern vector<Flock> flocks; const Flock& sendAny();
string lines(const WaveDef& d, string Law::* what, const char* between); // one text of all its laws
WaveDef make(int n);
vector<string> pickLaws(int n, bool forBoss, Rng& r);
bool spawnGroup(const string& id, const Vec* at = nullptr); // a flock, somewhere far from the cats
string explain(const WaveDef& d);                         // the long text for the pause page
}

struct Director {
  enum Phase : u8 { Idle, Intro, Fight, BossIntro, BossFight, BossDead, Ending, Choice, Clear, Map } phase = Idle;
  WaveDef def; bool has = false; double t = 0, budget = 0, spawnT = 0, t0 = 0; int groups = 0; string how, howFull, lastBoss; double howT = 0;     // how: what this wave's law does, in plain words; howT: for how long it has been on the screen
  void start(int n, const WaveDef* saved = nullptr);
  void update(double dt);
  void clear();
  void chosen() { phase = Clear; t = 1.3; }               // the player has picked a discovery
 private:
  void sendGroup(); void sendElite(); void afterBoss();
};
extern Director director;

// The cat. Splitting puts it into several places at once; every place is a `Cat` with an amplitude (re, im). The length of
// the amplitude squared is the chance that this one is the real one, its angle is the phase, and the phase gives the colour.
// Moving, sprinting and shooting are in player.cpp, everything about splitting, folding and measuring is in measure.cpp.
#pragma once
#include "draw/gpu.h"
#include "game/config.h"
#include "look/palette.h"
#include "space/grid.h"

struct Hole;
struct Cat {
  int bits = 0; double re = 1, im = 0;                    // which corner of the hypercube, and its amplitude
  double ox = 0, oy = 0, tx = 0, ty = 0, depth = 0, scale = 1; // place beside the middle, where it wants to be, how far away in the higher dimensions
  double x = 0, y = 0, fireT = 0, flash = 0, grace = 0;  // grace: still flying out of a split, nothing can touch it
  int id = 0; string name, trait;                        // a veteran of earlier runs brings a trait
  double weight() const { return re * re + im * im; }
};
struct Ghost { double ox = 0, oy = 0, life = 5, whole = 5, fireT = 0, a = 0; int hue = 0; bool drone = false, stays = false; string name; int id = 0; bool vet = false; double nameT = 0; }; // a cat from another branch that still shoots. It looks like the one you lost; nameT: how long its name still shows

struct Measurement {                                     // what the screen shows while the dice decide
  enum What : u8 { Hit, Region, Full } what = Hit; double t = 0, length = 1, p = 0, needle = -1; bool out = false, blocking = false;
  double x = 0, y = 0; int n = 1, hue = 0, again = 0; string who, yes, no, cause, decided; // again: rerolls it took that went the same way
};
struct Steering { double mx = 0, my = 0; enum How : u8 { Point, Dir, Auto } how = Auto; double ax = 0, ay = 0; bool held = false, focus = false, sprint = false, split = false, fold = false, dash = false; }; // what the hands (or the bot) want

struct Player {
  double x = W / 2, y = H / 2, vx = 0, vy = 0; Vec steer;
  double aim = 0, aimX = 0, aimY = 0; bool aimPoint = false;
  vector<Cat> cats; vector<Ghost> ghosts; int splits = 0;  // splits: how many times doubled. 2 to the power of it is the most cats there can be now
  double turnT = 0, focusK = 0; bool focusing = false;
  double coh = 100, cohWait = 0, drain = 0, hotT = 0;
  double splitCd = 0, foldCd = 0, folding = 0, foldFromX = 0, foldFromY = 0, lastPerfect = -99, timing = 0; int foldN = 0; Vec foldTo; bool perfect = false;
  double safeT = 0; bool dead = false; double respawnT = 0, danger = 0;   // safeT: nothing can hit it for that long
  double dashT = 0, dashLong = 1, dashCd = 0, dashMul = 1, sprintK = 0, dashHold = -1; Vec dashDir{1, 0}; bool sprinting = false;
  double boost = 0, pierce = 0, fridge = 0, echo = 0, kick = 0, still = 0, shieldCd = 0, zenoT = 0; int boostQ = 0, rerolls = 0; double evid = 0; bool shield = false; // evid: QBism's evidence for the next reroll
  double blinkT = 2, happyT = 0, liveT = 0;
  std::unique_ptr<Measurement> meas; string name = "Mittens"; vector<double> fate; Hole* held = nullptr;
  const char* why = "";                                  // why the last move didn't happen: "max", "cool", "coh", "one"

  void reset(double atX = W / 2, double atY = H / 2);
  int n() const { return int(cats.size()); }
  int maxSplits() const;
  int has(const char* trait) const;
  Cat makeCat(int bits, double re, double im, string name) const;
  double norm() const; double prob(const Cat& c) const { return c.weight() / norm(); }
  static int hue(const Cat& c) { return phaseIndex(std::atan2(c.im, c.re)); }
  Vec expected() const;                                  // the average place, where classical things think you are
  double late() const; bool threatened() const { return late() >= 0; } // how late a fold would be right now: 1 at the last moment before a hit, 0 at the earliest that still counts, -1 when nothing is close
  void learn(double evidence);                           // QBism: near misses and perfect folds earn rerolls
  bool safe() const;                                     // nothing can touch the cats right now
  vector<int> near(double x, double y, double r) const;  // the cats (by position in the row) inside a circle
  vector<int> onLine(double x, double y, double angle, double length, double half) const;
  bool hit(const vector<int>& set, const string& cause); // measures those cats, unless they are safe or there are none

  Vec landing(const Cat** on = nullptr) const;           // where a fold would land right now, beside the middle
  bool split(); bool fold(); bool dash();
  double dashCost(double k = 1) const;
  void measureHit(vector<int> set, const string& cause);
  bool measureRegion(const std::function<bool(const Cat&)>& inside, double atX, double atY, const string& label);
  void measureAll(const string& reason);
  // Superdeterminism: the next hits are decided already
  struct Fate { double share; int least, most; };
  void foresee(); static const Fate& fateOf(double u); bool fits(double u) const; bool fated() const { return !fate.empty() && fits(fate[0]); } static string fateText(double u), fateShort(double u);
  void vanish(const Cat& c, bool red, const string& cause = "");
  void collapseTo(const vector<int>& keep);
  int drones() const;
  void die(const string& cause, double x, double y);

  void update(double dt, const Steering& in);
  void pushed(double ax, double ay);                     // adds momentum
  void draw(GpuCanvas& c);
 private:
  struct { bool on = false; double x = 0, y = 0, r = 0, a = 0; } mark; void drawLanding(GpuCanvas& c, double size); // the four corners around that cat
  void burst(double seconds, double mul, double cost); void sprint(bool held, double dt); void takeAim(const Steering& in, double dt);
  void coherence(double dt); void shoot(double dt); void shootFrom(double x, double y, int hue, bool ghost, double own = 1); void place(Cat& c, double spread) const; double mood() const;
  void finishFold(); void foldToFour(); void respawn(); Vec safeSpot() const;
};
extern Player player;

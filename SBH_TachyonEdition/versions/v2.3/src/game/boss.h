// What a boss is. Its place, health and size are in its Enemy, like for everything that flies around; its behaviour is a class
// of its own in game/bosses/, made from the building blocks here and in patterns.h.
#pragma once
#include "game/enemy.h"

struct BossFacts {                                               // its row in data/bosses.json
  string id, name, sub, brief, how; double hp = 1, r = 50, mass = 10, score = 0, phases[2] = {0.5, 0.25}; int col = 0;
  struct Timing { string id, name, line; double length = 3, every = 0, first = 0.35, after = 0; };
  vector<Timing> moves;                                          // its attacks: how long one takes, how often it fires, what is said about it
  vector<vector<string>> decks;                                  // which attacks it deals out, for each phase
  struct Extra { string id, difficulty; int phase = 1; }; vector<Extra> extras; // more of them from a difficulty on
};
class Boss : public Field {
 public:
  Enemy* me = nullptr; const BossFacts* facts = nullptr; string id, name; double phases[2] = {0.5, 0.25}; int phase = 1;
  bool safe = false, glows = true; string moveName; double nameT = 0; // safe: nothing hurts it right now. glows: it lights up when it is hit. moveName: the attack it is doing, nameT: since when
  virtual void start() {}
  virtual void update(double) {}
  virtual void draw(Canvas&) {}
  virtual void drawUnder(Canvas&) {}
  virtual void hud(Canvas&, double /*x*/, double /*y*/) {}                                    // its own instruments, under its health bar
  virtual double hit(double x, double y) { return len(x - me->x, y - me->y) < me->r ? 1 : 0; }   // how much a shot there hurts it
  virtual bool touches(double x, double y, double r) { return len(x - me->x, y - me->y) < me->r * 0.85 + r; }
  virtual const char* window() { return nullptr; }               // the name of its weakness while it is open
  virtual double armour() { return 1; }
  virtual Vec aimPoint(double, double) { return {me->x, me->y}; }                             // its part that is nearest
  virtual Vec autoAim(double x, double y) { return aimPoint(x, y); }                          // where auto-aim shoots: a boss may have an order of its own
  virtual vector<Vec> expects(double /*seconds*/) { return {}; }                                // what its signs promise: where its parts are after that long, or where bullets meet until then. For the tests
  virtual vector<Vec> bodies() { return {}; }                    // if it is made of several heavy ones: where they are. Each dents the grid
  virtual bool camTop(double&) { return false; }                 // bosses at the top keep themselves in the picture
  virtual void constrain() {}                                    // keeps the cat out of (or in) somewhere
  virtual bool threat(double) { return false; }                  // is something about to hit a cat right now? (for perfect folds)
  virtual void onDeath() {}
  virtual void icon(Canvas&, double /*t*/) {}                    // a small picture of it, 250 wide, for the notebook
  virtual void cleanup() {}                                      // puts everything back that it changed in the world
};
namespace bosses {
void load();
std::shared_ptr<Boss> make(const string& id, Enemy& e);
const vector<string>& ids();                                     // in the order of the chapters
const BossFacts& facts(const string& id);
string nameOf(const string& id); string briefOf(const string& id);
}

// Laws of physics that can be suspended. Each one is a class in game/laws/, all with the same optional parts, so a new law
// needs nothing but its own few lines. What they do to moving things goes through the fields (space/fields.h).
#pragma once
#include "draw/gpu.h"
#include "draw/post.h"
#include "space/bullets.h"
#include "space/fields.h"

struct Enemy;
struct Law : Field {
  string id, name, equation, line, how, brief, glyph; bool noBoss = false;                                  // the words come from data/laws.json
  double grip = 1, drain = 1, bulletLife = 1;                                                              // numbers it multiplies
  virtual double worldTime() { return 1; }
  virtual void start() {}
  virtual void stop() {}
  virtual void update(double) {}
  virtual void drawUnder(GpuCanvas&) {}                                                                    // under the enemies and bullets
  virtual bool hasHud() { return false; }
  virtual void hud(Canvas&, double, double) {}                                                             // one line at the top of the screen
  virtual void post(Looks&) {}
  virtual void onAdd(Enemy&) {}
  virtual void onKill(Enemy&) {}
  virtual void onFire(Bullet&) {}
  virtual void onPlayerFire(double, int) {}
  bool steers = false; virtual void moveBullets(double) {} virtual void moveShots(double) {}                       // changes the bullets, theirs and yours, once for all of them each step
};

enum class LawId : u8 { tunnel, blackhole, entangle, planck, zeno, perpetual, godel, zombie, gravity, duality, vacuum, coulomb, pauli, superpos, propertime, hubble, exclusion, newton3, uncertainty, wormhole, casimir, doppler, symmetry, slowlight, manyworlds, COUNT };

namespace laws {
void load();
Law& get(LawId id); Law* find(std::string_view id);
const vector<string>& ids();                              // in the order they appear in the campaign
const vector<string>& toShuffle();                        // in the order the web version shuffles them from, so that a daily run has the same laws in both
bool on(LawId id);
extern vector<Law*> active;                               // the ones suspended now
void start(LawId id); void stop(LawId id);
void set(const vector<string>& ids);                      // exactly these
void toggle(const string& id); void clear();
void update(double dt);
double mul(double Law::* what);                           // that number of all active laws, multiplied
double worldTime();
void hud(Canvas& c, double x, double y); int hudLines();
// the bits other parts ask for
bool seenLate(Enemy& e, Vec& where, bool& nowhere);       // slow light: where it seems to be
double blur();                                            // uncertainty: how blurred the enemies are
void floorTurnsIn(double seconds);                        // gravity
void flipBoxes(); void flipHoles();                       // the boxes of the undead law and the wormholes are mirrored too
vector<Vec> mouths();                                     // of the wormholes, always the two ends of one after each other
bool boxesLeft();                                         // a box of the undead law hasn't opened yet
}

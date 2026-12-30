// The boss engine. Every boss is a class made from two things:
//
//   * think(dt): how it moves and what it always does. It runs first, every step.
//   * its moves: attacks that are dealt out like cards, one after the other. A move is a few small functions. How long it
//     lasts, how often it fires and what is said about it are numbers in data/bosses.json, so they can be tuned there:
//         move("rings").fire = [this](double speed) { volley::ring(b.x, b.y, 26, 150 * speed, {.hue = Hue::pink}); };
//
// The Fighter does the rest: shuffles the deck, runs the clock, names each attack on the screen, slows time down when the
// player sees one for the very first time, and adds the hard attacks on hard difficulties.
#pragma once
#include "game/boss.h"
#include "game/enemies/kinds.h"
#include "look/theme.h"

struct Move {
  const BossFacts::Timing* is = nullptr;
  std::function<void()> start, end;                              // once each
  std::function<void(double dt, double speed)> tick;             // every step
  std::function<void(double speed)> fire;                        // every now and then. speed: grows with the phase
  std::function<void(Canvas&)> draw;                             // warnings and beams, under the boss
};

class Fighter : public Boss {
 public:
  Fighter(Enemy& e, const char* id);
  void update(double dt) override;
  double hit(double x, double y) override { return within(x, y, b.r) ? 1 : 0; }

 protected:
  Enemy& b;                                                      // its body: place, health, size
  Move* now = nullptr; double at = 0, length = 0, reload = 0;    // the attack it is doing, for how long already, how long it takes, when it fires next

  virtual bool think(double /*dt*/) { return true; }             // false: no attack this step (stunned, busy)
  virtual double speed() { return phase >= 3 ? 1.25 : phase >= 2 ? 1.12 : 1; }

  Move& move(const char* id);
  bool doing(const char* id) const { return now && now->is->id == id; }
  void stop() { now = nullptr; }                                 // breaks off an attack
  void announce(const string& id, const string& line = "");      // the name of an attack goes on the screen
  bool hard(const string& difficulty);                           // does it know the moves of that difficulty already?
  void drawMove(Canvas& c) { if (now && now->draw) now->draw(c); }

  // little things that all of them need
  static double tele() { return game.tele(true); }               // how much longer warnings last
  bool within(double x, double y, double r) const { return sq(x - b.x) + sq(y - b.y) < r * r; }
  void glide(double x, double y, double k, double dt) { b.x += (x - b.x) * damp(k, dt); b.y += (y - b.y) * damp(k, dt); }
  double toCat() const { return toCat(b.x, b.y); }
  static double toCat(double x, double y) { return std::atan2(game.target.y - y, game.target.x - x); }
  void aim(double v, const Fire& f, int n = 1, double spread = 0) const { volley::aimed(b.x, b.y, game.target.x, game.target.y, v, f, n, spread); }
  static void aimFrom(double x, double y, double v, const Fire& f, int n = 1, double spread = 0) { volley::aimed(x, y, game.target.x, game.target.y, v, f, n, spread); }
  static void shot(double x, double y, double angle, double v, const Fire& f) { volley::fire(x, y, std::cos(angle) * v, std::sin(angle) * v, f); }
  void say(double dy, const char* words, int hue, double size, double life, double rise = -40) const { fx::text(b.x, b.y + dy, words, hue, {.size = size, .life = life, .serif = true, .vy = rise}); }
  void lastWords(const char* words, int hue, double dy = -130) const { say(dy, words, hue, 22, 2.6, -14); }
  void seen(const char* what) const { learned("boss:" + id, what); } // the player has witnessed one of its tricks
  static void cone(Canvas& c, double x, double y, double angle, double half, Rgb col, double k); // a cone of light: faint inside, so that the bullets in it stand out, with an edge you can keep away from

 private:
  vector<Move> moves; vector<string> deck; bool adapted = false;
  void next();
};

// A bullet on a spring: it flies out, stops, and comes back to (x, y). k: how strong the spring is
inline Fire onSpring(Fire f, double x, double y, double k) { f.cx = x; f.cy = y; f.spring = k; return f; }

namespace bosses { // one file each
std::shared_ptr<Boss> observer(Enemy&), laplace(Enemy&), die(Enemy&), maxwell(Enemy&), slit(Enemy&), threebody(Enemy&), oscillator(Enemy&), cyclotron(Enemy&), bell(Enemy&), apparatus(Enemy&);
void linkedPair(double x0, double y0, double x1, double y1, double angle); // two entangled enemies that some bosses call
}

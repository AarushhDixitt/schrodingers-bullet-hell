// What an enemy is. Every kind has one row of facts (EnemyKind: numbers from data/enemies.json, and the functions that make
// it special, from game/enemies/). Every single one flying around is an Enemy.
#pragma once
#include "core/pool.h"
#include "space/fields.h"
#include <type_traits>

struct Enemy; class Boss; class Canvas;

struct Body { double x = 0, y = 0, vx = 0, vy = 0, a = 0, way = 1, drag = 1.5; int crew = 1; };   // a centre that several enemies ride on. way: which way round, a mirror turns it over
struct Triad;
struct Copy { double dx = 0, dy = 0, a = 0, r = 0; };                                    // one of the places where a superposed enemy seems to be

struct Extra {                                       // what a newcomer may be told
  bool zombie = false, tough = false, anti = false;
  int slot = 0, gen = 0; double side = 1, angle = 1e9;
  std::shared_ptr<Body> body;
};
enum class Link : u8 { None, Share, Anchor, Mirror, Bell };   // what joins two enemies, see enemies/entangled.cpp

struct EnemyKind {
  string id, name, text, hits;
  double r = 10, hp = 1, score = 0, mass = 1, gridR = 0, iconR = 0, aura = 0, lens = 0;
  int col = 0, arrow = -1, minLevel = 0; bool dense = false, hideArrow = false, elite = false;
  Link link = Link::None;
  struct { bool on = false, keeps = false; double speed = 0, acc = 1, wob = 0, wobF = 0, zig = 0, zigF = 0, far = 0, near = 0, strafe = 0; } move;
  struct { bool on = false, ring = false; double first0 = 0, first1 = 0, every0 = 0, every1 = 0, speed = 0, spread = 0, view = 40, r = 7; int n = 1, col = 0, kind = 0; string text; } fire;
  void (*init)(Enemy&, const Extra&) = nullptr;
  void (*update)(Enemy&, double dt) = nullptr;       // does everything itself. Without one: move, fire, then tick
  void (*tick)(Enemy&, double dt) = nullptr;
  void (*draw)(Enemy&, Canvas&, double x, double y) = nullptr;
  void (*pose)(Enemy&, double dt) = nullptr;         // for its picture in the lab notes: moves what would move, and nothing else happens
  void (*onDeath)(Enemy&) = nullptr;
  double (*armour)(Enemy&, double dmg, double x, double y) = nullptr; // how much of the damage gets through
  bool (*shield)(Enemy&, double x, double y, double dmg) = nullptr;   // true: something caught the shot
  int (*fireHue)() = nullptr;
  void (*mirrored)(Enemy&) = nullptr;                // the arena was flipped left to right: places it remembers have to follow
  Field* field = nullptr;                            // if it pushes things around: gravity, magnetism
};

struct Enemy {
  int id = 0; const EnemyKind* kind = nullptr;
  double x = 0, y = 0, vx = 0, vy = 0, r = 10, hp = 1, maxHp = 1, t = 0, flash = 0, linkFlash = 0, score = 0, mass = 1, ph = 0, drag = 1.5, gridR = 0;
  int col = 0; bool dead = false, spawning = false, zombie = false, elite = false, ghost = false, harmless = false, heavy = false, frozen = false, noDrop = false, noBox = false;
  double fire = -1e9, spd = 0, orb = 1, st = 0, st0 = 1, life = 0, firstT = 0, stunT = 0; int state = 0, slot = 0, face = 1, gen = 0; bool tough = false;
  double loose = 0, torn = 0, tideT = 0;             // elites against black holes
  Ref<Enemy> partner, link, summoner, other;         // entangled with, joined to, called by, busy with
  std::shared_ptr<Body> rides;
  vector<Copy> copies;                               // law of superposed enemies: more than one place
  struct { bool on = false, shown = false; double x = 0, y = 0, lx = 0, ly = 0, t = 0, gap = 0.2; } leap; // law of h-bar = 1: where it really is, and where it is shown
  vector<float> past; double portal = 0;             // slow light: where it was; wormholes: a short pause between two jumps
  std::shared_ptr<Boss> boss;                        // bosses are enemies with a brain of their own
  double sightX = 0, sightY = 0; bool unseen = false;

  // A small room for what only this kind needs: struct Atom { double shell[3]; }; auto& a = e.own<Atom>();
  template <class T> T& own() { static_assert(std::is_trivially_copyable_v<T> && sizeof(T) <= sizeof(room)); static const char mark = 0; if (roomOf != &mark) { roomOf = &mark; new (room) T{}; } return *std::launder(reinterpret_cast<T*>(room)); }
 private:
  alignas(8) std::byte room[1320]{}; const char* roomOf = nullptr;
};
struct Triad : Body { Ref<Enemy> members[3]; double regen[3] = {0, 0, 0}; bool done = false; };

namespace enemies {
void load();                                         // reads the table and hangs the functions on it
const EnemyKind* kind(std::string_view id);
const vector<string>& ids();
const vector<string>& elites();
string called(const EnemyKind& k);                    // in a sentence: "a proton", "Wigner’s friend"
bool isBody(const string& cause);                     // was it such a name that killed the cat, and not a bullet or a boss?
// the building blocks the kinds are made of
double pace(const Enemy& e);                         // how much faster enemies are right now
struct Aim { double x, y, d; }; Aim toCat(double x, double y); inline Aim toCat(const Enemy& e) { return toCat(e.x, e.y); } // direction and distance to the cats
template <class B> void steer(B& e, double tx, double ty, double speed, double accel, double dt) {
  double dx = world::dx(tx - e.x), dy = world::dy(ty - e.y), d = len(dx, dy); if (!d) d = 1; double k = least(1, accel * dt);
  e.vx += (dx / d * speed - e.vx) * k; e.vy += (dy / d * speed - e.vy) * k; e.drag = accel;
}
void move(Enemy& e, double dt, bool bounce = true);
void chase(Enemy& e, double speed, double acc, double dt);
void step(Enemy& e, double dt);                      // the usual: move, fire, tick
Vec firePos(const Enemy& e);
void tie(Enemy* a, Enemy* b);
void spawnSpecial(const string& what, double x, double y); // "@triad", "@twins" ...: groups that arrive together
void updateTriad(Triad& T, double dt);
void drawTriad(const Triad& T, Canvas& c);
void drawLinks(Canvas& c);
void drawPerson(Canvas& c, Enemy& e, const char* item);
void gluon(Canvas& c, double x, double y, double dx, double dy, double t); // a wiggly string between two points
}

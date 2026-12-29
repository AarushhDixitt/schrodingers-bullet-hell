// Fields: everything that pushes, bends, slows or swallows things. Laws of physics, black holes, dark matter, magnetars, the
// Higgs field and some bosses all plug in here, and act on cats, enemies and both kinds of bullets through the same few
// questions. A field answers those it cares about and says so in `parts`.
#pragma once
#include "space/world.h"

struct Enemy; struct Hole;
enum class Kind : u8 { Cat, Enemy, Shot, Bullet, Pickup };              // what is being pushed. Shot: yours, Bullet: theirs

struct Field {
  enum Part : u8 { Acc = 1, Rot = 2, Bend = 4, Slow = 8, Sink = 16, Heft = 32, Fly = 64, Drag = 128 };
  u8 parts = 0;
  virtual ~Field() = default;
  // `me` is the enemy the field belongs to, if it belongs to one
  virtual void acc(Enemy* /*me*/, double /*x*/, double /*y*/, Kind, Vec& /*out*/, double /*weight*/) {}       // an acceleration, added to `out`
  virtual double rot(Enemy*, double, double, Kind) { return 0; }                                              // turns the velocity, radians per second
  virtual void bend(Enemy*, double, double, Vec&) {}                                                          // a pull on an enemy bullet that turns it but never changes its speed
  virtual double slow(Enemy*, double, double, Kind, Enemy* /*who*/) { return 1; }                             // how fast time runs there: 0 freezes
  virtual Hole* sink(Enemy*, double, double, Kind) { return nullptr; }                                        // the hole that swallows whatever is at that point
  virtual double heft(Enemy*, double, double) { return 1; }                                                   // makes things there heavier
  virtual double fly(Enemy*, double, double, Kind, float& /*vx*/, float& /*vy*/, double /*weight*/, double /*dt*/) { return 1; } // for bullets: a pull that depends on how they fly. Changes the velocity, gives how fast time runs there
  virtual void drag(Enemy*, double, double, Vec& /*out*/) {}                                                  // space itself moves: that many units a second, whatever the thing does
};

namespace fields {
void begin();                                                           // every step: collects the fields that are there right now
void add(Field* f, Enemy* me = nullptr, bool boss = false);
extern bool anyAcc, anyRot, anyBend, anySlow, anySink, anyFly, anyDrag;                  // so that nobody asks around when there is nothing
// weight: how strongly gravity holds the thing (see mass.h). neutral: light, which bosses' fields don't touch
Vec accel(double x, double y, Kind k, double weight = 1, bool neutral = false);
double spin(double x, double y, Kind k, bool neutral = false);
double turn(double x, double y, double vx, double vy);                  // how fast an enemy bullet turns, radians per second
double time(double x, double y, Kind k, Enemy* who = nullptr);
double fly(double x, double y, Kind k, float& vx, float& vy, double weight, double dt, bool neutral = false);
Vec drag(double x, double y);
Hole* swallow(double x, double y, Kind k);

// a simple pull toward (cx, cy) that fades with the square of the distance, softened close by
inline void pull(Vec& out, double x, double y, double cx, double cy, double strength, double soft, double reach = 0) {
  double dx = world::dx(cx - x), dy = world::dy(cy - y), r2 = dx * dx + dy * dy; if (reach && r2 > reach * reach) return;
  double r = std::sqrt(r2); if (!r) r = 1; double a = strength / (r2 + soft); out.x += dx / r * a; out.y += dy / r * a;
}
template <class B> void turnBy(B& b, double angle) { double c = std::cos(angle), s = std::sin(angle), vx = b.vx; b.vx = vx * c - b.vy * s; b.vy = vx * s + b.vy * c; }
}

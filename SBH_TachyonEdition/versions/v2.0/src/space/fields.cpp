#include "space/fields.h"
#include "game/boss.h"
#include "game/game.h"
#include "game/laws.h"
#include "game/weather.h"
#include "meta/mods.h"
#include "space/gravity.h"
#include "space/holes.h"

namespace fields {
bool anyAcc, anyRot, anyBend, anySlow, anySink, anyFly, anyDrag;
namespace {
struct Entry { Field* f; Enemy* me; bool boss; }; vector<Entry> list[8];
// Pilot-Wave: enemy bullets near the cats are slowed
struct Nonlocal : Field { Nonlocal() { parts = Slow; } double slow(Enemy*, double x, double y, Kind k, Enemy*) override { return k == Kind::Bullet && world::dist2(x, y, player.x, player.y) < 140 * 140 ? 0.7 : 1; } } nonlocal;
enum { ACC, ROT, BEND, SLOW, SINK, HEFT, FLY, DRAG };
}
void add(Field* f, Enemy* me, bool boss) { if (f) for (int k = 0; k < 8; k++) if (f->parts >> k & 1) list[k].push_back({f, me, boss}); }
void begin() {
  for (auto& l : list) l.clear();
  for (Law* l : laws::active) add(l);
  for (Enemy* e : game.enemies.list()) if (!e->dead && !e->spawning) { if (e->boss) add(e->boss.get(), e, true); else add(e->kind->field, e); }
  if (!holes::list.empty() || gravity::any()) add(&holes::field); // a hole that is gone still pulls where the news hasn't arrived
  for (auto& w : weather::list) add(w.get());
  if (mods.nonlocal && !player.dead) add(&nonlocal);
  anyAcc = !list[ACC].empty(); anyRot = !list[ROT].empty(); anyBend = !list[BEND].empty(); anySlow = !list[SLOW].empty(); anySink = !list[SINK].empty(); anyFly = !list[FLY].empty(); anyDrag = !list[DRAG].empty();
}
Vec accel(double x, double y, Kind k, double w, bool neutral) {
  Vec o; if (!neutral && k != Kind::Shot) for (auto& e : list[HEFT]) w *= e.f->heft(e.me, x, y); // light has no mass for a Higgs field to add to
  for (auto& e : list[ACC]) if (!(neutral && e.boss)) e.f->acc(e.me, x, y, k, o, w);
  return o;
}
double spin(double x, double y, Kind k, bool neutral) { double w = 0; for (auto& e : list[ROT]) if (!(neutral && e.boss)) w += e.f->rot(e.me, x, y, k); return w; }
double turn(double x, double y, double vx, double vy) { Vec o; for (auto& e : list[BEND]) e.f->bend(e.me, x, y, o); double v2 = vx * vx + vy * vy; return (vx * o.y - vy * o.x) / (v2 ? v2 : 1); }
double time(double x, double y, Kind k, Enemy* who) { double m = 1; for (auto& e : list[SLOW]) m *= e.f->slow(e.me, x, y, k, who); return m; }
double fly(double x, double y, Kind k, float& vx, float& vy, double w, double dt, bool neutral) { if (!neutral && k != Kind::Shot) for (auto& e : list[HEFT]) w *= e.f->heft(e.me, x, y); double m = 1; for (auto& e : list[FLY]) m *= e.f->fly(e.me, x, y, k, vx, vy, w, dt); return m; }
Vec drag(double x, double y) { Vec o; for (auto& e : list[DRAG]) e.f->drag(e.me, x, y, o); return o; }
Hole* swallow(double x, double y, Kind k) { for (auto& e : list[SINK]) if (Hole* h = e.f->sink(e.me, x, y, k)) return h; return nullptr; }
}

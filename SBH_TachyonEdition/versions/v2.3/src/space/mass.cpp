#include "space/mass.h"
#include "draw/canvas.h"
#include "game/boss.h"
#include "game/game.h"
#include "meta/settings.h"
#include "space/gravity.h"
#include "space/holes.h"

namespace mass {
namespace {
// the numbers behind the rules
constexpr double PULL = 0.42, PULL_POW = 0.25;            // an enemy drifts into a hole at PULL x mass ^ PULL_POW of the hole's pull
constexpr double CATS = 0.8, CATS_POW = 0.35, CATS_TOP = 2.2; // the cats together: CATS x n ^ CATS_POW, at most CATS_TOP
constexpr double HOLDS = 16, HOLDS_AT = 20, HOLDS_POW = 0.244; // a hole of 20 suns holds 16 cats. Bigger ones hold fewer: 8 at 340 suns, 4 at 6000, 2 at 100,000
constexpr double DENT = 26, COMPACT = 0.36;               // a thing of mass 1 is as wide in the grid as DENT. COMPACT: 2GM/c² as a part of its radius, as for a neutron star, or you would see nothing
constexpr double BENDS = 9.5, CROWD = 6;                  // from this mass on, a thing visibly bends the space around it, and so do all elites and bosses, whatever they weigh, and this many cats. In reality you would only ever see it near a star, but it is fun
constexpr double DEEP = 2.4, GLOW = 0.4;                  // a boss's dent is this much wider. And a dent lights up the lines this much, next to a black hole: enough to see them, not enough to hide a bullet
constexpr double EACH = 1.5;                              // several bodies: only this much wider, or their dents add up to a dip in the empty middle that is deeper than any under a sun
constexpr double TUG[] = {8e5, 1.5e5};                    // what a dense star pulls with per unit of its mass: on cats, on enemies. Your shots are light, and bend as light does
constexpr double TURN = 2e4, NEAR = 240;                  // ... and how hard it turns enemy bullets, only this close to it
bool bends(const Enemy& e) { return (e.mass >= BENDS || e.boss || e.elite) && shows(e.boss || !e.kind->dense ? All : Dense); }
// how much a thing at (x, y) is stretched toward the nearest hole: up to 1.9 at the horizon, and in which direction. Tides grow as 1 / r³
bool tide(double x, double y, double& s, double& a) {
  s = 0; for (auto& h : holes::list) { if (h->arrive > 0) continue; double dx = world::dx(h->x - x), dy = world::dy(h->y - y), f = 12 * std::pow(h->f.r / std::sqrt(dx * dx + dy * dy + 1), 3) * h->there(); if (f > s) { s = f; a = std::atan2(dy, dx); } }
  if (s <= 0.04) return false; s = 1 + least(0.9, s); return true;
}
}
// Things that are slow to change course would fall much faster under the same force, so their drag is divided out: how fast
// something falls is decided by its mass and nothing else.
double enemy(const Enemy& e, double drag) { return e.loose > 0 ? 0 : PULL * std::pow(e.mass, PULL_POW) * drag / 1.5; }
double cats(int n) { return least(CATS_TOP, CATS * std::pow(n, CATS_POW)); }
double holds(double M) { return most(2, HOLDS * std::pow(HOLDS_AT / M, HOLDS_POW)); }
double outruns(int n) { return n < 2 ? INFINITY : HOLDS_AT * std::pow(HOLDS / n, 1 / HOLDS_POW); }
double bullet(double r) { return clamp(0.4 + 0.6 * r / 7, 0.7, 1.8); }
double far(double m) { return 139 * std::sqrt(m); }
static double girth(double m) { return DENT / 2 * std::pow(m, 0.4); }       // how large a thing of that mass is in the grid,
static double schwarz(double m) { return COMPACT * girth(m); }             // and its 2GM/c²
void StarField::acc(Enemy* s, double x, double y, Kind k, Vec& o, double w) { if (int(k) < 2) fields::pull(o, x, y, s->x, s->y, w * TUG[int(k)] * s->mass * gravity::factor(schwarz(s->mass), most(s->r, world::dist(x, y, s->x, s->y))), 2500, far(s->mass)); }
double StarField::fly(Enemy* s, double x, double y, Kind k, float& vx, float& vy, double, double dt) { return k == Kind::Shot ? gravity::shine({.x = s->x, .y = s->y, .rs = schwarz(s->mass), .r = s->r}, x, y, vx, vy, dt) : 1; }
void StarField::bend(Enemy* s, double x, double y, Vec& o) { fields::pull(o, x, y, s->x, s->y, TURN * s->mass, 2500, NEAR); }
void stretched(Canvas& c, double x, double y, double wx, double wy, const std::function<void()>& draw) {
  double s = 1, a = 0; if (holes::list.empty() || !shows(Holes) || !tide(wx, wy, s, a)) { draw(); return; }
  Mat m = c.m; c.translate(x, y); c.rotate(a); c.scale(s, 1 / std::sqrt(s)); c.rotate(-a); c.translate(-x, -y); draw(); c.m = m; // longer toward the hole, thinner across
}
bool shows(Shows what) { static const char* NAMES[] = {"off", "holes", "dense", "all"}; int now = 3; for (int i = 0; i < 4; i++) if (settings.bend == NAMES[i]) now = i; return now >= int(what); }
void wells(vector<Well>& out) {
  out.clear(); if (!settings.gridWarp || !shows(Holes)) return;
  for (auto& h : holes::list) if (double k = h->there(), rs = h->f.r * holes::RS; k > 0.01) out.push_back({h->x, h->y, rs, rs, 26 * rs, k, h->wobX, h->wobY});
  auto dent = [&](double x, double y, double m, double k, double deep = 1) { double r = girth(m) * deep; out.push_back({x, y, schwarz(m) * deep, r, 10 * r, k, 0, 0, GLOW * sq(least(1, 60 / r))}); }; // wide ones move the lines further, which would make them brighter
  for (Enemy* e : game.enemies.list()) if (!e->dead && bends(*e)) {
    double k = least(1, e->t * 1.5); auto parts = e->boss ? e->boss->bodies() : vector<Vec>{};
    if (parts.empty()) dent(e->x, e->y, e->mass, k, e->boss ? DEEP : 1); else for (Vec p : parts) dent(p.x, p.y, e->mass, k, EACH); // three suns, three dents
  }
  if (!player.dead && player.n() >= CROWD && shows(All)) dent(player.x, player.y, player.n(), 1);
}
// The heaviest things on the screen. Black holes have their own drawing, see holes::post. Bosses and cats only dent the grid: a lens moves what you see
// behind it, and the bullets around those two have to be drawn where they really are.
void lenses(vector<Lens>& list) {
  if (!shows(Dense)) list.clear(); // wormholes and the like come with the stars
  vector<Lens> heavy; double pad = 200 * cam.zoom;
  for (Enemy* e : game.enemies.list()) {
    if (e->dead || e->boss || !(e->kind->lens || bends(*e))) continue; double own = e->kind->lens;
    Vec p = cam.toScene(cam.nearX(e->x), cam.nearY(e->y)); double z = cam.zoom * least(1, e->t * 1.5);
    if (p.x > -pad && p.y > -pad && p.x < screen.sw + pad && p.y < screen.sh + pad) heavy.push_back({p.x, p.y, (own ? own : least(e->r * 0.85, 9 * std::pow(e->mass, 0.4))) * z, own ? 0 : -e->r * z});
  }
  std::sort(heavy.begin(), heavy.end(), [](const Lens& a, const Lens& b) { return a.strength > b.strength; }); list.insert(list.end(), heavy.begin(), heavy.end()); if (list.size() > 8) list.resize(8);
}
}

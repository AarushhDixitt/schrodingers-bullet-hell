#include "space/mass.h"
#include "draw/canvas.h"
#include "game/game.h"
#include "meta/settings.h"
#include "space/holes.h"

namespace mass {
namespace {
// the numbers behind the rules
constexpr double PULL = 0.42, PULL_POW = 0.25;            // an enemy drifts into a hole at PULL x mass ^ PULL_POW of the hole's pull
constexpr double CATS = 0.8, CATS_POW = 0.35, CATS_TOP = 2.2; // the cats together: CATS x n ^ CATS_POW, at most CATS_TOP
constexpr double HOLDS = 16, HOLDS_AT = 20, HOLDS_POW = 0.244; // a hole of 20 suns holds 16 cats. Bigger ones hold fewer: 8 at 340 suns, 4 at 6000, 2 at 100,000
constexpr double BENDS = 6;                               // from this mass on, a thing visibly bends the space around it
constexpr double TUG[] = {8e5, 1.5e5, 2e6};               // what a dense star pulls with per unit of its mass: on cats, on enemies, on your shots
constexpr double TURN = 2e4, NEAR = 240;                  // ... and how hard it turns enemy bullets, only this close to it
bool bends(const Enemy& e) { return e.mass >= BENDS && shows(e.boss || !e.kind->dense ? All : Dense); }
// how much a thing at (x, y) is stretched toward the nearest hole: up to 1.9 at the horizon, and in which direction
bool tide(double x, double y, double& s, double& a) {
  s = 0; for (auto& h : holes::list) { if (h->arrive > 0) continue; double dx = world::dx(h->x - x), dy = world::dy(h->y - y), f = sq(4 * h->f.r) / (dx * dx + dy * dy + 1) * 0.3 * h->there(); if (f > s) { s = f; a = std::atan2(dy, dx); } }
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
void StarField::acc(Enemy* s, double x, double y, Kind k, Vec& o, double w) { if (int(k) < 3) fields::pull(o, x, y, s->x, s->y, w * TUG[int(k)] * s->mass, 2500, far(s->mass)); }
void StarField::bend(Enemy* s, double x, double y, Vec& o) { fields::pull(o, x, y, s->x, s->y, TURN * s->mass, 2500, NEAR); }
void stretched(Canvas& c, double x, double y, double wx, double wy, const std::function<void()>& draw) {
  double s = 1, a = 0; if (holes::list.empty() || !shows(Holes) || !tide(wx, wy, s, a)) { draw(); return; }
  Mat m = c.m; c.translate(x, y); c.rotate(a); c.scale(s, 1 / std::sqrt(s)); c.rotate(-a); c.translate(-x, -y); draw(); c.m = m; // longer toward the hole, thinner across
}
bool shows(Shows what) { static const char* NAMES[] = {"off", "holes", "dense", "all"}; int now = 3; for (int i = 0; i < 4; i++) if (settings.bend == NAMES[i]) now = i; return now >= int(what); }
void wells(vector<Well>& out) {
  out.clear(); if (!settings.gridWarp || !shows(Holes)) return;
  for (auto& h : holes::list) if (double k = h->there(); k > 0.01) out.push_back({h->x, h->y, h->f.r * (4.2 + 0.9 * h->f.cls), 0.82 * k});
  auto dent = [&](double x, double y, double m, double k) { out.push_back({x, y, 26 * std::pow(m, 0.4), 0.62 * k}); };
  for (Enemy* e : game.enemies.list()) if (!e->dead && bends(*e)) dent(e->x, e->y, e->mass, least(1, e->t * 1.5));
  if (!player.dead && player.n() >= BENDS && shows(All)) dent(player.x, player.y, player.n(), 1);
}
// Black holes first, then the heaviest things on the screen. Bosses and cats only dent the grid: a lens moves what you see
// behind it, and the bullets around those two have to be drawn where they really are.
void lenses(vector<Lens>& list) {
  if (!shows(Dense)) std::erase_if(list, [](const Lens& l) { return !(l.body > 0 && shows(Holes)); });
  vector<Lens> heavy; double pad = 200 * cam.zoom;
  for (Enemy* e : game.enemies.list()) {
    if (e->dead || e->boss || !(e->kind->lens || bends(*e))) continue; double own = e->kind->lens;
    Vec p = cam.toScene(cam.nearX(e->x), cam.nearY(e->y)); double z = cam.zoom * least(1, e->t * 1.5);
    if (p.x > -pad && p.y > -pad && p.x < screen.sw + pad && p.y < screen.sh + pad) heavy.push_back({p.x, p.y, (own ? own : least(e->r * 0.85, 9 * std::pow(e->mass, 0.4))) * z, own ? 0 : -e->r * z});
  }
  std::sort(heavy.begin(), heavy.end(), [](const Lens& a, const Lens& b) { return a.strength > b.strength; }); list.insert(list.end(), heavy.begin(), heavy.end()); if (list.size() > 8) list.resize(8);
}
}

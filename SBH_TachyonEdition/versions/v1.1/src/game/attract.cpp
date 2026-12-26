#include "game/attract.h"
#include "game/game.h"
#include "game/laws.h"
#include "game/waves.h"
#include "look/theme.h"
#include "meta/mods.h"
#include "meta/settings.h"
#include "space/bullets.h"
#include "space/holes.h"
#include "space/world.h"

namespace attract {
static const vector<string> LAWS = {"blackhole", "godel", "zeno", "planck", "entangle", "gravity", "vacuum", "superpos", "duality", "tunnel", "zombie", "coulomb", "symmetry", "hubble", "perpetual"};
static const vector<string> MOBS = {"electrons", "electrons", "protons", "muons", "tachyons", "physicists", "positrons", "triad", "turret", "neutrinos", "atom", "alphas", "neutrons", "higgs"};
static double lawT = 0, spawnT = 0, wantT = 0, wander = 0; static size_t next = 0; static int want = 1; static Vec go; static bool sawHit = false, dodge = false;

// ----- the fight -----
struct Window { double x, y, w, h; };
static Window view() { auto& w = cam.window; double c = std::cos(cam.rot), s = std::sin(cam.rot), z = cam.zoom ? cam.zoom : 1; if (!w.on) { View v = cam.rect(); return {cam.x, cam.y, (v.x1 - v.x0) / 2, (v.y1 - v.y0) / 2}; } return {cam.x + (w.x * c + w.y * s) / z, cam.y + (w.y * c - w.x * s) / z, w.hw / z, w.hh / z}; } // the part of the arena that can be seen
static void send(const string& id) { // just inside the edge of the picture, so that the fight stays in it
  Window v = view(); for (int i = 0; i < 24; i++) {
    bool side = rnd() < v.w / (v.w + v.h); double a = (chance(0.5) ? -1 : 1) * rnd(0.75, 1), b = rnd(-0.9, 0.9), x = v.x + v.w * (side ? a : b), y = v.y + v.h * (side ? b : a);
    if (x < 60 || y < 60 || x > W - 60 || y > H - 60 || world::dist2(x, y, player.x, player.y) < 150 * 150) continue; Vec p{x, y}; waves::spawnGroup(id, &p); return;
  }
  waves::spawnGroup(id);
}
void begin() { lawT = 5; spawnT = 1.2; wantT = 0; static const size_t FIRST[] = {0, 0, 1, 2, 8}; next = looks().pick(FIRST); for (const char* g : {"electrons", "protons", "electrons"}) send(g); } // the first law is a dramatic one
void update(double dt) {
  if ((lawT -= dt) <= 0) { laws::set({LAWS[next++ % LAWS.size()]}); lawT = 15; if (settings.theme == "auto") theme::chapter(int(next % 10), 4); }
  Window v = view(); int room = std::clamp(int(std::round(v.w * v.h / 6000)), 8, 16), near = int(game.spawns.size()), all = 0; // enough to fight, but no more than the picture can hold
  for (Enemy* e : game.enemies.list()) if (!e->dead) { all++; near += std::abs(world::dx(e->x - v.x)) < v.w + 120 && std::abs(world::dy(e->y - v.y)) < v.h + 120; }
  if ((spawnT -= dt) <= 0 && near < room && all < 34) { spawnT = rnd(0.5, 1.1); send(looks().pick(MOBS)); }
  if ((wantT -= dt) <= 0) { wantT = rnd(4, 8); want = weightedPick(vector<int>{1, 2, 3, 4}, [&](int n) { return n == 1 ? 1.5 : n == 4 ? (v.w < 260 ? 0 : 1.5) : 3; }); } // how many cats it plays with: it changes its mind every few seconds, like anyone
}

// ----- the autopilot: everything dangerous pushes, the middle of the arena pulls -----
Steering pilot(double dt) {
  Player& P = player; const bool show = game.mode == Mode::Attract; double bold = show ? 0.45 : 1; Vec f; Steering s; if (P.dead) { go = {}; return s; } int near = 0;
  for (int i = 0; i < bullets.n; i++) {
    const Bullet& b = bullets[i]; double dx = world::dx(P.x - b.x), dy = world::dy(P.y - b.y), d2 = dx * dx + dy * dy; if (d2 > 300 * bold * 300 * bold || (dx * b.vx + dy * b.vy <= 0 && d2 > 70 * 70)) continue;
    double v = len(b.vx, b.vy), d = std::sqrt(d2), w = 9e4 / (d2 + 900); if (v == 0) v = 1; if (d == 0) d = 1; double nx = -b.vy / v, ny = b.vx / v, side = dx * nx + dy * ny >= 0 ? 1 : -1; f.x += nx * side * w + dx / d * w * 0.35; f.y += ny * side * w + dy / d * w * 0.35; // step aside, not straight back
  }
  Enemy* prey = nullptr; double best = 1e18; int left = 0;
  for (Enemy* e : game.enemies.list()) {
    if (e->dead) continue; left++; double ex = world::dx(e->x - P.x), ey = world::dy(e->y - P.y); near += ex * ex + ey * ey < 270 * 270; if (e->ghost) continue; if (double d = ex * ex + ey * ey; d < best) { best = d; prey = e; }
    Vec q = game.aimOf(*e, P.x, P.y); double dx = world::dx(P.x - q.x), dy = world::dy(P.y - q.y), d2 = dx * dx + dy * dy, r = e->boss ? 420 : 240 * bold; if (d2 > r * r) continue; double w = (e->boss ? 3.5 : 1.5) * 9e4 / (d2 + 900), d = most(1e-6, std::sqrt(d2)); f.x += dx / d * w; f.y += dy / d * w;
  }
  for (auto& h : holes::list) { double dx = world::dx(P.x - h->x), dy = world::dy(P.y - h->y), d2 = dx * dx + dy * dy, d = most(1e-6, std::sqrt(d2)); if (d < 260 + h->f.r * 5) { double w = 4e5 * h->f.r / 30 / (d2 + 100); f.x += dx / d * w; f.y += dy / d * w; } }
  if (!world::wrap) { const double m = 260; f.x += most(0, m - P.x) * 0.05 - most(0, P.x - (W - m)) * 0.05; f.y += most(0, m - P.y) * 0.05 - most(0, P.y - (H - m)) * 0.05; }
  if (game.mode == Mode::Arcade && director.phase == Director::Fight && director.t > 25 && left <= 6 && prey) { double d = most(1, std::sqrt(best)), k = d > 230 ? 2.2 : -1; f.x += world::dx(prey->x - P.x) / d * k; f.y += world::dy(prey->y - P.y) / d * k; } // when a wave drags on: go and get the last ones
  if (Enemy* T = game.aimLock.get(); show && T && !T->dead) { double dx = world::dx(T->x - P.x), dy = world::dy(T->y - P.y), d = most(1, len(dx, dy)), k = clamp((d - 170) / 90, -1, 1.2), t = std::sin(wander) > 0 ? 0.8 : -0.8; f.x += dx / d * k - dy / d * t; f.y += dy / d * k + dx / d * t; } // circle what it is shooting at
  double home = show ? 0.0006 : 0.0012; wander += (rnd() - 0.5) * dt * 3; f.x += (W / 2 - P.x) * home + std::cos(wander) * 0.5; f.y += (H / 2 - P.y) * home + std::sin(wander) * 0.5;
  double m = len(f.x, f.y), k = damp(9, dt); Vec to = m > 0.2 ? Vec{f.x / m, f.y / m} : Vec{}; go.x += (to.x - go.x) * k; go.y += (to.y - go.y) * k; double c = std::cos(cam.rot), sn = std::sin(cam.rot); s.mx = go.x * c - go.y * sn; s.my = go.x * sn + go.y * c;
  int n = P.splits; bool held = n >= 1 && holes::holding(P.x, P.y, P.n(), cfg.player.speed * mods.speed * 0.9), hit = n >= 1 && P.threatened(), can = n >= 1 && P.foldCd <= 0;
  if (show) { // it plays like a person: it splits to a plan, folds to hit back, and sees only some hits coming
    if (hit && !sawHit) dodge = chance(0.5); sawHit = hit; bool plan = n >= want && near >= 4 && chance(dt * 0.6);
    s.split = n < want && P.coh > 35 && P.splitCd <= 0 && chance(dt * 2.2); s.fold = can && (held || (hit && dodge) || plan || (P.coh < 10 && chance(dt * 3)));
  } else { s.split = n < 3 && P.coh > 55 && P.splitCd <= 0 && chance(dt * 1.6); s.fold = can && (held || (n >= 2 && (near >= 6 || P.coh < 14)) || hit); }
  return s;
}
}

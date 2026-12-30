#include "space/inspiral.h"
#include "core/rng.h"
#include "game/game.h"
#include "meta/notes.h"
#include "sound/sound.h"
#include "space/gravity.h"
#include "space/grid.h"

namespace holes {
vector<std::unique_ptr<Pair>> pairs;
namespace {
constexpr double C = gravity::C, C2 = C * C;
constexpr double GAS = 0.7, RAM = 5, LAG[] = {0.045, 0.25}; // how fast the gas turns their fall into a circle, per radian of it; how much harder it blows against speed; how much slower than they it circles, near and far
constexpr double LOSS = 5;                                  // how much more the waves carry off than in the formula, or 30 + 30 suns would take 20 seconds from NEAR on
constexpr double TOP = 0.6;                                 // no faster than this part of the speed of light. The first pair LIGO heard met at about that
constexpr double PLUNGE = 22;                               // how long the last bit takes, in the time light needs for rs
constexpr double RIPPLE = 26;                               // how far the strongest wave moves things, 300 units from the merger. The real ones LIGO measures move them by less than a thousandth of a proton
constexpr double AHEAD = 1.6, SOFT = 20;                    // some come straight at each other and never circle. The gas between them catches those, this firmly per second, so that a merger comes at least AHEAD seconds after you were told: time to fold
double sense = 1;                                           // which way round: the way every hole turns here
struct Group { double M, s, x, y, vx, vy; vector<Hole*> all; }; vector<Group> groups; // holes that circle each other, or a single one. s: their radii added up

Group join(const Group& p, const Group& q, double dx, double dy) {
  double M = p.M + q.M, w = q.M / M; Group g{M, p.s + q.s, p.x + dx * w, p.y + dy * w, mix(p.vx, q.vx, w), mix(p.vy, q.vy, w), p.all}; g.all.insert(g.all.end(), q.all.begin(), q.all.end()); return g;
}
void push(Group& g, double x, double y) { for (Hole* h : g.all) { h->vx += x; h->vy += y; } g.vx += x; g.vy += y; }
void cap(double& vx, double& vy) { double fast = std::sqrt(vx * vx + vy * vy) / (TOP * C); if (fast > 1) { vx /= fast; vy /= fast; } }
struct Brake { double lag, waves, gas, speed; }; // per second. speed: how fast the gas there circles
Brake brake(double nu, double d, double s, double inward) {
  double rs = RS * s, GM = rs * C2 / 2, lag = mix(LAG[0], LAG[1], clamp((d / s - NEAR) / 1.5, 0, 1));
  return {lag, lossRate(nu, d, s, inward), GAS * std::sqrt(GM / (d * d * d)) * clamp((WIDEST - d / s) / 1.5, 0, 1) * clamp((d / rs - 2.5) / 0.7, 0, 1), (1 - lag) * circle(d, s)};
}
// How long two of them still have, on circles that shrink. Per radian they lose the part 2 (waves + gas · lag) of their distance, times Einstein's
// (1 - 1.5rs/r) / (1 - 3rs/r), and less because the gas also holds up their fall. That decides how hard it blows, so it is worked out a few times
double left(const Hole& a, const Hole& b, double d) {
  double s = a.f.r + b.f.r, rs = RS * s, nu = a.M * b.M / sq(a.M + b.M), to = 3 * rs, fall = 0.1; const int N = 12;
  double t = PLUNGE * clamp((d / s - TOUCH) / (3 * RS - TOUCH), 0, 1) * rs / C; if (d <= to) return t;
  for (int i = 0; i < N; i++) {
    double r = to + (d - to) * (i + 0.5) / N, v = circle(r, s), turn = v / r, bend = (1 - to / 2 / r) / (1 - to / r); Brake k = brake(nu, r, s, 0);
    for (int n = 0; n < 6; n++) { double q = k.gas / turn * (1 + RAM * len(k.lag, fall)); fall = mix(fall, least(0.5, 2 * (k.waves / turn + q * k.lag) * bend / (1 + q * q / (1 - to / r))), 0.6); } // fall: how fast they come closer, as a part of how fast they circle
    t += (d - to) / N / (fall * v);
  }
  return t;
}
Pair* pairUp(Hole& a, Hole& b, double d, double s) {
  Pair* p = nullptr; for (auto& q : pairs) if (q->a == &a && q->b == &b) p = q.get();
  if (!p) { if (d > NEAR * s) return nullptr; pairs.push_back(std::make_unique<Pair>(Pair{&a, &b})); p = pairs.back().get(); p->left = most(AHEAD, left(a, b, d)); }
  double dx = world::dx(b.x - a.x), dy = world::dy(b.y - a.y), M = a.M + b.M; p->here = true; p->angle = std::atan2(dy, dx); p->turn = (dx * (b.vy - a.vy) - dy * (b.vx - a.vx)) / (d * d);
  p->cx = a.x + dx * b.M / M; p->cy = a.y + dy * b.M / M; p->d = d; p->f = clamp((NEAR - d / s) / (NEAR - TOUCH), 0, 1);
  p->strong = RIPPLE * 4 * a.M * b.M / (M * M) * clamp(std::log10(M) / 3, 0.3, 1.2) * least(1, TOUCH * s / d); // stronger the closer they are
  if (!p->wave) p->wave = gravity::wave(p->cx, p->cy); return p;
}
// one short step of the dance
void dance(double dt) {
  static vector<Hole*> L; static vector<Vec> pull; L.clear(); for (auto& h : list) if (h->arrive <= 0) L.push_back(h.get()); pull.assign(L.size(), {}); for (auto& p : pairs) p->here = false;
  for (size_t i = 0; i < L.size(); i++) for (size_t j = i + 1; j < L.size(); j++) {
    Hole &a = *L[i], &b = *L[j]; double dx = world::dx(b.x - a.x), dy = world::dy(b.y - a.y), s = a.f.r + b.f.r, d = std::sqrt(dx * dx + dy * dy); if (!d) d = 1; double r = most(d, TOUCH * s), h = dx * (b.vy - a.vy) - dy * (b.vx - a.vx);
    double k = C2 / 2 * RS * s / (r * r) * (1 + 3 * h * h / (C2 * r * r)) * a.there() * b.there() / d, wa = b.M / (a.M + b.M), wb = 1 - wa;
    pull[i].x += dx * k * wa; pull[i].y += dy * k * wa; pull[j].x -= dx * k * wb; pull[j].y -= dy * k * wb;
    if (!a.fade && !b.fade && (d < TOUCH * s || (d < NEAR * s && std::fabs(h) < 2 * RS * s * C && dx * (b.vx - a.vx) + dy * (b.vy - a.vy) < 0))) pairUp(a, b, d, s); // they can't miss any more, whoever else is near
    if (d < 520 && !a.told) { a.told = b.told = true; learned("hole:merger", "attract"); }
  }
  groups.clear();
  for (size_t i = 0; i < L.size(); i++) { Hole& h = *L[i]; h.ax = pull[i].x; h.ay = pull[i].y; h.vx += h.ax * dt; h.vy += h.ay * dt; cap(h.vx, h.vy); groups.push_back({h.M, h.f.r, h.x, h.y, h.vx, h.vy, {&h}}); }
  auto fading = [](const Group& g) { for (Hole* h : g.all) if (h->fade) return true; return false; };
  for (;;) { // the closest two that hold each other, again and again
    size_t P = 0, Q = 0; double near = WIDEST, dx = 0, dy = 0, d = 1, s = 1;
    for (size_t i = 0; i < groups.size(); i++) for (size_t j = i + 1; j < groups.size(); j++) {
      Group &p = groups[i], &q = groups[j]; double x = world::dx(q.x - p.x), y = world::dy(q.y - p.y), both = p.s + q.s, r2 = x * x + y * y; if (r2 >= sq(near * both)) continue; double r = std::sqrt(r2); if (!r) r = 1;
      double vx = q.vx - p.vx, vy = q.vy - p.vy; if (vx * vx + vy * vy > C2 * RS * both / r * (1 + sq(x * vy - y * vx) / (C2 * r * r)) || fading(p) || fading(q)) continue; // too fast: it flies on
      near = r / both; P = i; Q = j; dx = x; dy = y; d = r; s = both;
    }
    if (!Q) break;
    Group &p = groups[P], &q = groups[Q]; double M = p.M + q.M, ux = dx / d, uy = dy / d, vx = q.vx - p.vx, vy = q.vy - p.vy, v2 = vx * vx + vy * vy, born = 1; for (Group* g : {&p, &q}) for (Hole* h : g->all) born = least(born, h->born);
    Brake k = brake(p.M * q.M / (M * M), d, s, v2 ? least(1, sq(vx * ux + vy * uy) / v2) : 0); double round = k.speed * sense * std::sqrt(born), waves = std::exp(-k.waves * dt), gas = damp(k.gas * (1 + RAM * len(vx + uy * round, vy - ux * round) / k.speed), dt);
    double nx = vx * waves, ny = vy * waves; nx += (-uy * round - nx) * gas; ny += (ux * round - ny) * gas; cap(nx, ny);
    push(p, (vx - nx) * q.M / M, (vy - ny) * q.M / M); push(q, (nx - vx) * p.M / M, (ny - vy) * p.M / M);
    if (p.all.size() + q.all.size() == 2) pairUp(*p.all[0], *q.all[0], d, s);
    p = join(p, q, dx, dy); groups.erase(groups.begin() + long(Q));
  }
  for (auto& p : pairs) if (p->here && p->age < AHEAD) {
    Hole &a = *p->a, &b = *p->b; double dx = world::dx(b.x - a.x), dy = world::dy(b.y - a.y), d = std::sqrt(dx * dx + dy * dy), rest = AHEAD - p->age; if (!d) d = 1;
    double closer = -((b.vx - a.vx) * dx + (b.vy - a.vy) * dy) / d, slow = most(0, d - TOUCH * (a.f.r + b.f.r)) / (rest + 0.05), k = closer > slow ? (closer - slow) * damp(SOFT + 1 / (rest + 0.02), dt) / (d * (a.M + b.M)) : 0;
    a.vx -= dx * k * b.M; a.vy -= dy * k * b.M; b.vx += dx * k * a.M; b.vy += dy * k * a.M; p->age += dt;
  }
  for (Hole* h : L) { h->x += h->vx * dt; h->y += h->vy * dt; } for (auto& g : groups) { g.x += g.vx * dt; g.y += g.vy * dt; }
  for (size_t i = 0; i < L.size(); i++) for (size_t j = i + 1; j < L.size(); j++) {
    Hole &a = *L[i], &b = *L[j]; double s = a.f.r + b.f.r; if (a.born < 1 || b.born < 1 || a.fade || b.fade || world::dist2(a.x, a.y, b.x, b.y) > sq(TOUCH * s)) continue;
    Pair* p = pairUp(a, b, TOUCH * s, s); if (p->age < AHEAD * 0.7) continue; // so sudden that nobody had time to fold: they hold on to each other a moment longer
    coalesce(*p); return;
  }
}
}
double circle(double d, double s) { double rs = RS * s; return std::sqrt(rs * C2 / 2 / d / (1 - 1.5 * rs / most(d, 2.2 * rs))); }
double lossRate(double nu, double d, double s, double inward) { double GM = RS * s * C2 / 2, r = most(d, TOUCH * s); return LOSS * 8 / 15 * nu * GM * GM * GM / (C2 * C2 * C * r * r * r * r) * (12 - 11 * inward); }
void fall(double dt) {
  double fast = 0; for (size_t i = 0; i < list.size(); i++) for (size_t j = i + 1; j < list.size(); j++) { double s = list[i]->f.r + list[j]->f.r, d = most(TOUCH * s, world::dist(list[i]->x, list[i]->y, list[j]->x, list[j]->y)); fast = most(fast, circle(d, s) / d); }
  int n = int(clamp(std::ceil(fast * dt / 0.05), 1, 24)); for (int k = 0; k < n; k++) dance(dt / n); // close together they need shorter steps
}
// The drift of every hole, or of every group as a whole, which leaves the circling inside alone: a new heading every so often, and sudden kicks; walls turn it round
void wander(double dt) {
  for (auto& g : groups) {
    if (g.all.empty()) continue; Hole& h = **std::max_element(g.all.begin(), g.all.end(), [](Hole* a, Hole* b) { return a->M < b->M; }); const HoleFacts& f = h.f; double l = 0, r = 0, t = 0, b = 0, vx = g.vx, vy = g.vy;
    for (Hole* q : g.all) { double x = world::dx(q->x - g.x), y = world::dy(q->y - g.y); l = most(l, -x); r = most(r, x); t = most(t, -y); b = most(b, y); h.tvx += q->ax * q->M / g.M * dt * 0.5; h.tvy += q->ay * q->M / g.M * dt * 0.5; } // toward the others too, so that it doesn't just turn back to where it was going. What pulls inside the group cancels out
    if ((h.kickT -= dt) <= 0) { h.kickT = rnd(f.every0, f.every1); double a = rnd() * TAU, s = f.drift * rnd(0.4, 1.2); h.tvx = std::cos(a) * s; h.tvy = std::sin(a) * s; if (f.kick && chance(0.3)) { vx += std::cos(a) * f.drift * f.kick; vy += std::sin(a) * f.drift * f.kick; } }
    double m = 120 + f.r * 3, turn = f.drift * 0.3; if (g.x - l < m) h.tvx = most(std::abs(h.tvx), turn); if (g.x + r > W - m) h.tvx = -most(std::abs(h.tvx), turn); if (g.y - t < m) h.tvy = most(std::abs(h.tvy), turn); if (g.y + b > H - m) h.tvy = -most(std::abs(h.tvy), turn);
    double grip = f.grip; if (h.recoilT > 0) { grip *= 0.25; h.recoilT -= dt; } double k = damp(grip, dt); vx += (h.tvx - vx) * k; vy += (h.tvy - vy) * k; // heavy ones are slow to change course
    if (!world::wrap) {
      auto back = [](double low, double high, double size) { return low < 60 ? 60 - low : high > size - 60 ? size - 60 - high : 0; }; double x = back(g.x - l, g.x + r, W), y = back(g.y - t, g.y + b, H), far = 350 * dt;
      if (x * vx < 0) vx *= -0.5; if (y * vy < 0) vy *= -0.5; if (x || y) for (Hole* q : g.all) { q->x += clamp(x, -far, far); q->y += clamp(y, -far, far); }
    }
    push(g, vx - g.vx, vy - g.vy); for (Hole* q : g.all) { q->gx = g.vx; q->gy = g.vy; q->alone = clamp(q->alone + (g.all.size() > 1 ? -2 : 2) * dt, 0, 1); }
  }
}
void watch(double dt) {
  for (auto& h : list) h->pair = nullptr;
  for (size_t i = pairs.size(); i-- > 0;) {
    Pair& p = *pairs[i]; if (p.here) { p.a->pair = p.b->pair = &p; p.on = least(1, p.on + dt * 4); } else { p.on -= dt * 4; p.angle += p.turn * dt; if (p.on <= 0) { pairs.erase(pairs.begin() + long(i)); continue; } } // something came between them
    gravity::carry(p.wave, p.cx, p.cy); gravity::swing(p.wave, 2 * p.angle, p.strong * p.on); // the wave swings twice as fast as they circle
    if (rnd() < (0.3 + p.f) * p.on) grid::impulse(p.cx, p.cy, 200 + 900 * p.f, 300 + 300 * p.f); if (!p.here) continue;
    p.left = most(0, p.left - dt); p.left += (left(*p.a, *p.b, p.d) - p.left) * damp(3, dt); // an estimate, because anything can still pull on them
    if (!p.told) {
      p.told = true; double big = most(p.a->M, p.b->M), small = least(p.a->M, p.b->M);
      banner("INSPIRAL · " + massText(big) + " + " + massText(small) + " M☉", small / big > 0.08 ? "Two black holes are about to merge. A gravitational wave is coming: fold as it reaches you." : "A small black hole is falling into a much bigger one. The wave will be weak.", 2.2);
    }
    if (!p.chirped && p.left < 2.6) { p.chirped = true; sfx("chirp"); learned("hole:merger", "inspiral"); } // the sound is that long
  }
}
void forget(const Hole* h) { for (auto& p : pairs) if (p->a == h || p->b == h) { if (p->a) p->a->pair = nullptr; if (p->b) p->b->pair = nullptr; p->a = p->b = nullptr; p->here = false; } for (auto& g : groups) std::erase(g.all, h); }
void twins(double x, double y, double m1, double m2, const HoleSpec& o) {
  HoleSpec q = o; q.arrive = 0; Hole &a = *add(x, y, m1, q), &b = *add(x, y, m2, q); double s = a.f.r + b.f.r, d = s * (NEAR + 0.2), v = circle(d, s) * sense, w = b.M / (a.M + b.M);
  a.born = b.born = 1; a.x -= d * w; b.x += d * (1 - w); a.vy = -v * w; b.vy = v * (1 - w);
}
void mirror() { sense = -sense; for (auto& h : list) { h->tvx = -h->tvx; h->gx = -h->gx; } for (auto& g : groups) { g.x = W - g.x; g.vx = -g.vx; } for (auto& p : pairs) { p->cx = W - p->cx; p->angle = PI - p->angle; p->turn = -p->turn; } }
void noPairs() { pairs.clear(); groups.clear(); sense = 1; }
}

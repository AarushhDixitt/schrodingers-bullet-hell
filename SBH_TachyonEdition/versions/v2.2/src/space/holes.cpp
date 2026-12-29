#include "space/holes.h"
#include "core/rng.h"
#include "game/game.h"
#include "game/laws.h"
#include "look/sprites.h"
#include "meta/mods.h"
#include "sound/sound.h"
#include "space/bullets.h"
#include "space/gravity.h"
#include "space/grid.h"
#include "space/mass.h"
#include "space/particles.h"
#include <ctime>

namespace holes {
vector<std::unique_ptr<Hole>> list; vector<Ripples> waves;
namespace {
vector<std::unique_ptr<Pair>> pairs;
constexpr double HEAVIEST = 4.3e6;                        // as heavy as Sagittarius A*, the one in the middle of our galaxy
constexpr double RIPPLE = 26;                             // how far the strongest wave moves things, 300 units from the merger. The real ones LIGO measures move them by less than a thousandth of a proton
constexpr double WIDE = 0.24, SLOWLY = 3;                 // how far out of round a new hole is, and how much slower than in the equation it swings, or nobody would see it
constexpr double HAWKING = 0.2;                           // evaporation: the mass shrinks by HAWKING / M² per second, so only the small ones run out
struct Class { const char *id, *name; }; const Class CLASSES[] = {{"primordial", "primordial"}, {"stellar", "stellar"}, {"intermediate", "intermediate-mass"}, {"supermassive", "supermassive"}};
string subject(const Hole& h) { return string("hole:") + CLASSES[h.f.cls].id; }
double share(Kind k) { return k == Kind::Cat ? (game.mode == Mode::Arcade ? clamp(0.55 + 0.45 * game.D.bspd, 0.8, 1.1) : 1) : k == Kind::Enemy ? 1.6 : 0; } // how much of a hole's pull cats and enemies feel. Bullets fly freely, see gravity.h
bool setMass(Hole& h, double M) { int c = h.f.cls; h.M = clamp(M, 0.05, HEAVIEST); h.f = facts(h.M); return h.f.cls != c; }
// how far out a hole holds n cats that run this fast: closer than that they lose ground however they run. 0 if it can't
double reach(const Hole& h, int n, double run) { if (h.arrive > 0 || n < mass::holds(h.M)) return 0; 
  double k = mass::HELD_PULL * mass::cats(n) * share(Kind::Cat) * h.f.GM * h.there() / (cfg.player.grip * run), rs = h.f.r * RS, r = std::sqrt(k); if (r <= 0) return 0;
  for (int i = 0; i < 6; i++) r = std::sqrt(k * gravity::factor(rs, most(r, h.f.r))); return r > h.f.r ? r : 0; // r² √(1 - rs/r) = k, solved by putting the answer in again
}
struct HoleField : Field {
  HoleField() { parts = Acc | Sink | Slow | Fly | Drag; }
  void acc(Enemy*, double x, double y, Kind k, Vec& o, double w) override { double s = w * share(k); if (!s) return; Vec a = k == Kind::Cat ? gravity::walker(x, y, mass::outruns(player.n()), mass::HELD_PULL) : gravity::walker(x, y); o.x += a.x * s; o.y += a.y * s; }
  double fly(Enemy*, double x, double y, Kind k, float& vx, float& vy, double w, double dt) override { return k == Kind::Shot ? gravity::shine(x, y, vx, vy, dt) : gravity::fly(x, y, vx, vy, w, dt); }
  double slow(Enemy*, double x, double y, Kind k, Enemy*) override { return k == Kind::Enemy ? gravity::clock(x, y) : 1; } // bullets: in fly()
  void drag(Enemy*, double x, double y, Vec& o) override { Vec a = gravity::dragged(x, y); o.x += a.x; o.y += a.y; }
  Hole* sink(Enemy*, double x, double y, Kind k) override { // bullets feed it a little right away; an enemy does when it dies in there
    double extra = k == Kind::Cat ? 6 : k == Kind::Enemy ? 4 : 0;
    for (auto& h : list) if (h->born > 0.5 && h->fade <= 0.3 && world::dist2(h->x, h->y, x, y) < sq(h->f.r + extra)) { if (k == Kind::Bullet) h->fed += 0.025; if (k == Kind::Shot) h->fed += 0.01; return h.get(); }
    return nullptr;
  }
} theField;
double sampleMass(int cls) { // the heavier end opens up as the game goes on
  double L = game.level, top = 2 + least(2.95, 0.6 + L / 36 * 2.6);
  if (cls < 0) { static const vector<int> c = {0, 1, 2}; cls = weightedPick(c, [&](int k) { return k == 0 ? 2.2 : k == 1 ? 3 : L > 10 ? 2 : 0.6; }); }
  const double lo[] = {0.17, 0.5, 2, 5}, hi[] = {0.46, 1.98, top, 6.3}; return std::pow(10, rnd(lo[cls], hi[cls]));
}
void erase(size_t i) { list.erase(list.begin() + long(i)); if (list.empty()) sound::drone(false); }
void classUp(Hole& h) { const Class& c = CLASSES[h.f.cls]; ::feed(string("Now ") + (h.f.cls == 2 ? "an " : "a ") + c.name + " black hole", "gold", massText(h.M) + " M☉"); saw(subject(h)); if (h.f.cls == 3) learned("hole:supermassive", "formed"); }
void pop(Hole& h) { // the last of a primordial hole: one bright flash
  volley::ring(h.x, h.y, 14, 150, {.hue = Hue::ice, .r = 5.5, .life = 5}, rnd() * TAU); fx::ring(h.x, h.y, h.f.r, 160, 0.6, Hue::white, 5); fx::burst(h.x, h.y, 40, 380, {Hue::white, Hue::ice, Hue::cyan}, {.life = 0.7, .size = 4});
  game.post.flashOf(0.85, 0.95, 1, 0.35); sfx("pop"); ::feed("A black hole evaporated", "ice", "Hawking radiation"); learned("hole:primordial", "evaporate"); counted("hole:primordial");
}
// jets out of both poles: a dashed warning, then two sweeping beams, stronger for heavier holes
void jets(Hole& h, double dt) {
  h.jetA += dt * 0.05;
  if (h.jet == 0) { if ((h.jetT -= dt) <= 0) { h.jet = 1; h.jetT = 1.2 * game.tele(true); sfx("charge"); } }
  else if (h.jet == 1) { if ((h.jetT -= dt) <= 0) { h.jet = 2; h.jetT = 1.4 + h.f.r * 0.012; sfx("zap"); cam.shake(0.25); learned(subject(h), "jets"); } }
  else { h.jetA += dt * 0.45 * (h.f.cls >= 3 ? 1.3 : 1); for (double s : {0.0, PI}) game.beam(h.x, h.y, h.jetA + s, 1800, h.f.jetW, "polar jet"); if ((h.jetT -= dt) <= 0) { h.jet = 0; h.jetT = rnd(6, 10) * clamp(1.4 - h.f.r / 100, 0.7, 1.2); } }
}
// holes pull on each other: the lighter one falls toward the heavier, so neighbours curve together
void mutual(double dt) {
  for (size_t i = 0; i < list.size(); i++) for (size_t j = i + 1; j < list.size(); j++) {
    Hole &a = *list[i], &b = *list[j]; if (a.pair || b.pair || a.arrive > 0 || b.arrive > 0 || a.fade || b.fade) continue;
    double dx = world::dx(b.x - a.x), dy = world::dy(b.y - a.y), d2 = dx * dx + dy * dy, d = std::sqrt(d2); if (!d) d = 1; if (d > 1000) continue;
    double soft = sq(a.f.r + b.f.r) * 2, k = 0.4 * a.born * b.born, ga = k * b.f.GM / (d2 + soft) * dt, gb = k * a.f.GM / (d2 + soft) * dt, ux = dx / d, uy = dy / d;
    a.vx += ux * ga; a.vy += uy * ga; b.vx -= ux * gb; b.vy -= uy * gb; a.tvx += ux * ga * 0.5; a.tvy += uy * ga * 0.5; b.tvx -= ux * gb * 0.5; b.tvy -= uy * gb * 0.5; // the drift too, so that a hole doesn't just turn back to where it was going
    if (d < 520 && !a.told) { a.told = b.told = true; learned("hole:merger", "attract"); }
  }
}
// Two holes have become one. What comes out is what real mergers give: a hole a bit lighter than both together (the rest leaves
// as gravitational waves), a wave as strong as the masses make it, and a kick when the masses are unequal.
void coalesce(Pair p) {
  Hole &a = *p.a, &b = *p.b; double m1 = most(a.M, b.M), m2 = least(a.M, b.M), T = m1 + m2, nu = m1 * m2 / (T * T);
  double share = 0.0572 * nu + 0.498 * nu * nu, M = least(HEAVIEST, T * (1 - share));                                          // the share of the mass that is radiated: 4.8% for equal masses
  double chirp = std::pow(m1 * m2, 0.6) / std::pow(T, 0.2);                                                                   // sets how loud the wave is
  double kick = 12000 * nu * nu * std::sqrt(most(0, 1 - 4 * nu)) * (1 - 0.93 * nu);                                           // in km/s: none for equal masses, 175 at most
  double cx = (a.x * a.M + b.x * b.M) / T, cy = (a.y * a.M + b.y * b.M) / T, life = most(a.life, b.life); int c0 = std::max(a.f.cls, b.f.cls); const char* tag = a.tag;
  double turns = clamp(3.4641 * nu - 3.5171 * nu * nu + 2.5763 * nu * nu * nu + (a.M * a.M * a.turns + b.M * b.M * b.turns) / (T * T) * 0.4, 0, 0.98); // the circling becomes spin: 0.69 for equal masses (Barausse and Rezzolla, 2009)
  std::erase_if(list, [&](auto& h) { return h.get() == p.a || h.get() == p.b; });
  Hole& h = *add(cx, cy, M, {.arrive = 0, .life = life, .tag = tag}); h.born = 1; h.turns = turns;
  auto bell = gravity::ring(h.f.r * RS, turns); h.ring = {0, bell.w / SLOWLY, bell.tau * SLOWLY, 2 * p.angle, WIDE * 4 * nu, p.strong, p.wave};
  if (kick > 8) { double q = rnd() * TAU, v = 560 * kick / 175; h.vx = std::cos(q) * v; h.vy = std::sin(q) * v; h.tvx = h.vx * 0.2; h.tvy = h.vy * 0.2; h.recoilT = h.kickT = 1.6; fx::text(cx, cy + 70, str("recoil %.0f km/s", kick), Hue::ice, {.size = 13, .life = 1.6, .serif = true}); learned("hole:merger", "recoil"); }
  double s = clamp(std::log10(chirp) / 4, 0.04, 1.2), s1 = least(1, s); bool loud = s >= 0.2; waves.push_back({cx, cy, 30, gravity::WAVE, 12 + 22 * s, s, loud, 6 + 26 * s, false, {}});
  game.post.waves.push_back({cx, cy, 0, gravity::WAVE, 0, 2 + 2 * s, 0.008 + 0.025 * s}); grid::impulse(cx, cy, 600 + 2000 * s, 600 + 800 * s); cam.shake(0.2 + 0.6 * s1); if (loud) game.post.flashOf(0.8, 0.9, 1, 0.2 + 0.3 * s1);
  std::time_t now = std::time(nullptr); char date[16]; std::strftime(date, sizeof date, "GW%y%m%d", std::localtime(&now)); fx::text(cx, cy - 70, date, Hue::white, {.size = 14 + 8 * s1, .life = 2, .vy = -20}); // named after the day it was measured, like the real ones
  sfx("merger"); rumble(0.3 + 0.5 * s1, 400); ::feed(massText(m1) + " + " + massText(m2) + " → " + massText(M) + " M☉", "ice", massText(T * share) + " M☉ radiated");
  game.stats.mergers++; feat("merger"); learned("hole:merger", "merger"); learned("hole:merger", "massloss"); if (!loud) learned("hole:merger", "quiet"); counted("hole:merger");
  if (h.f.cls > c0) { const Class& c = CLASSES[h.f.cls]; banner(upper(c.name) + " BLACK HOLE", string("Two lighter holes merged into a ") + c.name + " one: " + massText(M) + " suns.", 2.2); saw(subject(h)); if (h.f.cls == 3) learned("hole:supermassive", "formed"); }
}
// What they lose to gravitational waves brings them together, slowly at first: the distance shrinks as (1 - t/T)^(1/4) (Peters,
// 1964), and they circle as fast as Kepler says, with the distance to the power of -3/2.
constexpr double TOUCH = 0.24;                            // they are one when this part of the first distance is left
void merge(double dt) { // two that drift close spiral in, faster and faster (the "chirp"), then merge
  for (size_t i = 0; i < list.size(); i++) for (size_t j = i + 1; j < list.size(); j++) {
    Hole &a = *list[i], &b = *list[j]; if (a.pair || b.pair || a.born < 1 || b.born < 1 || a.fade || b.fade || len(a.x - b.x, a.y - b.y) > (a.f.r + b.f.r) * 3.4) continue;
    pairs.push_back(std::make_unique<Pair>(Pair{&a, &b})); Pair& p = *pairs.back(); p.angle = std::atan2(b.y - a.y, b.x - a.x); p.r0 = len(a.x - b.x, a.y - b.y); p.cx = (a.x + b.x) / 2; p.cy = (a.y + b.y) / 2; a.pair = b.pair = &p; p.wave = gravity::wave(p.cx, p.cy);
    double big = most(a.M, b.M), small = least(a.M, b.M);
    banner("INSPIRAL · " + massText(big) + " + " + massText(small) + " M☉", small / big > 0.08 ? "Two black holes are about to merge. A gravitational wave is coming: fold as it reaches you." : "A small black hole is falling into a much bigger one. The wave will be weak.", 2.2); sfx("chirp"); learned("hole:merger", "inspiral");
  }
  for (size_t i = pairs.size(); i-- > 0;) {
    Pair& p = *pairs[i]; double f = least(1, (p.t += dt) / p.length), a = std::pow(1 - f * (1 - sq(sq(TOUCH))), 0.25), r = p.r0 * a, wa = p.a->M / (p.a->M + p.b->M); p.angle += dt * 2 * std::pow(a, -1.5); { double T = p.a->M + p.b->M; p.strong = RIPPLE * 4 * p.a->M * p.b->M / (T * T) * clamp(std::log10(T) / 3, 0.3, 1.2) * TOUCH / a; gravity::swing(p.wave, 2 * p.angle, p.strong); } /* stronger the closer they are */ double cs = std::cos(p.angle), sn = std::sin(p.angle);
    p.a->x = p.cx + cs * r * (1 - wa); p.a->y = p.cy + sn * r * (1 - wa); p.b->x = p.cx - cs * r * wa; p.b->y = p.cy - sn * r * wa; // both circle their common centre: the heavier one barely moves
    if (rnd() < 0.3 + f) grid::impulse(p.cx, p.cy, 200 + 900 * f, 300 + 300 * f);
    if (f >= 1) { Pair done = p; pairs.erase(pairs.begin() + long(i)); coalesce(done); }
  }
}
// The front of the wave, where it is strongest: a growing ring that hurts enemies (not real, and neither is that it hurts anyone; the rest
// of the wave is in gravity.h and only moves things). It wipes out bullets, and measures cats if it is loud enough
bool wave(Ripples& w, double dt) {
  w.r += w.speed * dt; auto in = [&](double x, double y) { return std::abs(world::dist(x, y, w.x, w.y) - w.r) < w.w; };
  for (Enemy* e : game.enemies.list()) {
    if (e->dead || e->boss || !in(e->x, e->y) || std::find(w.hit.begin(), w.hit.end(), e->id) != w.hit.end()) continue;
    w.hit.push_back(e->id); if (w.hurts) game.damage(*e, w.dmg, e->x, e->y);
  }
  for (int i = bullets.n - 1; i >= 0; i--) if (in(bullets[i].x, bullets[i].y) && rnd() < 0.6 * least(1, w.s * 2)) { fx::spawn(bullets[i].x, bullets[i].y, 0, 0, 0.3, 4, bullets[i].hue); bullets.kill(i); }
  if (w.hurts && !w.hitCat && !player.dead) {
    vector<int> set; for (int i = 0; i < player.n(); i++) if (player.cats[size_t(i)].grace <= 0 && in(player.cats[size_t(i)].x, player.cats[size_t(i)].y)) set.push_back(i);
    if (!set.empty()) { w.hitCat = true; if (player.safe()) { fx::text(player.x, player.y - 50, "surfed the wave", Hue::cyan, {.size = 15, .serif = true}); feat("ripple"); learned("hole:merger", "surf"); } else player.measureHit(set, "gravitational wave"); }
  }
  return w.r > len(W, H) + 200;
}
}
Field& field = theField;
const char* className(int c) { return CLASSES[c].name; }
const char* classId(int c) { return CLASSES[c].id; }
string massText(double M) { if (M < 10) return str("%.1f", M); if (M < 1e4) return str("%.0f", M); int e = int(std::floor(std::log10(M))); return str("%.1f×10", M / std::pow(10, e)) + supNum(e); }
HoleFacts facts(double M) { // the radius is softened: real horizons grow in step with the mass
  HoleFacts f; double lm = std::log10(most(0.1, M)); f.r = clamp(12 + 10 * lm, 8, 74); double k = f.r / 14; f.GM = 2.2e5 * std::pow(f.r, 1.6);
  f.drift = 130 * std::pow(k, -1.4) * clamp(1 - (lm - 3) / 2.6, 0.04, 1); f.every0 = 0.6 * std::pow(k, 1.1); f.every1 = 1.4 * std::pow(k, 1.1); f.grip = clamp(1.6 * std::pow(k, -1.3), 0.15, 1.8); f.kick = M < 3 ? 1.5 : M < 30 ? 0.8 : 0;
  f.hawk = 0.45 * std::pow(k, 1.8); f.jets = M >= 100; f.jetW = 9 + most(0, f.r - 38) * 0.4; f.cls = M >= 1e5 ? 3 : M >= 100 ? 2 : M >= 3 ? 1 : 0; return f; // hawk: seconds between two radiated bullets. Small holes are hot
}
void clear() { list.clear(); waves.clear(); pairs.clear(); gravity::clear(); sound::drone(false); }
Hole* add(double x, double y, double M, const HoleSpec& o) {
  auto h = std::make_unique<Hole>(); h->x = x; h->y = y; h->M = clamp(M, 0.3, HEAVIEST); h->f = facts(h->M); h->arrive = o.arrive; h->life = o.life; h->tag = o.tag; h->jetT = rnd(4, 8); h->jetA = rnd() * PI; h->lean = rnd(-0.4, 0.4); static int last = 0; h->id = ++last; h->turns = rnd(0.4, 0.95);
  list.push_back(std::move(h)); sound::drone(true); game.once("hole", "Bigger hole, fewer cats can outrun it. One always can."); return list.back().get();
}
Hole* spawn(const HoleSpec& o) { Vec p = game.farPoint(460, 280); return add(p.x, p.y, o.M ? o.M : sampleMass(o.cls), o); }
void evaporate(const char* tag) { for (auto& h : list) if (!*tag || !std::strcmp(h->tag, tag)) h->life = least(h->life, 0.8); }
Hole* holding(double x, double y, int n, double run) { for (auto& h : list) { double r = reach(*h, n, run); if (r && world::dist2(h->x, h->y, x, y) < r * r) return h.get(); } return nullptr; }
void feed(Hole& h, Enemy& e, double share) {
  double dm = e.mass * share * mass::MEAL; h.fed += dm; learned(subject(h), "feed"); fx::ring(h.x, h.y, h.f.r * (e.elite ? 5 : 2.6), h.f.r, 0.4, Hue::orange, e.elite ? 5 : 2.5);
  if (e.elite) fx::text(h.x, h.y - h.f.r * 1.6, str("+%.0f M☉", dm), Hue::gold, {.size = 16, .life = 1.4, .serif = true});
}
void tear(Hole& h, Enemy& e, double dt) { // an elite is heavy enough to fight it: the tide tears off a good part of its health, then it wrenches itself free
  double stuck = std::exp(-10 * dt); e.vx *= stuck; e.vy *= stuck; // or it would fall straight through and out on the other side
  double bite = e.maxHp * 0.28 * dt; e.hp -= bite; e.torn += bite; e.flash = most(e.flash, 0.06); if (rnd() < dt * 6) fx::spawn(e.x + rnd(-e.r, e.r), e.y + rnd(-e.r, e.r), 0, 0, 0.4, 4, Hue::orange);
  if ((e.tideT -= dt) <= 0) { e.tideT = 1.2; fx::text(e.x, e.y - e.r - 12, "tidal stress", Hue::orange, {.size = 12, .serif = true}); }
  bool dead = e.hp <= 0; if (!dead && e.torn < e.maxHp * mass::BITE) return;
  feed(h, e, mass::BITE); e.torn = 0; if (dead) { fx::text(e.x, e.y - 14, "spaghettified", Hue::orange, {.size = 14, .serif = true}); game.kill(e, "blackhole"); return; }
  auto u = enemies::toCat(e); double side = chance(0.5) ? 340 : -340; e.loose = mass::LOOSE; e.vx = -u.y * side; e.vy = u.x * side; // sideways, never at the cats
  learned(subject(h), "tear"); fx::text(e.x, e.y + e.r + 24, "tore free", Hue::white, {.size = 14, .serif = true});
}
bool threat(double pad) {
  for (auto& b : player.cats) { for (auto& w : waves) if (w.hurts && std::abs(world::dist(b.x, b.y, w.x, w.y) - w.r) < w.w + w.speed * 0.15 + pad) return true; for (auto& h : list) if (world::dist(b.x, b.y, h->x, h->y) < h->f.r + pad + 10) return true; }
  return false;
}
void update(double dt) {
  for (size_t i = list.size(); i-- > 0;) {
    Hole& h = *list[i];
    if (h.arrive > 0) { if ((h.arrive -= dt) <= 0) { grid::impulse(h.x, h.y, -900, 400); fx::ring(h.x, h.y, 300, 10, 0.5, Hue::orange, 4); sfx("boom"); saw(subject(h)); if (h.f.cls > 0) counted(subject(h)); } continue; }
    h.born = least(1, h.born + dt * 0.8);
    if (h.fed) { bool grew = setMass(h, h.M + h.fed); h.fed = 0; if (grew) classUp(h); }
    if (h.M < 3 && !h.pair) { setMass(h, h.M - HAWKING / (h.M * h.M) * dt); if (h.M < 0.6) learned("hole:primordial", "shrink"); if (h.M <= 0.25) { pop(h); erase(i); continue; } } // it speeds up as it shrinks
    if ((h.life -= dt) <= 0 && !h.fade) h.fade = 0.001; // it has stayed long enough and drifts away
    if (h.fade && (h.fade += dt / 1.2) >= 1) { if (!h.pair) { erase(i); ::feed("A black hole drifted away"); continue; } h.fade = 0; }
    if (auto& q = h.ring; q.t >= 0) { double k = std::exp(-(q.t += dt) / q.tau), a = q.phase + q.w * q.t; h.wobX = q.wide * k * std::cos(a); h.wobY = q.wide * k * std::sin(a); gravity::swing(q.wave, a, q.strong * k); if (k < 0.01) { q.t = -1; h.wobX = h.wobY = 0; } }
    if (h.pair) continue;
    const HoleFacts& f = h.f; // a new heading every so often, and sudden kicks. Heavy ones are slow to change course
    if ((h.kickT -= dt) <= 0) { h.kickT = rnd(f.every0, f.every1); double a = rnd() * TAU, s = f.drift * rnd(0.4, 1.2); h.tvx = std::cos(a) * s; h.tvy = std::sin(a) * s; if (f.kick && chance(0.3)) { h.vx += std::cos(a) * f.drift * f.kick; h.vy += std::sin(a) * f.drift * f.kick; } }
    double m = 120 + f.r * 3, turn = f.drift * 0.3; if (h.x < m) h.tvx = most(std::abs(h.tvx), turn); if (h.x > W - m) h.tvx = -most(std::abs(h.tvx), turn); if (h.y < m) h.tvy = most(std::abs(h.tvy), turn); if (h.y > H - m) h.tvy = -most(std::abs(h.tvy), turn);
    double grip = f.grip; if (h.recoilT > 0) { grip *= 0.25; h.recoilT -= dt; } double k = damp(grip, dt); h.vx += (h.tvx - h.vx) * k; h.vy += (h.tvy - h.vy) * k; h.x += h.vx * dt; h.y += h.vy * dt;
    if (!world::wrap) { if (h.x < 60 || h.x > W - 60) h.vx *= -0.5; if (h.y < 60 || h.y > H - 60) h.vy *= -0.5; h.x = clamp(h.x, 60, W - 60); h.y = clamp(h.y, 60, H - 60); }
    // the accretion disk: glowing dust that spirals in, only drawn without space bending. It turns by Kepler's third law: the further out, the slower, to the power of -3/2
    if (double(h.disk.size()) < 50 + f.r * 2 && rnd() < 0.9) { static const int HOT[] = {Hue::white, Hue::ice, Hue::cyan}, WARM[] = {Hue::pink, Hue::violet, Hue::white, Hue::gold}; h.disk.push_back({rnd(f.r * 1.5, f.r * 4.2), rnd() * TAU, rnd(1.5, 4), 0, h.M < 3 ? looks().pick(HOT) : looks().pick(WARM)}); }
    std::erase_if(h.disk, [&](Hole::Dust& d) { d.t += dt; d.a += dt * 1.9 * std::pow(f.r * 3 / d.r, 1.5) * std::sqrt(30 / f.r); d.r -= dt * 9; return d.t > d.life || d.r < f.r; });
    if ((h.hawk -= dt) <= 0) {
      h.hawk = f.hawk * rnd(0.8, 1.25); if (game.mode != Mode::Lab && h.fade <= 0) { double a = rnd() * TAU, cs = std::cos(a), sn = std::sin(a); volley::fire(h.x + cs * (f.r + 22), h.y + sn * (f.r + 22), cs * 90, sn * 90, {.hue = h.M < 3 ? int(Hue::ice) : int(Hue::white), .r = 5.5, .life = 7}); }
      if (h.M < 3) learned("hole:primordial", "hawking");
    }
    if (f.jets && h.fade <= 0) jets(h, dt);
  }
  mutual(dt); merge(dt); for (size_t i = waves.size(); i-- > 0;) if (wave(waves[i], dt)) waves.erase(waves.begin() + long(i));
  gravity::begin(); for (auto& h : list) if (double k = h->there(); k > 0) { double rs = h->f.r * RS * k; bool walks = !h->pair; gravity::tell(h->id, {h->x, h->y, walks ? h->vx : 0, walks ? h->vy : 0, rs, h->f.GM * k, gravity::spun(rs, h->turns), h->f.r, h->M}); } // what the rest of the world gets to know
  gravity::end(dt);
}

// ----- drawing -----
// how the disc lies: jets leave along its axis, so it is square to them. A hole too light for jets only leans a little
static double roll(const Hole& h) { return h.f.jets ? h.jetA + PI / 2 : h.lean; }
static vector<Hole*> shaded() { // the holes that are drawn from the equations, in draw/post.cpp: the six widest ones in view
  vector<std::pair<double, Hole*>> v; vector<Hole*> out; if (!mass::shows(mass::Holes)) return out;
  for (auto& h : list) { double r = h->f.r * SHADOW * cam.zoom * h->there(), pad = r * 16; Vec p = cam.toScene(cam.nearX(h->x), cam.nearY(h->y)); if (r > 0.5 && p.x > -pad && p.y > -pad && p.x < screen.sw + pad && p.y < screen.sh + pad) v.push_back({r, h.get()}); }
  std::stable_sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.first > b.first; }); for (auto& [r, h] : v) if (out.size() < 6) out.push_back(h); return out;
}
static void arms(GpuCanvas& c, double R, bool hot, double turn) { // the disc without the shader: two arms in the colours of heat that trail behind the turn, pink and violet between them
  using Ramp = std::array<Rgb, 3>; Ramp heat = hot ? Ramp{{{60, 90, 255}, {90, 175, 255}, {220, 242, 255}}} : Ramp{{{245, 60, 35}, {255, 145, 50}, {255, 240, 205}}}, gap = hot ? Ramp{{{80, 64, 255}, {80, 105, 255}, {80, 150, 255}}} : Ramp{{{130, 60, 255}, {195, 68, 205}, {255, 75, 155}}}; // from outside to inside
  auto arm = [&](double a0, double r0, double r1, const Ramp& q, double light, double w) { // the colour only depends on how far out it is, and it fades in from outside
    c.strokeStyle = c.radial(0, 0, r1 * R, 0, 0, r0 * R, {{0, ink(q[2], light)}, {0.5, ink(q[1], light)}, {0.72, ink(mix(q[0], q[1], 0.56), light)}, {1, ink(q[0], 0)}}); c.lineWidth = w * R; c.beginPath();
    for (int j = 0; j <= 48; j++) { double r = mix(r0, r1, j / 48.0), a = turn + a0 - 3.75 * std::log(r / 1.6), x = std::cos(a) * r * R, y = std::sin(a) * r * R; if (j) c.lineTo(x, y); else c.moveTo(x, y); }
    c.stroke();
  };
  for (double a0 : {0.0, PI}) { arm(a0 + 1.57, 3.8, 1.75, gap, 0.35, 0.34); arm(a0, 4.1, 1.7, heat, 0.18, 0.75); arm(a0, 4.1, 1.7, heat, 0.6, 0.36); }
}
void draw(GpuCanvas& c) {
  constexpr double TILT = 0.86; auto bent = shaded();
  c.blend = Blend::Light;
  for (auto& w : waves) { double k = clamp(0.25 + w.s, 0.25, 1); struct { double d, a, lw; } L[] = {{0, 0.75, 4}, {-w.w, 0.25, 2}, {w.w, 0.25, 2}}; for (auto& l : L) { c.strokeStyle = ink(PAL[Hue::ice], l.a * k); c.lineWidth = l.lw * (0.5 + 0.5 * k); c.ring(cam.nearX(w.x), cam.nearY(w.y), most(1, w.r + l.d)); } }
  c.blend = Blend::Over; c.align = Align::Center;
  for (auto& p : pairs) { double f = p->t / p->length, x = cam.nearX(p->cx), y = cam.nearY(p->cy); for (int k = 0; k < 3; k++) warn::ring(c, x, y, std::fmod(game.now * 300 + k * 120, 360) + 40, PAL[Hue::ice], 0.3 + 0.4 * f, {6, 10}); }
  for (auto& hp : list) {
    Hole& h = *hp; double x = cam.nearX(h.x), y = cam.nearY(h.y), R = h.f.r; bool hot = h.M < 3;
    if (h.arrive > 0) { double f = 1 - h.arrive / 1.6; warn::ring(c, x, y, 260 * (1 - f) + R, PAL[Hue::orange], 0.3 + 0.5 * f); c.font = {Type::HudBold, 12.5}; c.fillStyle = ink({255, 170, 90}, 0.8); c.label("SOMETHING HEAVY", x, y - 40); continue; }
    double k = h.there(), s = R / 30; if (h.jet) for (double q : {0.0, PI}) warn::beam(c, x, y, h.jetA + q, 1800, h.f.jetW, {170, 210, 255}, h.jet, game.now);
    halo(c, hot ? Hue::ice : Hue::violet, x, y, 150 * s, (hot ? 0.6 : 0.3) * k); if (hot) halo(c, Hue::white, x, y, 70 * s, clamp(0.9 / h.M, 0.2, 1) * k); // hotter as it shrinks
    if (std::find(bent.begin(), bent.end(), &h) != bent.end()) { c.fillStyle = BLACK; c.dot(x, y, R * 0.45 * k); continue; } // its shadow, its disc and the bent light come at the very end, see draw/post.cpp
    // with "Space bending" off: the same hole, drawn flat, its disc seen from above
    Mat m = c.m; c.translate(x, y); if (double e = len(h.wobX, h.wobY); e > 0.002) { double a = std::atan2(h.wobY, h.wobX) / 2; c.rotate(a); c.scale(1 + e, 1 - e); c.rotate(-a); } c.rotate(roll(h)); c.blend = Blend::Light;
    c.scale(1, TILT); arms(c, R * k, hot, game.now * 0.6 * std::sqrt(30 / R));
    for (auto& d : h.disk) c.sprite(sprites::glow(d.hue, 32), std::cos(d.a) * d.r, std::sin(d.a) * d.r, 10, 10, addLight(WHITE, least(1, d.t * 3) * (1 - d.t / d.life) * k));
    c.scale(1, 1 / TILT); c.blend = Blend::Over; c.fillStyle = BLACK; c.dot(0, 0, R * 1.3 * k); c.blend = Blend::Light; c.strokeStyle = ink({200, 190, 255}, 0.95); c.lineWidth = 1.8; c.ring(0, 0, R * 1.38 * k); c.blend = Blend::Over; c.m = m;
  }
  c.align = Align::Left;
}
void labels(Canvas& c) { // on the HUD, where nothing bends them. In points
  double run = cfg.player.speed * mods.speed * laws::mul(&Law::grip), z = cam.zoom / screen.rs;
  for (auto& p : pairs) { Vec q = cam.toPoint(cam.nearX(p->cx), cam.nearY(p->cy)); c.align = Align::Center; c.font = {Type::HudBold, 13}; c.fillStyle = ink(0xcfe9ff); c.label(str("MERGER IN %.1f", most(0, p->length - p->t)), q.x, most(90, q.y - (p->r0 / 2 + most(p->a->f.r, p->b->f.r) * 4.6) * z)); c.align = Align::Left; }
  for (auto& hp : list) {
    Hole& h = *hp; double k = h.there(); if (h.arrive > 0 || k < 0.4) continue; Vec p = cam.toPoint(cam.nearX(h.x), cam.nearY(h.y)); if (p.x < -60 || p.x > screen.w + 60 || p.y < -60 || p.y > screen.h + 60) continue;
    c.alpha = 0.7 * k; c.align = Align::Center; c.font = {Type::Hud, 11.4}; c.fillStyle = h.M < 3 ? ink(0xcfe9ff) : ink(0xffd9a8); c.label(massText(h.M) + " M☉", p.x, p.y + h.f.r * (mass::shows(mass::Holes) ? 4.6 : 1.9) * z + 16); c.alpha = 1; c.align = Align::Left;
    // as many cats as you are now can't outrun the hole inside this circle. It shows as you come near, and turns red once it holds you
    double r = player.dead ? 0 : reach(h, player.n(), run); if (!r) continue; double d = world::dist(h.x, h.y, player.x, player.y), near = clamp(2 - d / (r + 160), 0, 1) * k; if (near <= 0) continue;
    bool in = d < r; c.strokeStyle = in ? ink({255, 80, 110}, 0.9 * k) : ink({255, 190, 110}, 0.5 * near); c.lineWidth = in ? 2 : 1.4; c.setLineDash({5, 7}); c.ring(p.x, p.y, r * z); c.setLineDash({});
  }
}
void post(Looks& L) {
  double co = std::cos(2 * cam.rot), si = std::sin(2 * cam.rot);
  for (Hole* h : shaded()) { Vec p = cam.toScene(cam.nearX(h->x), cam.nearY(h->y)); L.holes.push_back({p.x, p.y, h->f.r * SHADOW * cam.zoom * h->there(), roll(*h) + cam.rot, 2 * std::sqrt(30 / h->f.r), h->M < 3 ? 1.0 : 0.0, 1, h->wobX * co - h->wobY * si, h->wobX * si + h->wobY * co}); }
}
}

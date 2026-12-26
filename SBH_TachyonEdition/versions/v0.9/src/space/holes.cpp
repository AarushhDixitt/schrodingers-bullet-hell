#include "space/holes.h"
#include "core/rng.h"
#include "game/game.h"
#include "game/laws.h"
#include "look/sprites.h"
#include "meta/mods.h"
#include "sound/sound.h"
#include "space/bullets.h"
#include "space/grid.h"
#include "space/mass.h"
#include "space/particles.h"
#include <ctime>

namespace holes {
vector<std::unique_ptr<Hole>> list; vector<Ripples> waves;
namespace {
vector<std::unique_ptr<Pair>> pairs;
constexpr double HEAVIEST = 4.3e6;                        // as heavy as Sagittarius A*, the one in the middle of our galaxy
constexpr double HAWKING = 0.2;                           // evaporation: the mass shrinks by HAWKING / M² per second, so only the small ones run out
struct Class { const char *id, *name; }; const Class CLASSES[] = {{"primordial", "primordial"}, {"stellar", "stellar"}, {"intermediate", "intermediate-mass"}, {"supermassive", "supermassive"}};
string subject(const Hole& h) { return string("hole:") + CLASSES[h.f.cls].id; }
double pullOf(const Hole& h, Kind k) { static const double K[] = {1, 1.6, 4, 2, 0}; return K[int(k)] * h.f.GM * h.there() * (k == Kind::Cat && game.mode == Mode::Arcade ? clamp(0.55 + 0.45 * game.D.bspd, 0.8, 1.1) : 1); }
bool setMass(Hole& h, double M) { int c = h.f.cls; h.M = clamp(M, 0.05, HEAVIEST); h.f = facts(h.M); return h.f.cls != c; }
// how far out a hole holds n cats that run this fast: closer than that they lose ground however they run. 0 if it can't
double reach(const Hole& h, int n, double run) { if (h.arrive > 0 || n < mass::holds(h.M)) return 0; return std::sqrt(most(0, mass::HELD_PULL * mass::cats(n) * pullOf(h, Kind::Cat) / (cfg.player.grip * run) - sq(h.f.r * 1.5))); }
struct HoleField : Field {
  HoleField() { parts = Acc | Sink; }
  void acc(Enemy*, double x, double y, Kind k, Vec& o, double w) override { for (auto& h : list) if (h->born > 0) fields::pull(o, x, y, h->x, h->y, w * (k == Kind::Cat && player.n() >= mass::holds(h->M) ? mass::HELD_PULL : 1) * pullOf(*h, k), sq(h->f.r * 1.5)); }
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
  std::erase_if(list, [&](auto& h) { return h.get() == p.a || h.get() == p.b; });
  Hole& h = *add(cx, cy, M, {.arrive = 0, .life = life, .tag = tag}); h.born = 1;
  if (kick > 8) { double q = rnd() * TAU, v = 560 * kick / 175; h.vx = std::cos(q) * v; h.vy = std::sin(q) * v; h.tvx = h.vx * 0.2; h.tvy = h.vy * 0.2; h.recoilT = h.kickT = 1.6; fx::text(cx, cy + 70, str("recoil %.0f km/s", kick), Hue::ice, {.size = 13, .life = 1.6, .serif = true}); learned("hole:merger", "recoil"); }
  double s = clamp(std::log10(chirp) / 4, 0.04, 1.2), s1 = least(1, s); bool loud = s >= 0.2; waves.push_back({cx, cy, 30, 640, 12 + 22 * s, s, loud, 6 + 26 * s, false, {}});
  game.post.waves.push_back({cx, cy, 0, 2600, 0, 2 + 2 * s, 0.008 + 0.025 * s}); grid::impulse(cx, cy, 600 + 2000 * s, 600 + 800 * s); cam.shake(0.2 + 0.6 * s1); if (loud) game.post.flashOf(0.8, 0.9, 1, 0.2 + 0.3 * s1);
  std::time_t now = std::time(nullptr); char date[16]; std::strftime(date, sizeof date, "GW%y%m%d", std::localtime(&now)); fx::text(cx, cy - 70, date, Hue::white, {.size = 14 + 8 * s1, .life = 2, .vy = -20}); // named after the day it was measured, like the real ones
  sfx("merger"); rumble(0.3 + 0.5 * s1, 400); ::feed(massText(m1) + " + " + massText(m2) + " → " + massText(M) + " M☉", "ice", massText(T * share) + " M☉ radiated");
  game.stats.mergers++; feat("merger"); learned("hole:merger", "merger"); learned("hole:merger", "massloss"); if (!loud) learned("hole:merger", "quiet"); counted("hole:merger");
  if (h.f.cls > c0) { const Class& c = CLASSES[h.f.cls]; banner(upper(c.name) + " BLACK HOLE", string("Two lighter holes merged into a ") + c.name + " one: " + massText(M) + " suns.", 2.2); saw(subject(h)); if (h.f.cls == 3) learned("hole:supermassive", "formed"); }
}
void merge(double dt) { // two that drift close spiral in, faster and faster (the "chirp"), then merge
  for (size_t i = 0; i < list.size(); i++) for (size_t j = i + 1; j < list.size(); j++) {
    Hole &a = *list[i], &b = *list[j]; if (a.pair || b.pair || a.born < 1 || b.born < 1 || a.fade || b.fade || len(a.x - b.x, a.y - b.y) > (a.f.r + b.f.r) * 3.4) continue;
    pairs.push_back(std::make_unique<Pair>(Pair{&a, &b})); Pair& p = *pairs.back(); p.angle = std::atan2(b.y - a.y, b.x - a.x); p.r0 = len(a.x - b.x, a.y - b.y); p.cx = (a.x + b.x) / 2; p.cy = (a.y + b.y) / 2; a.pair = b.pair = &p;
    double big = most(a.M, b.M), small = least(a.M, b.M);
    banner("INSPIRAL · " + massText(big) + " + " + massText(small) + " M☉", small / big > 0.08 ? "Two black holes are about to merge. A gravitational wave is coming: fold as it reaches you." : "A small black hole is falling into a much bigger one. The wave will be weak.", 2.2); sfx("chirp"); learned("hole:merger", "inspiral");
  }
  for (size_t i = pairs.size(); i-- > 0;) {
    Pair& p = *pairs[i]; double f = (p.t += dt) / p.length, r = p.r0 * (1 - f * f), wa = p.a->M / (p.a->M + p.b->M); p.angle += dt * (2 + 14 * f * f); double cs = std::cos(p.angle), sn = std::sin(p.angle);
    p.a->x = p.cx + cs * r * (1 - wa); p.a->y = p.cy + sn * r * (1 - wa); p.b->x = p.cx - cs * r * wa; p.b->y = p.cy - sn * r * wa; // both circle their common centre: the heavier one barely moves
    if (rnd() < 0.3 + f) grid::impulse(p.cx, p.cy, 200 + 900 * f, 300 + 300 * f);
    if (f >= 1) { Pair done = p; pairs.erase(pairs.begin() + long(i)); coalesce(done); }
  }
}
// a gravitational wave: a growing ring that shoves and hurts enemies, wipes out bullets, and measures cats if it is loud enough
bool wave(Ripples& w, double dt) {
  w.r += w.speed * dt; auto in = [&](double x, double y) { return std::abs(world::dist(x, y, w.x, w.y) - w.r) < w.w; };
  for (Enemy* e : game.enemies.list()) {
    if (e->dead || e->boss || !in(e->x, e->y) || std::find(w.hit.begin(), w.hit.end(), e->id) != w.hit.end()) continue;
    w.hit.push_back(e->id); double a = std::atan2(e->y - w.y, e->x - w.x); e->vx += std::cos(a) * 500 * w.s / e->mass; e->vy += std::sin(a) * 500 * w.s / e->mass; if (w.hurts) game.damage(*e, w.dmg, e->x, e->y);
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
void clear() { list.clear(); waves.clear(); pairs.clear(); sound::drone(false); }
Hole* add(double x, double y, double M, const HoleSpec& o) {
  auto h = std::make_unique<Hole>(); h->x = x; h->y = y; h->M = clamp(M, 0.3, HEAVIEST); h->f = facts(h->M); h->arrive = o.arrive; h->life = o.life; h->tag = o.tag; h->jetT = rnd(4, 8); h->jetA = rnd() * PI;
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
    if (h.pair) continue;
    const HoleFacts& f = h.f; // a new heading every so often, and sudden kicks. Heavy ones are slow to change course
    if ((h.kickT -= dt) <= 0) { h.kickT = rnd(f.every0, f.every1); double a = rnd() * TAU, s = f.drift * rnd(0.4, 1.2); h.tvx = std::cos(a) * s; h.tvy = std::sin(a) * s; if (f.kick && chance(0.3)) { h.vx += std::cos(a) * f.drift * f.kick; h.vy += std::sin(a) * f.drift * f.kick; } }
    double m = 120 + f.r * 3, turn = f.drift * 0.3; if (h.x < m) h.tvx = std::abs(h.tvx) + turn; if (h.x > W - m) h.tvx = -std::abs(h.tvx) - turn; if (h.y < m) h.tvy = std::abs(h.tvy) + turn; if (h.y > H - m) h.tvy = -std::abs(h.tvy) - turn;
    double grip = f.grip; if (h.recoilT > 0) { grip *= 0.25; h.recoilT -= dt; } double k = damp(grip, dt); h.vx += (h.tvx - h.vx) * k; h.vy += (h.tvy - h.vy) * k; h.x += h.vx * dt; h.y += h.vy * dt;
    if (!world::wrap) { if (h.x < 60 || h.x > W - 60) h.vx *= -0.5; if (h.y < 60 || h.y > H - 60) h.vy *= -0.5; h.x = clamp(h.x, 60, W - 60); h.y = clamp(h.y, 60, H - 60); }
    if (mass::shows(mass::Holes)) grid::attract(h.x, h.y, 5000 + f.GM / 6000 * h.born, 260 + f.r * 7, dt);
    // the accretion disk: glowing dust that spirals in
    if (double(h.disk.size()) < 50 + f.r * 2 && rnd() < 0.9) { static const int HOT[] = {Hue::white, Hue::ice, Hue::cyan}, WARM[] = {Hue::orange, Hue::amber, Hue::white, Hue::gold}; h.disk.push_back({rnd(f.r * 1.5, f.r * 4.2), rnd() * TAU, rnd(1.5, 4), 0, h.M < 3 ? looks().pick(HOT) : looks().pick(WARM)}); }
    std::erase_if(h.disk, [&](Hole::Dust& d) { d.t += dt; d.a += dt * 380 / d.r; d.r -= dt * 9; return d.t > d.life || d.r < f.r; });
    if ((h.hawk -= dt) <= 0) {
      h.hawk = f.hawk * rnd(0.8, 1.25); if (game.mode != Mode::Lab && h.fade <= 0) { double a = rnd() * TAU, cs = std::cos(a), sn = std::sin(a); volley::fire(h.x + cs * (f.r + 22), h.y + sn * (f.r + 22), cs * 90, sn * 90, {.hue = h.M < 3 ? int(Hue::ice) : int(Hue::white), .r = 5.5, .life = 7}); }
      if (h.M < 3) learned("hole:primordial", "hawking");
    }
    if (f.jets && h.fade <= 0) jets(h, dt);
  }
  mutual(dt); merge(dt); for (size_t i = waves.size(); i-- > 0;) if (wave(waves[i], dt)) waves.erase(waves.begin() + long(i));
}

// ----- drawing -----
void draw(GpuCanvas& c) {
  constexpr double TILT = 0.28; // we look at the disk from the side
  c.blend = Blend::Light;
  for (auto& w : waves) { double k = clamp(0.25 + w.s, 0.25, 1); struct { double d, a, lw; } L[] = {{0, 0.75, 4}, {-w.w, 0.25, 2}, {w.w, 0.25, 2}}; for (auto& l : L) { c.strokeStyle = ink(PAL[Hue::ice], l.a * k); c.lineWidth = l.lw * (0.5 + 0.5 * k); c.ring(cam.nearX(w.x), cam.nearY(w.y), most(1, w.r + l.d)); } }
  c.blend = Blend::Over; c.align = Align::Center;
  for (auto& p : pairs) { double f = p->t / p->length, x = cam.nearX(p->cx), y = cam.nearY(p->cy); for (int k = 0; k < 3; k++) warn::ring(c, x, y, std::fmod(game.now * 300 + k * 120, 360) + 40, PAL[Hue::ice], 0.3 + 0.4 * f, {6, 10}); c.font = {Type::HudBold, 15}; c.fillStyle = ink(0xcfe9ff); c.fillText(str("MERGER IN %.1f", most(0, p->length - p->t)), x, y - 90); }
  for (auto& hp : list) {
    Hole& h = *hp; double x = cam.nearX(h.x), y = cam.nearY(h.y), R = h.f.r; bool hot = h.M < 3;
    if (h.arrive > 0) { double f = 1 - h.arrive / 1.6; warn::ring(c, x, y, 260 * (1 - f) + R, PAL[Hue::orange], 0.3 + 0.5 * f); c.font = {Type::HudBold, 12.5}; c.fillStyle = ink({255, 170, 90}, 0.8); c.fillText("SOMETHING HEAVY", x, y - 40); continue; }
    double k = h.there(), s = R / 30; if (h.jet) for (double q : {0.0, PI}) warn::beam(c, x, y, h.jetA + q, 1800, h.f.jetW, {170, 210, 255}, h.jet, game.now);
    halo(c, hot ? Hue::ice : Hue::orange, x, y, 150 * s, (hot ? 0.6 : 0.45) * k); if (hot) halo(c, Hue::white, x, y, 70 * s, clamp(0.9 / h.M, 0.2, 1) * k); // hotter as it shrinks
    auto disk = [&](bool front) { for (auto& d : h.disk) { double sn = std::sin(d.a); if ((sn > 0) == front) c.sprite(sprites::glow(d.hue, 32), x + std::cos(d.a) * d.r, y + sn * d.r * TILT, 10, 10, addLight(WHITE, least(1, d.t * 3) * (1 - d.t / d.life) * k)); } };
    c.blend = Blend::Light; c.strokeStyle = hot ? ink({200, 235, 255}, 0.55) : ink({255, 190, 110}, 0.55); c.lineWidth = 5 * k * s; c.beginPath(); c.ellipse(x, y - 4 * s, R * 2.1 * k, R * 1.55 * k, 0, PI, TAU); c.stroke(); // the far side of the disk, bent over the top by gravity
    disk(false); c.blend = Blend::Over; c.fillStyle = BLACK; c.dot(x, y, R * 1.1 * k); c.blend = Blend::Light;
    c.strokeStyle = ink({255, 236, 200}, 0.95); c.lineWidth = 1.8; c.ring(x, y, R * 1.18 * k); c.strokeStyle = hot ? ink({150, 220, 255}, 0.7) : ink({255, 160, 70}, 0.7); c.lineWidth = 7 * k * s; c.beginPath(); c.ellipse(x, y, R * 3.6 * k, R * 3.6 * TILT * k, 0, 0, PI); c.stroke();
    disk(true); c.blend = Blend::Over;
  }
  c.align = Align::Left;
}
void labels(Canvas& c) { // on the HUD, where nothing bends them. In points
  double run = cfg.player.speed * mods.speed * laws::mul(&Law::grip), z = cam.zoom / screen.rs;
  for (auto& hp : list) {
    Hole& h = *hp; double k = h.there(); if (h.arrive > 0 || k < 0.4) continue; Vec p = cam.toPoint(cam.nearX(h.x), cam.nearY(h.y)); if (p.x < -60 || p.x > screen.w + 60 || p.y < -60 || p.y > screen.h + 60) continue;
    c.alpha = 0.7 * k; c.align = Align::Center; c.font = {Type::Hud, 11.4}; c.fillStyle = h.M < 3 ? ink(0xcfe9ff) : ink(0xffd9a8); c.fillText(massText(h.M) + " M☉", p.x, p.y + h.f.r * 1.9 * z + 16); c.alpha = 1; c.align = Align::Left;
    // as many cats as you are now can't outrun the hole inside this circle. It shows as you come near, and turns red once it holds you
    double r = player.dead ? 0 : reach(h, player.n(), run); if (!r) continue; double d = world::dist(h.x, h.y, player.x, player.y), near = clamp(2 - d / (r + 160), 0, 1) * k; if (near <= 0) continue;
    bool in = d < r; c.strokeStyle = in ? ink({255, 80, 110}, 0.9 * k) : ink({255, 190, 110}, 0.5 * near); c.lineWidth = in ? 2 : 1.4; c.setLineDash({5, 7}); c.ring(p.x, p.y, r * z); c.setLineDash({});
  }
}
void post(Looks& L) { for (auto& h : list) if (h->born > 0) { double k = h->there(); Vec p = cam.toScene(cam.nearX(h->x), cam.nearY(h->y)); L.lenses.push_back({p.x, p.y, 64 * (h->f.r / 30) * cam.zoom * k, h->f.r * 1.05 * cam.zoom * k}); } }
}

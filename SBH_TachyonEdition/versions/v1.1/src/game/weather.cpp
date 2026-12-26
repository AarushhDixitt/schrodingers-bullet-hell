// Space weather. Every kind has a few lines of its own; when they come is decided at the bottom.
#include "core/files.h"
#include "game/game.h"
#include "game/laws.h"
#include "game/waves.h"
#include "game/weather.h"
#include "look/pen.h"
#include "sound/sound.h"
#include "space/bullets.h"
#include "space/holes.h"
#include "space/particles.h"

namespace {
struct Sweep { double x, y, a, t, most; };                 // something will shoot along here in t seconds
template <class F> void sweep(vector<Sweep>& list, double dt, F fire) { for (size_t i = list.size(); i-- > 0;) if ((list[i].t -= dt) <= 0) { Sweep w = list[i]; list.erase(list.begin() + long(i)); fire(w); } }
void countdown(Canvas& c, const string& s, double x, double y, u32 col) { pen::word(c, s, x, y, {Type::HudBold, 14}, hex(col)); }

struct Meteors : Weather {
  vector<Sweep> soon; double next = 0.4; int side = rndi(0, 3);
  void update(double dt) override {
    if (t < length - 1.5 && (next -= dt) <= 0) {
      next = rnd(0.3, 0.6) / std::sqrt(game.fireRate); double f = rnd(0.05, 0.95), tilt = rnd(-0.35, 0.35), T = game.tele() * 1.1; const Sweep from[4] = {{f * W, -40, PI / 2, T, T}, {W + 40, f * H, PI, T, T}, {f * W, H + 40, -PI / 2, T, T}, {-40, f * H, 0, T, T}}; Sweep w = from[side]; w.a += tilt; soon.push_back(w);
    }
    sweep(soon, dt, [](Sweep& w) { volley::fire(w.x, w.y, std::cos(w.a) * 620, std::sin(w.a) * 620, {.hue = Hue::orange, .r = 15, .shape = Core, .life = 6}); sfx("boom"); });
  }
  void drawUnder(GpuCanvas& c) override { for (auto& w : soon) warn::line(c, w.x, w.y, w.x + std::cos(w.a) * 2800, w.y + std::sin(w.a) * 2800, PAL[Hue::orange], 0.25 + 0.5 * (1 - w.t / w.most), 3, {14, 10}); }
};
struct Eclipse : Weather { // dark everywhere but around the cats. It hides enemies, never bullets
  void drawMid(GpuCanvas& c) override {
    if (player.dead) return; double a = 0.88 * clamp(least(t, length - t) / 1.2, 0, 1), x = cam.nearX(player.x), y = cam.nearY(player.y), r = 330; Rgb dark{4, 3, 10}; View v = cam.rect(200); c.fillStyle = c.radial(x, y, r * 0.55, x, y, r, {{0, ink(dark, 0)}, {1, ink(dark, a)}}); c.fillRect(v.x0, v.y0, v.x1 - v.x0, v.y1 - v.y0);
  }
};
struct StrayHole : Weather { void start() override { holes::spawn({.life = 28, .tag = "event"}); } };
struct GravityFlip : Weather {
  bool mine = false; void start() override { if (!laws::on(LawId::gravity)) { laws::start(LawId::gravity); laws::floorTurnsIn(6); mine = true; } }
  void stop() override { auto& L = director.def.laws; if (mine && std::find(L.begin(), L.end(), "gravity") == L.end()) laws::stop(LawId::gravity); } // a wave that has begun since may have this law itself
};
struct Flare : Weather { // a wall of plasma with a gap in it
  double dir = 1, gapY = 0, gap = 270, x = 0, wait = 1;
  void start() override { dir = chance(0.5) ? 1 : -1; gapY = rnd(0.25, 0.75) * H; gap = 270 * game.D.gap; x = dir > 0 ? -200 : W + 200; wait = game.tele() * 2; }
  bool burns(double px, double py) const { return std::abs(px - x) < 70 && std::abs(py - gapY) > gap / 2; }
  void update(double dt) override {
    gapY = clamp(gapY + std::sin(t * 0.9) * 60 * dt, 200, H - 200); if ((wait -= dt) > 0) return; x += dir * (W + 400) / (length - 2.2) * dt;
    for (int i = bullets.n; i-- > 0;) if (burns(bullets[i].x, bullets[i].y)) bullets.kill(i);
    vector<int> hit; for (int i = 0; i < player.n(); i++) { auto& b = player.cats[size_t(i)]; if (b.grace <= 0 && burns(b.x, b.y)) hit.push_back(i); } if (!player.dead) player.hit(hit, "solar flare");
    for (Enemy* e : vector<Enemy*>(game.enemies.list())) if (!e->dead && !e->boss && burns(e->x, e->y)) game.damage(*e, 30 * dt, e->x, e->y);
  }
  void drawUnder(GpuCanvas& c) override {
    bool soon = wait > 0; double px = soon ? (dir > 0 ? 40 : W - 40) : x, top = gapY - gap / 2, low = gapY + gap / 2;
    pen::glowing(c, [&] { for (auto [y0, y1] : {std::pair{-50.0, top}, std::pair{low, H + 50}}) { if (soon) { c.fillStyle = ink(Rgb{255, 186, 72}, 0.12 + 0.12 * std::sin(game.now * 14)); c.fillRect(px - 70, y0, 140, y1 - y0); } else { c.fillStyle = c.linear(px - 90, 0, px + 90, 0, {{0, ink(Rgb{255, 120, 40}, 0)}, {0.5, ink(Rgb{255, 230, 160}, 0.85)}, {1, ink(Rgb{255, 120, 40}, 0)}}); c.fillRect(px - 90, y0, 180, y1 - y0); } } });
    for (double y : {top, low}) pen::line(c, px - 80, y, px + 80, y, ink(PAL[Hue::cyan], 0.8), 2); if (soon) countdown(c, str("FLARE IN %.1f", wait), px, top - 18, 0xffba48);
  }
};
struct Supernova : Weather { // a star swells, then throws off two shells with gaps in them
  double x = 0, y = 0, fuse = 3, whole = 3; bool gone = false;
  void start() override { Vec p = game.farPoint(420, 260); x = p.x; y = p.y; fuse = whole = game.tele() * 3; }
  void update(double dt) override {
    if (gone || (fuse -= dt) > 0) return; gone = true; const int n = 64; int gaps[3] = {rndi(0, n - 1), rndi(0, n - 1), rndi(0, n - 1)}, wide = int(std::round(2 * game.D.gap)); double from = rnd(TAU);
    for (int k = 0; k < n; k++) { bool open = false; for (int g : gaps) { int d = std::abs(k - g); open |= std::min(d, n - d) <= wide; } if (open) continue; double a = from + double(k) / n * TAU; for (double v : {230.0, 300.0}) volley::fire(x, y, std::cos(a) * v, std::sin(a) * v, {.hue = Hue::gold, .r = 8, .life = 9}); }
    fx::ring(x, y, 20, 900, 1.2, Hue::gold, 10); fx::burst(x, y, 80, 700, {Hue::gold, Hue::white, Hue::orange}, {.life = 1.2, .size = 6}); grid::impulse(x, y, 2000, 900); cam.shake(0.8); game.post.flashOf(1, 0.9, 0.6, 0.6); sfx("bossDeath"); rumble(0.9, 500);
    for (Enemy* e : vector<Enemy*>(game.enemies.list())) if (!e->dead && world::dist2(e->x, e->y, x, y) < 320 * 320) game.damage(*e, 40, e->x, e->y);
  }
  void drawUnder(GpuCanvas& c) override {
    if (gone) return; double f = 1 - fuse / whole, px = cam.nearX(x), py = cam.nearY(y), r = 14 + 26 * f + std::sin(game.now * (10 + 30 * f)) * 4 * f; halo(c, Hue::gold, px, py, r * 5, 0.5 + 0.5 * f); pen::spot(c, px, py, r, hex(0xfff6d8)); warn::ring(c, px, py, 60 + 300 * (1 - f), PAL[Hue::gold], 0.3 + 0.5 * f); countdown(c, str("%.1f", fuse), px, py - r - 14, 0xffcf4a);
  }
  void post(Looks& p) override { if (!gone) { Vec s = cam.toScene(cam.nearX(x), cam.nearY(y)); p.lenses.push_back({s.x, s.y, 20 * cam.zoom, 0}); } }
};
struct Rays : Weather { // aimed close to one of your cats; sometimes two cross there
  vector<Sweep> soon, live; double next = 0.5; static constexpr double LONG = 5200;
  void update(double dt) override {
    if (t < length - 1 && (next -= dt) <= 0) {
      next = rnd(0.35, 0.7) / std::sqrt(game.fireRate); double a = rnd(PI), x = player.x, y = player.y, T = game.tele() * 0.8; if (!player.dead && player.n()) { auto& b = looks().pick(player.cats); x = b.x; y = b.y; } x += rnd(-90, 90); y += rnd(-90, 90); auto add = [&](double a) { soon.push_back({x - std::cos(a) * LONG / 2, y - std::sin(a) * LONG / 2, a, T, T}); }; add(a); if (chance(0.35)) add(a + rnd(0.5, 1.1));
    }
    sweep(soon, dt, [&](Sweep w) { w.t = 0.3; live.push_back(w); sfx("zap"); }); for (auto& z : live) game.beam(z.x, z.y, z.a, LONG, 10, "cosmic ray"); sweep(live, dt, [](Sweep&) {});
  }
  void drawUnder(GpuCanvas& c) override { for (auto& w : soon) warn::line(c, w.x, w.y, w.x + std::cos(w.a) * LONG, w.y + std::sin(w.a) * LONG, PAL[Hue::ice], 0.2 + 0.5 * (1 - w.t / w.most), 1.5, {6, 8}); for (auto& z : live) warn::beam(c, z.x, z.y, z.a, LONG, 10, PAL[Hue::ice], warn::Live, game.now); }
};
template <class T> std::unique_ptr<Weather> born() { return std::make_unique<T>(); }
const std::unordered_map<string, std::unique_ptr<Weather> (*)()> MAKE = {{"meteors", born<Meteors>}, {"eclipse", born<Eclipse>}, {"hole", born<StrayHole>}, {"gflip", born<GravityFlip>}, {"flare", born<Flare>}, {"supernova", born<Supernova>}, {"rays", born<Rays>}};
Json words, glyphs;
}

namespace weather {
vector<std::unique_ptr<Weather>> list; double next = 14;
void load() { Json f = files::json("laws.json"); words = f["weather"]; glyphs = f["weatherGlyphs"]; }
const vector<string>& ids() { return words.keys(); }
string nameOf(const string& id) { return std::as_const(words)[id]["name"].text(); }
string glyphOf(const string& id) { return std::as_const(glyphs)[id].text(); }
void clear() { for (auto& w : list) w->stop(); list.clear(); next = 14; }
void start(const string& id) {
  auto it = MAKE.find(id); if (it == MAKE.end()) return; auto w = it->second(); const Json& j = std::as_const(words)[id]; w->id = id; w->name = j["name"].text(); w->line = j["line"].text(); w->length = j["dur"].num(10); w->start();
  banner(upper(w->name), w->line, 2.2); sfx("event"); sound::say(w->name + ".", 1); saw("event:" + id); game.stats.eventsBy[id]++; if (++game.stats.events >= 10) feat("weather"); list.push_back(std::move(w));
}
static int most() { auto& d = director.def; if (!director.has) return 1; if (game.variant == Variant::Rush) return 1 + d.cycle; if (game.variant == Variant::Programme) return d.weather ? 2 : 1; return std::min(3, 1 + d.n / 10); } // at the same time
void update(double dt) {
  for (size_t i = list.size(); i-- > 0;) { auto& w = *list[i]; w.t += dt; w.update(dt); if (w.t < w.length) continue; w.stop(); if (!player.dead && game.mode == Mode::Arcade) counted("event:" + w.id); list.erase(list.begin() + long(i)); }
  auto& d = director.def; Variant v = game.variant; if (game.mode != Mode::Arcade || v == Variant::Campaign || !hardEnough() || !game.playing() || (director.phase != Director::Fight && director.phase != Director::BossFight) || (v == Variant::Endless && d.n < 3)) return;
  if ((next -= dt) > 0 || int(list.size()) >= most()) return; Rng& r = seeded::g("weather");
  vector<string> can; for (auto& id : ids()) if (std::none_of(list.begin(), list.end(), [&](auto& w) { return w->id == id; }) && !(id == "gflip" && laws::on(LawId::gravity)) && !(id == "eclipse" && game.boss)) can.push_back(id);
  next = v == Variant::Rush ? rnd(18, 26) : v == Variant::Programme ? (d.weather ? rnd(7, 10) : rnd(22, 32)) : ::most(11, 28 - d.n * 0.4) * r.range(0.85, 1.2); if (!can.empty()) start(r.pick(can));
}
void drawUnder(GpuCanvas& c) { for (auto& w : list) w->drawUnder(c); }
void drawMid(GpuCanvas& c) { for (auto& w : list) w->drawMid(c); }
void post(Looks& p) { for (auto& w : list) w->post(p); }
}

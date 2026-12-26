#include "space/particles.h"
#include "core/rng.h"
#include "game/camera.h"
#include "game/game.h"
#include "look/sprites.h"
#include "meta/settings.h"
#include "space/grid.h"

int Hues::any() const { return n < 2 ? list[0] : list[size_t(looks().index(size_t(n)))]; }

namespace fx {
Pool<Particle, 6000> particles; double amount = 1, gx = 0, gy = 0;
namespace {
struct Ring { double x, y, r0, r1, t, life, width; int hue; };
struct Word { double x, y, vx, vy, t; string text; int hue; Words o; bool counts; double width; };
struct Shard { double x, y, vx, vy, a, va, len, life, t; int hue; };
struct Track { double x, y, vx, vy, w, t, life, wait; int hue; int n; std::array<Vec, 40> at; };
vector<Ring> rings; vector<Word> words; vector<Shard> shards; vector<Track> tracks;
template <class T, class F> void age(vector<T>& list, double dt, F each) { size_t k = 0; for (size_t i = 0; i < list.size(); i++) { T& o = list[i]; if ((o.t += dt) >= o.life) continue; each(o); if (k != i) list[k] = std::move(o); k++; } list.resize(k); }
template <class T> void cap(vector<T>& v, size_t most) { if (v.size() > most) v.erase(v.begin(), v.begin() + long(v.size() - most)); }
}

void clear() { particles.clear(); rings.clear(); words.clear(); shards.clear(); tracks.clear(); }

void spawn(double x, double y, double vx, double vy, double life, double size, int hue, int shape, double drag, double grav) {
  if (particles.full()) particles.kill(int(rnd() * particles.max)); // no room: an old one makes way
  *particles.add() = {float(x), float(y), float(vx), float(vy), float(life), float(life), float(size), float(drag), float(grav), u8(shape), u8(hue)};
}
void burst(double x, double y, double count, double speed, Hues hues, Burst o) {
  int n = std::max(1, int(std::lround(count * amount)));
  for (int i = 0; i < n; i++) {
    double a = o.angle + (rnd() - 0.5) * o.spread, s = speed * (0.25 + rnd() * 0.9), jx = o.jitter ? (rnd() - 0.5) * o.jitter : 0, jy = o.jitter ? (rnd() - 0.5) * o.jitter : 0;
    spawn(x + jx, y + jy, std::cos(a) * s + o.vx, std::sin(a) * s + o.vy, o.life * (0.5 + rnd() * 0.7), o.size * (0.6 + rnd() * 0.8), hues.any(), o.shape, o.drag, o.grav);
  }
}
void sparks(double x, double y, double count, double speed, int hue, double angle, double spread, double life) { burst(x, y, count, speed, hue, {.life = life, .size = 2.2, .shape = Spark, .drag = 3.5, .angle = angle, .spread = spread}); }
void ring(double x, double y, double r0, double r1, double life, int hue, double width) { rings.push_back({x, y, r0, r1, 0, life, width, hue}); cap(rings, 80); }
void shatter(double x, double y, int hue, int count, double size, double speed) {
  for (int i = 0; i < count; i++) { double a = rnd(TAU), s = speed * (0.3 + rnd()); shards.push_back({x, y, std::cos(a) * s, std::sin(a) * s, rnd(TAU), (rnd() - 0.5) * 18, size * (0.4 + rnd() * 0.8), 0.6 + rnd() * 0.6, 0, hue}); }
  cap(shards, 400);
}
void track(double x, double y, double count, Hues hues, double speed) {
  int n = std::max(1, int(std::lround(count * amount)));
  for (int i = 0; i < n; i++) { double a = rnd(TAU), s = speed * (0.45 + rnd() * 0.8); Track t{x, y, std::cos(a) * s, std::sin(a) * s, (chance(0.5) ? -1 : 1) * rnd(1.2, 3.6), 0, rnd(0.8, 1.5), 0, hues.any(), 1, {}}; t.at[0] = {x, y}; tracks.push_back(t); }
  cap(tracks, 180);
}
void text(double x, double y, string s, int hue, Words o) {
  if (game.mode == Mode::Attract) return; // the demo behind the title stays wordless
  // words (not scores or symbols) are rationed: two on screen at most, or none, unless the player wants them all
  int run = 0; bool counts = false; for (char ch : s) { run = std::isalpha(u8(ch)) ? run + 1 : 0; if (run >= 3) counts = true; }
  if (o.always || s.empty() || s[0] == '+' || std::isdigit(u8(s[0])) || game.mode == Mode::Tutorial) counts = false;
  if (counts && settings.ctext != "full") { if (settings.ctext == "off") return; int n = 0; for (const Word& w : words) n += w.counts; if (n >= 2) return; }
  words.push_back({x, y, o.vx, o.vy, 0, std::move(s), hue, o, counts, -1}); cap(words, 60);
}

void update(double dt) {
  for (int i = 0; i < particles.n;) {
    Particle& p = particles[i]; if ((p.life -= float(dt)) <= 0) { particles.kill(i); continue; }
    float d = float(std::exp(-p.drag * dt)); p.vx = p.vx * d + float(gx * dt); p.vy = p.vy * d + float((p.grav + gy) * dt); p.x += p.vx * float(dt); p.y += p.vy * float(dt); i++;
  }
  // rings, words, shards and tracks carry their own life, so one loop ages them all
  age(rings, dt, [](Ring&) {});
  { size_t k = 0; for (size_t i = 0; i < words.size(); i++) { Word& w = words[i]; if ((w.t += dt) >= w.o.life) continue; double d = std::exp(-w.o.drag * dt); w.vx *= d; w.vy *= d; w.x += w.vx * dt; w.y += w.vy * dt; if (k != i) words[k] = std::move(w); k++; } words.erase(words.begin() + long(k), words.end()); }
  double dd = std::exp(-2.2 * dt), de = std::exp(-1.1 * dt);
  age(shards, dt, [&](Shard& b) { b.vx *= dd; b.vy *= dd; b.x += b.vx * dt; b.y += b.vy * dt; b.a += b.va * dt; });
  age(tracks, dt, [&](Track& q) {
    double c = std::cos(q.w * dt), s = std::sin(q.w * dt), vx = q.vx; q.vx = (vx * c - q.vy * s) * de; q.vy = (vx * s + q.vy * c) * de; q.w *= 1 + 1.5 * dt; q.x += q.vx * dt; q.y += q.vy * dt;
    if ((q.wait += dt) >= 1.0 / 60) { q.wait = 0; if (q.n == 40) { std::copy(q.at.begin() + 1, q.at.end(), q.at.begin()); q.n--; } q.at[size_t(q.n++)] = {q.x, q.y}; }
  });
}

void draw(GpuCanvas& c, const View& v, bool chunky) {
  bool wrap = world::wrap;
  static const Sprite* glows[Hue::COUNT]; static const Sprite* softs[Hue::COUNT]; for (int h = 0; h < Hue::COUNT; h++) glows[h] = softs[h] = nullptr;
  for (int i = 0; i < particles.n; i++) {
    const Particle& p = particles[i]; double x = p.x, y = p.y; if (wrap) { x = cam.nearX(x); y = cam.nearY(y); } if (x < v.x0 || x > v.x1 || y < v.y0 || y > v.y1) continue;
    double f = p.life / p.whole;
    if (p.shape == Spark) { double k = 0.035 * (chunky ? 0.5 : 1), a = f > 0.66 ? 1 : f > 0.33 ? 0.7 : 0.35, l = len(p.vx, p.vy) * k; if (l < 0.5) continue; Vec pts[2] = {{x, y}, {x - p.vx * k, y - p.vy * k}}; c.wire(pts, 2, 2.2, addLight(PAL[p.hue], a)); continue; }
    if (chunky || p.shape == Square) { double s = p.size * (0.4 + 0.6 * f) * 1.3; u32 col = addLight(PAL[p.hue], least(1, f * 1.4)); Mat& m = c.m; c.quad(m(x - s, y - s), m(x + s, y - s), m(x + s, y + s), m(x - s, y + s), col, col, col, col); continue; }
    bool puff = p.shape == Puff; const Sprite*& s = puff ? softs[p.hue] : glows[p.hue]; if (!s) s = puff ? &sprites::soft(p.hue) : &sprites::glow(p.hue);
    double r = puff ? p.size * (1.6 - f * 0.6) * 2.4 : p.size * (0.35 + 0.65 * f) * 2.2; u8 a = u8(255 * (puff ? f * 0.5 : least(1, f * 1.5)));
    c.sprite(*s, x, y, r * 2, r * 2, u32(a) * 0x010101u); // alpha 0: only adds light
  }
  c.save(); c.blend = Blend::Light;
  for (const Track& q : tracks) {
    if (q.n < 2) continue; double ox = wrap ? cam.nearX(q.x) - q.x : 0, oy = wrap ? cam.nearY(q.y) - q.y : 0; Vec pts[40]; for (int k = 0; k < q.n; k++) pts[k] = {q.at[size_t(k)].x + ox, q.at[size_t(k)].y + oy};
    c.wire(pts, q.n, 1.6, addLight(PAL[q.hue], 0.75 * (1 - q.t / q.life)));
  }
  for (const Ring& r : rings) { double f = r.t / r.life; c.alpha = (1 - f) * (1 - f); c.strokeStyle = PAL[r.hue]; c.lineWidth = r.width * (1 - f * 0.6); c.ring(cam.nearX(r.x), cam.nearY(r.y), most(0.1, mix(r.r0, r.r1, easeOut(f)))); }
  for (const Shard& b : shards) { double cs = std::cos(b.a) * b.len * 0.5, sn = std::sin(b.a) * b.len * 0.5, x = cam.nearX(b.x), y = cam.nearY(b.y); Vec pts[2] = {{x - cs, y - sn}, {x + cs, y + sn}}; c.wire(pts, 2, 2.4, addLight(PAL[b.hue], 1 - b.t / b.life)); }
  c.restore();
}

void drawWords(GpuCanvas& c) {
  if (words.empty()) return;
  double k = most(0.75, cam.zoom / screen.rs); c.save(); c.align = Align::Center; c.base = Base::Middle;
  for (Word& w : words) {
    double f = w.t / w.o.life, s = (w.o.pop && f < 0.15 ? easeOutBack(f / 0.15) : 1) * k; Vec p = cam.toPoint(cam.nearX(w.x), cam.nearY(w.y)); if (p.x < -200 || p.y < -100 || p.x > screen.w + 200 || p.y > screen.h + 100) continue;
    c.save(); c.translate(p.x, p.y); c.scale(s); c.alpha = f > 0.7 ? 1 - (f - 0.7) / 0.3 : 1; c.font = {w.o.serif ? Type::TextItalic : Type::HudBold, w.o.size};
    Vec d = c.inward(c.measureText(w.text), 0, 0); c.fillStyle = ink(BLACK, 0.55); c.fillText(w.text, d.x + 1.5, d.y + 2); c.fillStyle = PAL[w.hue]; c.fillText(w.text, d.x, d.y); c.restore();
  }
  c.restore();
}
}

namespace warn {
void line(Canvas& c, double x0, double y0, double x1, double y1, Rgb rgb, double a, double w, std::initializer_list<double> dash) { c.setLineDash(dash); c.strokeStyle = ink(rgb, a); c.lineWidth = w; c.seg(x0, y0, x1, y1); c.setLineDash({}); }
void ring(Canvas& c, double x, double y, double r, Rgb rgb, double a, std::initializer_list<double> dash, double w) { c.setLineDash(dash); c.strokeStyle = ink(rgb, a); c.lineWidth = w; c.ring(x, y, most(0.1, r)); c.setLineDash({}); }
void beam(Canvas& c, double x, double y, double angle, double length, double half, Rgb rgb, int state, double t) {
  double ex = x + std::cos(angle) * length, ey = y + std::sin(angle) * length; Blend was = c.blend; c.blend = Blend::Light;
  if (state == Soon) line(c, x, y, ex, ey, rgb, 0.35 + 0.2 * std::sin(t * 30));
  else if (state == Live) {
    Cap cap = c.cap; c.cap = Cap::Round;
    c.strokeStyle = ink(rgb, 0.85); c.lineWidth = half * 2 + std::sin(t * 50) * 2; c.seg(x, y, ex, ey);
    c.strokeStyle = ink(WHITE, 0.92); c.lineWidth = most(2, half * 0.6); c.seg(x, y, ex, ey); c.cap = cap;
  }
  c.blend = was;
}
}

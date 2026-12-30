#include "space/gravity.h"

namespace gravity {
namespace {
constexpr double TICK = 1.0 / 60; constexpr int LONG = 180; // the past is kept for three seconds: light needs 2.2 from corner to corner
constexpr double LATE = 0.5;                               // a thing that flies straight on is felt where it is by now, not where the news left it. Only that far ahead
struct Source { int id; Body now, past[LONG]; int head = 0, known = 0; bool here = true; double gone = 0, widest = 0; }; // widest: the largest rs it ever had
vector<Source> sources; double tick = 0;
// What is known of the source at a distance where light needs `late` seconds: its latest state that anyone there can have heard of. Null if there is nothing yet, or nothing any more
const Body* heard(const Source& s, double late) {
  const Body* b = &s.now; if (late > tick) { int k = int((late - tick) / TICK) + 1; if (k > s.known) return nullptr; b = &s.past[(s.head - k + LONG) % LONG]; }
  return b->rs > 0 ? b : nullptr;
}
double part(double rs, double r) { double k = std::sqrt(most(0.1, 1 - rs / r)); return (1 - k) / (1 + k); } // a hole's share s = m/2ρ
double pace(double S) { S = least(S, 0.6); return (1 - S) / (1 + S); }        // of a clock, where the shares of all holes make S. With one hole it is √(1 - rs/r)
// f(body, ux, uy, r) for every source: from the body to the point, as a direction and a distance. far: beyond that many rs it doesn't matter.
template <class Fn> void each(double x, double y, double far, Fn f) {
    for (auto& s : sources) {
    double dx = world::dx(x - s.now.x), dy = world::dy(y - s.now.y), d2 = dx * dx + dy * dy; if (d2 > sq(far * s.widest + 600)) continue; double late = std::sqrt(d2) / C; const Body* b = heard(s, late); if (!b) continue;
    double on = least(late, LATE), r2; dx = world::dx(x - b->x - b->vx * on); dy = world::dy(y - b->y - b->vy * on); r2 = dx * dx + dy * dy; if (r2 > sq(far * b->rs)) continue;
    double r = std::sqrt(r2); if (r < 1e-6) { dx = 1; dy = 0; r = 1; } double R = r; r = most(r, b->r); f(*b, dx / R, dy / R, r);
  }
}
constexpr double ALL = 1e9, NOTICED = 40;                  // for bullets, of which there are thousands: beyond that a hole turns light by less than three degrees
struct Swing { double a, b; };                             // strength x cosine and x sine of the phase
struct Wave { int id; double x, y, t = 0; vector<Swing> past; double quiet = 0; }; vector<Wave> waves; int last = 0;
constexpr double BEAT = 1.0 / 120, NEAR = 70, FROM = 300;  // NEAR: inside of that it isn't a wave yet. FROM: where it is as strong as `strong` says
// how far the waves have moved a point, and how fast it moves (v)
Vec rippled(double x, double y, Vec& v) {
  Vec o; for (auto& w : waves) {
    double dx = world::dx(x - w.x), dy = world::dy(y - w.y), r2 = dx * dx + dy * dy, r = std::sqrt(r2), t = (w.t - r / WAVE) / BEAT; if (t < 0 || r < 1) continue; size_t i = size_t(t); if (i + 1 >= w.past.size()) continue;
    const Swing &p = w.past[i], &q = w.past[i + 1]; double k = t - double(i), s2 = 2 * dx * dy / r2, c2 = (dx * dx - dy * dy) / r2, size = FROM / (r + NEAR) * r2 / (r2 + NEAR * NEAR) / r; // sin 2a and cos 2a of the direction a
    double now = s2 * p.a - c2 * p.b, next = s2 * q.a - c2 * q.b, far = size * mix(now, next, k), fast = size * (next - now) / BEAT; o.x -= dy * far; o.y += dx * far; v.x -= dy * fast; v.y += dx * fast; // far = strength x sin(2a - phase)
  }
  return o;
}
}
double factor(double rs, double r) { return 1 / std::sqrt(most(0.1, 1 - rs / r)); }
double spun(double rs, double turns) { return turns * rs * rs * C / 2; } // J = a GM²/c, and GM = rs c²/2

void clear() { sources.clear(); waves.clear(); tick = 0; }
void begin() { for (auto& s : sources) s.here = false; }
void tell(int id, const Body& now) { for (auto& s : sources) if (s.id == id) { s.now = now; s.widest = most(s.widest, now.rs); s.here = true; return; } sources.push_back({}); auto& s = sources.back(); s.id = id; s.now = now; s.widest = now.rs; }
void end(double dt) {
  { static vector<double> m; m.assign(sources.size(), 1); // close to each other they weigh less. Each one's share depends on the others', so the answer is put in again a few times
    if (sources.size() > 1) for (int n = 0; n < 4; n++) for (size_t i = 0; i < m.size(); i++) { auto& a = sources[i]; double sum = 1; for (size_t j = 0; j < m.size(); j++) if (auto& b = sources[j]; j != i && a.here && b.here) sum += m[j] * b.now.rs / (4 * most(a.now.rs, world::dist(a.now.x, a.now.y, b.now.x, b.now.y))); m[i] = 1 / sum; }
    for (size_t i = 0; i < m.size(); i++) if (sources[i].here) { sources[i].now.rs *= m[i]; sources[i].now.walk *= m[i]; } }
  tick += dt; bool write = tick >= TICK; if (write) tick = std::fmod(tick, TICK);
  for (auto& s : sources) { if (!s.here) { s.now.rs = 0; s.gone += dt; } if (write) { s.past[s.head] = s.now; s.head = (s.head + 1) % LONG; s.known = std::min(s.known + 1, LONG); } }
  std::erase_if(sources, [](auto& s) { return s.gone > LONG * TICK; });
  for (auto& w : waves) { w.t += dt; w.quiet += dt; }
  std::erase_if(waves, [](auto& w) { return w.quiet > len(W, H) / WAVE; });
}
void mirror() { auto flip = [](Body& b) { b.x = W - b.x; b.vx = -b.vx; b.drag = -b.drag; }; for (auto& s : sources) { flip(s.now); for (auto& b : s.past) flip(b); } for (auto& w : waves) { w.x = W - w.x; for (auto& s : w.past) s.b = -s.b; } }
bool any() { return !sources.empty() || !waves.empty(); }

Vec walker(double x, double y, double heavy, double times) { Vec o; double S = 0; each(x, y, ALL, [&](const Body& b, double ux, double uy, double r) { S += part(b.rs, r); double a = b.walk / (r * r) * (b.M > heavy ? times : 1); o.x -= ux * a; o.y -= uy * a; }); return o * (1 / pace(S)); }
double fly(double x, double y, float& vx, float& vy, double weight, double dt) {
  double pace = 1, ax = 0, ay = 0;
  each(x, y, NOTICED, [&](const Body& b, double ux, double uy, double r) {
    double f = most(0.1, 1 - b.rs / r), in = ux * vx + uy * vy, across = ux * vy - uy * vx, k = across * across / (C * C), v2 = double(vx) * vx + double(vy) * vy;
    double a = weight * b.rs * C * C / 2 / (r * r) * (1 + 3 * k); ax -= ux * a; ay -= uy * a;
    pace *= f * std::sqrt((1 + v2 / (C * C)) / (f * (1 + k) + in * in / (C * C))); // dτ/dt. Far away it is 1: speeds are meant as seen from there
  });
  vx += float(ax * dt * pace); vy += float(ay * dt * pace); return pace;
}
namespace {
struct Ray { double x, y, vx, vy, v, dt, pace = 1, ax = 0, ay = 0;
  Ray(double x0, double y0, float a, float b, double t) : x(x0 + a * t / 2), y(y0 + b * t / 2), vx(a), vy(b), v(len(a, b)), dt(t) {} // looks half a step ahead, which makes the path much more exact
  void past(const Body& b, double ux, double uy, double r) {
    double f = most(0.1, 1 - b.rs / r), across = ux * vy - uy * vx, in2 = sq((ux * vx + uy * vy) / v), a = 1.5 * b.rs * across * across / (r * r); ax -= ux * a; ay -= uy * a;
    pace *= f / std::sqrt(in2 + (1 - in2) * f); // Shapiro's delay: light passes a heavy thing more slowly
  }
  double end(float& a, float& b) { double nx = vx + ax * dt * pace, ny = vy + ay * dt * pace, n = v / len(nx, ny); a = float(nx * n); b = float(ny * n); return pace; } // turned, and as fast as before
};
}
double shine(double x, double y, float& vx, float& vy, double dt) { if (!vx && !vy) return 1; Ray k(x, y, vx, vy, dt); each(k.x, k.y, NOTICED, [&](const Body& b, double ux, double uy, double r) { k.past(b, ux, uy, r); }); return k.end(vx, vy); }
double shine(const Body& b, double x, double y, float& vx, float& vy, double dt) { if (!vx && !vy) return 1; Ray k(x, y, vx, vy, dt); double dx = world::dx(k.x - b.x), dy = world::dy(k.y - b.y), r = len(dx, dy); if (r < 1e-6) return 1; k.past(b, dx / r, dy / r, most(r, b.r)); return k.end(vx, vy); }
double clock(double x, double y) { double S = 0; each(x, y, ALL, [&](const Body& b, double, double, double r) { S += part(b.rs, r); }); return pace(S); }
Vec dragged(double x, double y) {
  Vec o; each(x, y, 20, [&](const Body& b, double ux, double uy, double r) { double w = b.drag / (r * r); o.x -= uy * w; o.y += ux * w; });
  if (!waves.empty()) { Vec v; rippled(x, y, v); o.x += v.x; o.y += v.y; }
  return o;
}

int wave(double x, double y) { waves.push_back({++last, x, y, 0, {}, 0}); return last; }
void carry(int id, double x, double y) { for (auto& w : waves) if (w.id == id) { w.x = x; w.y = y; } }
void swing(int id, double phase, double strong) { for (auto& w : waves) if (w.id == id) { size_t n = size_t(w.t / BEAT) + 1; double k = strong * least(1, w.t * 4); /* it begins softly */ while (w.past.size() < n) w.past.push_back({k * std::cos(phase), k * std::sin(phase)}); w.quiet = 0; } }
bool waving() { return !waves.empty(); }
Vec ripple(double x, double y) { Vec v; return rippled(x, y, v); }
double height(double x, double y) { // strength x cos(2a - phase): highest where space is stretched most. LOUD: that strong is a crest of 1. Further out it fades with √r instead of r, or the arms would be gone too soon to see
  constexpr double LOUD = 10; double h = 0; for (auto& w : waves) {
    double dx = world::dx(x - w.x), dy = world::dy(y - w.y), r2 = dx * dx + dy * dy, r = std::sqrt(r2), t = (w.t - r / WAVE) / BEAT; if (t < 0 || r < 1) continue; size_t i = size_t(t); if (i + 1 >= w.past.size()) continue;
    const Swing &p = w.past[i], &q = w.past[i + 1]; double k = t - double(i), s2 = 2 * dx * dy / r2, c2 = (dx * dx - dy * dy) / r2; h += (c2 * mix(p.a, q.a, k) + s2 * mix(p.b, q.b, k)) / LOUD * std::sqrt(FROM / (r + NEAR)) * r2 / (r2 + 4 * NEAR * NEAR);
  }
  return std::tanh(h);
}
Ring ring(double rs, double turns) { double w = 2 * C / rs * (1.5251 - 1.1568 * std::pow(1 - turns, 0.1292)), q = 0.7 + 1.4187 * std::pow(1 - turns, -0.499); return {w, 2 * q / w}; }
}

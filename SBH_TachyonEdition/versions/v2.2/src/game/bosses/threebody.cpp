// The Three-Body Problem: three suns under real Newtonian gravity, with one health bar. They swing about chaotically, fly
// the famous figure eight, throw one of them across the arena, and line up. Their gravity bends every bullet, yours too.
#include "game/bosses/kit.h"

namespace {
constexpr double MIDDLE = H / 2 - 50, GM = 2e7;

// The figure eight of Chenciner and Montgomery: three equal masses chasing each other along one curve. There is no formula
// for it, so it is worked out once, in 1200 steps (Runge-Kutta: each step looks ahead four times).
struct Eight {
  static constexpr int N = 1200; std::array<Vec, N> path;
  using All = std::array<double, 12>;                            // x, y, vx, vy of each
  static All change(const All& s) {
    All d{}; for (size_t i = 0; i < 3; i++) { double ax = 0, ay = 0; for (size_t j = 0; j < 3; j++) if (i != j) { double dx = s[j * 4] - s[i * 4], dy = s[j * 4 + 1] - s[i * 4 + 1], r3 = std::pow(dx * dx + dy * dy, 1.5); ax += dx / r3; ay += dy / r3; } d[i * 4] = s[i * 4 + 2]; d[i * 4 + 1] = s[i * 4 + 3]; d[i * 4 + 2] = ax; d[i * 4 + 3] = ay; } return d;
  }
  Eight() {
    const double h = 6.32591398 / N; All s{0.97000436, -0.24308753, 0.466203685, 0.43236573, -0.97000436, 0.24308753, 0.466203685, 0.43236573, 0, 0, -0.93240737, -0.86473146};
    auto plus = [](const All& a, const All& k, double m) { All o; for (size_t i = 0; i < 12; i++) o[i] = a[i] + k[i] * m; return o; };
    for (auto& p : path) { p = {s[0], s[1]}; All k1 = change(s), k2 = change(plus(s, k1, h / 2)), k3 = change(plus(s, k2, h / 2)), k4 = change(plus(s, k3, h)); for (size_t i = 0; i < 12; i++) s[i] += h / 6 * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i]); }
  }
  Vec at(double turn) const { double p = (turn - std::floor(turn)) * N; size_t i = size_t(p) % N, j = (i + 1) % N; double f = p - std::floor(p); return {path[i].x + (path[j].x - path[i].x) * f, path[i].y + (path[j].y - path[i].y) * f}; }
};
const Eight& eight() { static const Eight e; return e; }

void drawSun(Canvas& c, double x, double y, int hue, double t, double k = 1) {
  halo(c, hue, x, y, 95 * k, 0.55);
  pen::glowing(c, [&] { c.strokeStyle = ink(PAL[hue], 0.5); c.lineWidth = 2 * k; c.beginPath(); for (int i = 0; i < 14; i++) { double a = i / 14.0 * TAU + t * 0.4, l = (52 + 10 * std::sin(t * 3 + i * 1.7)) * k; c.moveTo(x + std::cos(a) * 40 * k, y + std::sin(a) * 40 * k); c.lineTo(x + std::cos(a) * l, y + std::sin(a) * l); } c.stroke(); });
  c.fillStyle = c.radial(x - 10 * k, y - 10 * k, 4 * k, x, y, 40 * k, {{0, WHITE}, {0.45, PAL[hue]}, {1, scale(PAL[hue], 0.5)}}); c.dot(x, y, 40 * k);
}
template <class T> void drawTrail(Canvas& c, const T& trail, Rgb col, double a) { for (size_t k = 1; k < trail.size(); k++) { c.strokeStyle = ink(col, a * double(k) / double(trail.size())); c.seg(trail[k - 1].x, trail[k - 1].y, trail[k].x, trail[k].y); } }
void leave(vector<Vec>& trail, double x, double y, size_t n) { trail.push_back({x, y}); if (trail.size() > n) trail.erase(trail.begin()); }

class ThreeBody : public Fighter {
  struct Body { double x, y, vx, vy; }; struct Sun : Body { int hue; double fire, px, py, trailT = 0; vector<Vec> trail; }; Sun suns[3]; // px, py: where it was a step ago
  enum { Free, Figure, Line } mode = Free; double blend = 0, turn = 0, lineA = rnd(PI); int close1 = -1, close2 = -1;
  int slung = -1; double slingA = 0, slingT = 0, slingFire = 0;                   // the one that is thrown. slingT below 0: it takes aim
  struct { bool on = false; double x = 0, y = 0, vx = 0, vy = 0, trailT = 0; vector<Vec> trail; } comet;
  int out = -1, bounced = 0, beat = -1; double outA = 0, outT = 0;                // the one that is ejected

  static void cap(double& vx, double& vy, double top) { double v = len(vx, vy); if (v > top) { vx *= top / v; vy *= top / v; } }
  static void sideways(const Sun& s, double vx, double vy, double v, double life) { double l = len(vx, vy); if (!l) l = 1; for (int k : {-1, 1}) volley::fire(s.x, s.y, -vy / l * v * k, vx / l * v * k, {.hue = s.hue, .r = 6, .life = life}); }
  bool lined() const { return at > 1.1 * tele() && at < length - 0.4; }

  bool think(double dt) override {
    double k = speed(), G = GM * (phase >= 3 ? 1.2 : 1); auto want = doing("eight") ? Figure : doing("syzygy") ? Line : Free;
    if (want != mode) { // leaving a choreography: it carries its speed into free flight
      if (mode != Free) for (auto& s : suns) { s.vx = (s.x - s.px) / most(dt, 1e-3); s.vy = (s.y - s.py) / most(dt, 1e-3); cap(s.vx, s.vy, 320); } mode = want; blend = 0;
    }
    blend = least(1, blend + dt / 1.2); for (auto& s : suns) { s.px = s.x; s.py = s.y; }
    if (mode == Free) fly(bodies(suns), dt, G, k, slung >= 0 && slingT > 0 ? slung : -1, outT < 0 ? -1 : out);
    else if (mode == Figure) { turn += dt * k / 7.2; double f = blend < 1 ? damp(4, dt) : 1; for (int i = 0; i < 3; i++) { Vec p = eight().at(turn + i / 3.0); suns[i].x += (W / 2 + p.x * 430 - suns[i].x) * f; suns[i].y += (MIDDLE + p.y * 430 - suns[i].y) * f; } }
    else { lineA += dt * 0.33 * k; double f = damp(3, dt); for (int i = 0; i < 3; i++) { double off = (i - 1) * 380; suns[i].x += (W / 2 + std::cos(lineA) * off - suns[i].x) * f; suns[i].y += (MIDDLE + std::sin(lineA) * off - suns[i].y) * f; } }
    b.x = (suns[0].x + suns[1].x + suns[2].x) / 3; b.y = (suns[0].y + suns[1].y + suns[2].y) / 3;
    bool was = close1 >= 0; close1 = close2 = -1; for (int i = 0; i < 3; i++) for (int j = i + 1; j < 3; j++) if (len(suns[i].x - suns[j].x, suns[i].y - suns[j].y) < 260) { close1 = i; close2 = j; } if (close1 >= 0 && !was) sfx("window"); // two suns close together tear at each other
    for (auto& s : suns) { if (mass::shows(mass::Dense)) grid::attract(s.x, s.y, 6000, 300, dt); if ((s.trailT -= dt) <= 0) { s.trailT = 0.05; leave(s.trail, s.x, s.y, 40); } } return true;
  }
  using Three = std::array<Body*, 3>; template <class T> static Three bodies(T* s) { return {&s[0], &s[1], &s[2]}; }
  // one step of free flight. thrown: moved by its attack instead; loose: may go as fast as it likes
  static void fly(const Three& all, double dt, double G, double k, int thrown, int loose) {
    for (int i = 0; i < 3; i++) {
      Body& s = *all[size_t(i)]; if (i == thrown) continue; double ax = -0.35 * (s.x - W / 2), ay = -0.35 * (s.y - (MIDDLE + 50)); // a gentle pull to the middle, or they would leave
      for (Body* o : all) if (o != &s) { double dx = o->x - s.x, dy = o->y - s.y, r2 = dx * dx + dy * dy + 3600, g = G / (r2 * std::sqrt(r2)); ax += dx * g; ay += dy * g; } s.vx += ax * dt; s.vy += ay * dt; if (i != loose) cap(s.vx, s.vy, 520 * k);
    }
    for (int i = 0; i < 3; i++) { Body& s = *all[size_t(i)]; if (i == thrown) continue; s.x += s.vx * dt; s.y += s.vy * dt; if (world::contain(s, 90, true)) { s.vx *= 0.9; s.vy *= 0.9; } }
  }
  // Where they will be in the next moment: the same steps, taken ahead of time. A sun that takes aim is left out, its warning shows more
  static constexpr int STEPS = 54;                                                // of 1/60 s
  std::array<vector<Vec>, 3> ahead() {
    std::array<vector<Vec>, 3> way; Body s[3] = {suns[0], suns[1], suns[2]}; const double h = 1 / 60.0, k = speed(), G = GM * (phase >= 3 ? 1.2 : 1); double tu = turn, la = lineA, bl = blend, st = slingT, ot = outT; bool over = false;
    for (int n = 0; n < STEPS; n++) {
      if (slung >= 0 && st < 0) { double q = std::exp(-12.6 * h); s[slung].vx *= q; s[slung].vy *= q; } if (out >= 0 && ot < 0) { double q = std::exp(-12.6 * h); s[out].vx *= q; s[out].vy *= q; }
      if (mode == Free) fly(bodies(s), h, G, k, slung >= 0 && st > 0 ? slung : -1, ot < 0 ? -1 : out);
      else if (mode == Figure) { tu += h * k / 7.2; bl += h / 1.2; double f = bl < 1 ? damp(4, h) : 1; for (int i = 0; i < 3; i++) { Vec p = eight().at(tu + i / 3.0); s[i].x += (W / 2 + p.x * 430 - s[i].x) * f; s[i].y += (MIDDLE + p.y * 430 - s[i].y) * f; } }
      else { la += h * 0.33 * k; double f = damp(3, h); for (int i = 0; i < 3; i++) { double off = (i - 1) * 380; s[i].x += (W / 2 + std::cos(la) * off - s[i].x) * f; s[i].y += (MIDDLE + std::sin(la) * off - s[i].y) * f; } }
      if (slung >= 0 && st > 0 && !over) { s[slung].x += s[slung].vx * h; s[slung].y += s[slung].vy * h; over = (st -= h) <= 0 || s[slung].x < 90 || s[slung].x > W - 90 || s[slung].y < 90 || s[slung].y > H - 90; } // it stops at the wall
      for (int i = 0; i < 3; i++) if (!(i == slung && (st < 0 || over)) && !(i == out && ot < 0)) way[size_t(i)].push_back({s[i].x, s[i].y});
    } return way;
  }
  void drawAhead(Canvas& c) {
    auto way = ahead(); c.lineWidth = 3.5; for (size_t i = 0; i < 3; i++) for (size_t k = 5; k < way[i].size(); k += 6) for (size_t j = k - 2; j <= k; j++) { // dashes: the faster it goes, the longer they are
      Vec p = way[i][j - 1], q = way[i][j]; if (len(q.x - p.x, q.y - p.y) > 200) continue; c.strokeStyle = ink(PAL[suns[i].hue], 0.95 * (1 - double(j) / STEPS)); c.seg(p.x, p.y, q.x, q.y);
    }
  }

 public:
  ThreeBody(Enemy& e) : Fighter(e, "threebody") {
    parts = Acc; glows = false; b.y = MIDDLE; const int hues[] = {Hue::gold, Hue::coral, Hue::ice};
    for (int k = 0; k < 3; k++) { double a = k * TAU / 3 - PI / 2, x = W / 2 + std::cos(a) * 300, y = MIDDLE + std::sin(a) * 300; suns[k] = {{x, y, -std::sin(a) * 220, std::cos(a) * 220}, hues[k], k * 0.5, x, y, 0, {}}; }
    move("orbit").tick = [this](double dt, double k) { for (auto& s : suns) if ((s.fire -= dt) <= 0) { s.fire = 1.25 / k; volley::ring(s.x, s.y, phase >= 3 ? 17 : 14, 160, {.hue = s.hue, .r = 6.5, .life = 8}, rnd(TAU)); sfx("bossShot"); } };

    auto& f = move("eight"); f.start = [this] { beat = -1; };
    f.fire = [this](double) { for (auto& s : suns) { double vx = s.x - s.px, vy = s.y - s.py, l = len(vx, vy), k = chance(0.5) ? 55 : -55; if (!l) l = 1; volley::fire(s.x, s.y, -vy / l * k, vx / l * k, {.hue = s.hue, .r = 6, .life = 6}); } };
    f.tick = [this](double, double) { if (int k = int(at / 1.1); k != beat) { beat = k; for (auto& s : suns) aimFrom(s.x, s.y, 260, {.hue = Hue::white, .r = 6.5, .shape = Long}); } };

    auto& g = move("sling"); g.end = [this] { slung = -1; }; // the sun farthest from the cat takes aim, and is thrown
    g.tick = [this](double dt, double k) {
      if (slung < 0) { slung = 0; auto far = [&](int i) { return len(suns[i].x - game.target.x, suns[i].y - game.target.y); }; for (int i : {1, 2}) if (far(i) > far(slung)) slung = i; slingA = toCat(suns[slung].x, suns[slung].y); slingT = -0.9 * tele(); sfx("charge"); }
      Sun& s = suns[slung];
      if (slingT < 0) {
        slingT += dt; double q = std::exp(-12.6 * dt); s.vx *= q; s.vy *= q; slingA += angDiff(slingA, toCat(s.x, s.y)) * damp(2, dt);
        if (slingT >= 0) { slingT = 1.2; s.vx = std::cos(slingA) * 950 * k; s.vy = std::sin(slingA) * 950 * k; cam.shake(0.3); sfx("tachyonDash"); }
      } else if (slingT > 0) {
        slingT -= dt; s.x += s.vx * dt; s.y += s.vy * dt; if ((slingFire -= dt) <= 0) { slingFire = 0.035; sideways(s, s.vx, s.vy, 95, 7); }
        if (s.x < 90 || s.x > W - 90 || s.y < 90 || s.y > H - 90) { slingT = 0; s.x = clamp(s.x, 90, W - 90); s.y = clamp(s.y, 90, H - 90); } if (slingT <= 0) { slingT = 0; s.vx *= 0.3; s.vy *= 0.3; }
      }
    };
    g.draw = [this](Canvas& c) { if (slung >= 0 && slingT < 0) path(c, suns[slung], slingA); };

    auto& z = move("syzygy");
    z.tick = [this](double, double) { if (lined()) for (double s : {0.0, PI}) game.beam(W / 2, MIDDLE, lineA + s, 1500, 11, name); };
    z.fire = [this](double) { for (auto& s : suns) volley::ring(s.x, s.y, 10, 130, {.hue = s.hue, .r = 6.5}, b.t); };
    z.draw = [this](Canvas& c) { for (double s : {0.0, PI}) warn::beam(c, W / 2, MIDDLE, lineA + s, 1500, 11, PAL[Hue::gold], lined() ? warn::Live : at < length - 0.4 ? warn::Soon : warn::Off, b.t); };

    auto& m = move("comet"); m.end = [this] { comet.on = false; }; // a fourth body falls in from outside
    m.start = [this] { double f = rnd(0.2, 0.8); Vec from[] = {{f * W, 30}, {W - 30, f * H}, {f * W, H - 30}, {30, f * H}}, p = looks().pick(from); double a = std::atan2(b.y - p.y, b.x - p.x) + rnd(-0.3, 0.3); comet = {true, p.x, p.y, std::cos(a) * 380, std::sin(a) * 380, 0, {}}; sfx("charge"); };
    m.tick = [this](double dt, double) {
      auto& o = comet; for (auto& s : suns) { double dx = s.x - o.x, dy = s.y - o.y, r2 = dx * dx + dy * dy + 4900, g = GM * 1.6 / (r2 * std::sqrt(r2)); o.vx += dx * g * dt; o.vy += dy * g * dt; }
      cap(o.vx, o.vy, 700); o.x += o.vx * dt; o.y += o.vy * dt; if (o.x < 20 || o.x > W - 20) o.vx *= -1; if (o.y < 20 || o.y > H - 20) o.vy *= -1; o.x = clamp(o.x, 20, W - 20); o.y = clamp(o.y, 20, H - 20);
      if ((o.trailT -= dt) <= 0) { o.trailT = 0.06; double l = len(o.vx, o.vy); if (!l) l = 1; for (int k : {-1, 1}) volley::fire(o.x, o.y, -o.vy / l * 60 * k, o.vx / l * 60 * k, {.hue = Hue::ice, .r = 5.5, .life = 5}); leave(o.trail, o.x, o.y, 30); }
      player.hit(player.near(o.x, o.y, 22), name);
    };
    m.draw = [this](Canvas& c) { if (!comet.on) return; c.lineWidth = 2; drawTrail(c, comet.trail, PAL[Hue::ice], 0.5); halo(c, Hue::ice, comet.x, comet.y, 60, 0.6); pen::spot(c, comet.x, comet.y, 13, hex(0xe8f6ff)); };

    auto& j = move("eject"); // chaos: one of them is thrown out of the system, and bounces off the walls
    j.start = [this] { out = rndi(0, 2); outA = std::atan2(suns[out].y - b.y, suns[out].x - b.x); outT = -0.8 * tele(); bounced = 0; sfx("charge"); }; j.end = [this] { out = -1; };
    j.tick = [this](double dt, double k) {
      Sun& s = suns[out]; if (outT < 0) { double q = std::exp(-12.6 * dt); s.vx *= q; s.vy *= q; if ((outT += dt) >= 0) { outT = 0; s.vx = std::cos(outA) * 1100 * k; s.vy = std::sin(outA) * 1100 * k; cam.shake(0.35); sfx("tachyonDash"); } return; }
      if (bounced >= 3 || (s.x >= 95 && s.x <= W - 95 && s.y >= 95 && s.y <= H - 95)) return; bounced++; volley::ring(s.x, s.y, kinds::gaps(18), 190, {.hue = s.hue, .r = 7}, rnd(TAU)); fx::ring(s.x, s.y, 10, 160, 0.4, s.hue, 4); cam.shake(0.2); sfx("thud");
    };
    j.draw = [this](Canvas& c) { if (out >= 0 && outT < 0) path(c, suns[out], outA); };
  }
  static void path(Canvas& c, const Sun& s, double a) { warn::line(c, s.x, s.y, s.x + std::cos(a) * 1600, s.y + std::sin(a) * 1600, PAL[s.hue], 0.6, 2, {10, 10}); }

  void acc(Enemy*, double x, double y, Kind k, Vec& o, double) override { // the suns bend every bullet, yours more gently
    if (k != Kind::Shot && k != Kind::Bullet) return; double G = k == Kind::Shot ? 1.4e6 : phase >= 2 ? 3.6e6 : 3e6;
    for (auto& s : suns) { double dx = s.x - x, dy = s.y - y, r2 = dx * dx + dy * dy + 4900; if (r2 < 490000) { double a = G / (r2 * std::sqrt(r2)); o.x += dx * a; o.y += dy * a; } }
  }
  bool anySun(double x, double y, double r) const { for (auto& s : suns) if (sq(x - s.x) + sq(y - s.y) < r * r) return true; return false; }
  double hit(double x, double y) override { return anySun(x, y, 44) ? 1 : 0; }
  bool touches(double x, double y, double r) override { return anySun(x, y, 36 + r); }
  vector<Vec> expects(double in) override { vector<Vec> v; if (in <= 0) { for (auto& s : suns) v.push_back({s.x, s.y}); return v; } for (auto& w : ahead()) { size_t k = size_t(in * 60) - 1; v.push_back(k < w.size() ? w[k] : Vec{-1, -1}); } return v; }
  const char* window() override { return close1 >= 0 ? "TIDAL STRESS" : nullptr; }
  Vec aimPoint(double x, double y) override { const Sun* best = suns; for (auto& s : suns) if (sq(s.x - x) + sq(s.y - y) < sq(best->x - x) + sq(best->y - y)) best = &s; return {best->x, best->y}; }
  void onDeath() override { for (auto& s : suns) { fx::burst(s.x, s.y, 50, 520, {s.hue, Hue::white}, {.life = 1, .size = 5}); fx::ring(s.x, s.y, 20, 360, 0.9, s.hue, 6); } lastWords("No closed-form solution exists.", Hue::gold); }

  void draw(Canvas& c) override {
    c.lineWidth = 3; c.cap = Cap::Round; for (auto& s : suns) drawTrail(c, s.trail, PAL[s.hue], 0.4); c.cap = Cap::Butt; drawAhead(c); drawMove(c);
    if (close1 >= 0) warn::line(c, suns[close1].x, suns[close1].y, suns[close2].x, suns[close2].y, WHITE, 0.8, 3, {4, 6}); for (auto& s : suns) drawSun(c, s.x, s.y, s.hue, b.t);
  }
  void icon(Canvas& c, double t) override { for (int k = 0; k < 3; k++) { Vec p = eight().at(t / 7 + k / 3.0); drawSun(c, p.x * 92, p.y * 92, suns[k].hue, t, 0.42); } }
};
}
std::shared_ptr<Boss> bosses::threebody(Enemy& e) { return std::make_shared<ThreeBody>(e); }

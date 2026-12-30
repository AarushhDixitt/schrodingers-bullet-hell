// The Three-Body Problem: three suns under real Newtonian gravity, with one health bar. They swing about chaotically, fly
// the famous figure eight, throw one of them across the arena, and line up. Their gravity bends every bullet, yours too.
#include "game/bosses/kit.h"
#include "game/bosses/suns.h"

using suns::MIDDLE, suns::Star, suns::Three;
namespace suns {
namespace {
constexpr double GM = 2.4e7;                                 // of each sun. They weigh the same, or there would be no figure-eight
constexpr double CORE = 40;                                  // a sun's radius. Inside of it the pull falls to nothing, as it does inside a real one, so two that meet pass through each other
constexpr double STEP = 1.0 / 480;
constexpr double EIGHT = 350, LINE = 560;                    // half the width of the figure-eight; from the middle sun to the outer ones in the line
constexpr double PASS = 1.15; constexpr int THROWN = 2;      // the slingshot, found by trying half a million starts: after PASS seconds two suns pass 70 apart, and THROWN leaves at nearly 500 a second
const Three START = {{{351.6, -124.3, -164.1, 226.8}, {-235.9, 336.5, 49.8, -270.0}, {-115.7, -212.2, 114.3, 43.2}}};
All each(Three& s) { return {&s[0], &s[1], &s[2]}; }
void kick(const All& s, double h) { // their pull on each other, for h seconds
  for (size_t i = 0; i < 3; i++) for (size_t j = i + 1; j < 3; j++) { double dx = s[j]->x - s[i]->x, dy = s[j]->y - s[i]->y, r = most(CORE, len(dx, dy)), g = GM / (r * r * r) * h; s[i]->vx += dx * g; s[i]->vy += dy * g; s[j]->vx -= dx * g; s[j]->vy -= dy * g; }
}
Three turned(const Three& s, double a) { double c = std::cos(a), n = std::sin(a); Three o; for (size_t i = 0; i < 3; i++) o[i] = {s[i].x * c - s[i].y * n, s[i].x * n + s[i].y * c, s[i].vx * c - s[i].vy * n, s[i].vx * n + s[i].vy * c}; return o; }
}
void fly(const All& s, double dt, const std::function<void(Star&)>& wall) {
  int n = std::max(1, int(std::ceil(dt / STEP - 1e-6))); double h = dt / n;
  for (int k = 0; k < n; k++) { kick(s, h / 2); for (Star* o : s) { o->x += o->vx * h; o->y += o->vy * h; } kick(s, h / 2); if (wall) for (Star* o : s) wall(*o); }
}
double energy(const Three& s) { double e = 0; for (size_t i = 0; i < 3; i++) { e += (sq(s[i].vx) + sq(s[i].vy)) / 2; for (size_t j = i + 1; j < 3; j++) e -= GM / len(s[i].x - s[j].x, s[i].y - s[j].y); } return e; }
double round() { return 6.32591398 * std::sqrt(EIGHT * EIGHT * EIGHT / GM); }
const vector<Three>& eight() { // Moore 1993, Chenciner and Montgomery 2000: three equal masses chasing each other along one curve. There is no formula for it, only these numbers
  static const vector<Three> all = [] {
    const double L = EIGHT, V = std::sqrt(GM / L), q[3][4] = {{0.97000436, -0.24308753, 0.466203685, 0.43236573}, {-0.97000436, 0.24308753, 0.466203685, 0.43236573}, {0, 0, -0.93240737, -0.86473146}}; Three s; for (size_t i = 0; i < 3; i++) s[i] = {q[i][0] * L, q[i][1] * L, q[i][2] * V, q[i][3] * V};
    vector<Three> v; for (int k = 0; k < 24; k++) { v.push_back(s); fly(each(s), round() / 24); } return v;
  }(); return all;
}
Three line(double a, double way) { // Euler, 1767: the outer two circle the middle one with ω² = 5/4 GM / r³. It never lasts, but it lasts long enough
  double r = LINE, v = std::sqrt(1.25 * GM / r) * way, c = std::cos(a), n = std::sin(a); Three s; for (size_t i = 0; i < 3; i++) { double k = double(i) - 1; s[i] = {k * r * c, k * r * n, -k * v * n, k * v * c}; } return s;
}
Three sling(double a) { return turned(START, a); }
const vector<Vec>& way() {
  static const vector<Vec> all = [] { Three s = START; fly(each(s), PASS); vector<Vec> v; for (int k = 0; k < 90; k++) { v.push_back({s[THROWN].x, s[THROWN].y}); fly(each(s), 1 / 40.0); } return v; }(); return all;
}
}

namespace {
void drawSun(Canvas& c, double x, double y, int hue, double t, double k = 1) {
  halo(c, hue, x, y, 95 * k, 0.35);
  pen::glowing(c, [&] { c.strokeStyle = ink(PAL[hue], 0.5); c.lineWidth = 2 * k; c.beginPath(); for (int i = 0; i < 14; i++) { double a = i / 14.0 * TAU + t * 0.4, l = (52 + 10 * std::sin(t * 3 + i * 1.7)) * k; c.moveTo(x + std::cos(a) * 40 * k, y + std::sin(a) * 40 * k); c.lineTo(x + std::cos(a) * l, y + std::sin(a) * l); } c.stroke(); });
  c.fillStyle = c.radial(x - 10 * k, y - 10 * k, 4 * k, x, y, 40 * k, {{0, WHITE}, {0.45, PAL[hue]}, {1, scale(PAL[hue], 0.5)}}); c.dot(x, y, 40 * k);
}
template <class T> void drawTrail(Canvas& c, const T& trail, Rgb col, double a) { for (size_t k = 1; k < trail.size(); k++) { c.strokeStyle = ink(col, a * double(k) / double(trail.size())); c.seg(trail[k - 1].x, trail[k - 1].y, trail[k].x, trail[k].y); } }
void leave(vector<Vec>& trail, double x, double y, size_t n) { trail.push_back({x, y}); if (trail.size() > n) trail.erase(trail.begin()); }

class ThreeBody : public Fighter {
  struct Sun : Star { int hue = 0; double fire = 0, px = 0, py = 0, trailT = 0; bool wall = false; vector<Vec> trail; }; Sun suns[3]; // px, py: where it was a step ago. wall: it has just met one
  using Places = std::array<size_t, 3>; // which sun goes where
  struct { bool on = false; double t = 0, T = 1; Three to; Places who; Star from[3]; } stage; // the glide to where a set piece begins
  struct { bool on = false, aimed = false; double a = 0, t = 0; Places who; int walls = 0; } thrown; // a slingshot. a: how far the scene is turned. t: seconds after the close pass, below 0 before it
  int close1 = -1, close2 = -1, beat = -1; double outA = 0, slingFire = 0; size_t mid = 1;
  struct { bool on = false; double x = 0, y = 0, vx = 0, vy = 0, trailT = 0; vector<Vec> trail; } comet;


  static void cap(double& vx, double& vy, double top) { double v = len(vx, vy); if (v > top) { vx *= top / v; vy *= top / v; } }
  static void sideways(const Sun& s, double vx, double vy, double v, double life) { double l = len(vx, vy); if (!l) l = 1; for (int k : {-1, 1}) volley::fire(s.x, s.y, -vy / l * v * k, vx / l * v * k, {.hue = s.hue, .r = 6, .life = life}); }
  bool lined() const { return !stage.on && at < length - 0.4; }
  struct Ray { double x, y, a; }; Ray ray() const { // through where the three really are
    if (stage.on) return {W / 2, MIDDLE, std::atan2(stage.to[2].y, stage.to[2].x)}; const Sun &p = suns[mid ? 0 : 1], &q = suns[mid == 2 ? 1 : 2]; return {suns[mid].x, suns[mid].y, std::atan2(q.y - p.y, q.x - p.x)};
  }
  // of all these starts, and all ways to share out the places, glide to the one that is nearest: no faster than about 700 a second, and arriving with the speed it begins with
  void goTo(const vector<Three>& starts, double least_) {
    static constexpr Places WAYS[] = {{0, 1, 2}, {1, 2, 0}, {2, 0, 1}, {0, 2, 1}, {2, 1, 0}, {1, 0, 2}}; double far = 1e18;
    for (auto& s : starts) for (auto& q : WAYS) { double d = 0; for (size_t i = 0; i < 3; i++) d = most(d, len(W / 2 + s[q[i]].x - suns[i].x, MIDDLE + s[q[i]].y - suns[i].y)); if (d < far) { far = d; stage.to = s; stage.who = q; } }
    stage.on = true; stage.t = 0; stage.T = most(least_, least(2, far / 460)); for (int i = 0; i < 3; i++) stage.from[i] = suns[i];
  }
  void glideOn(double dt) { // a curve with the right place and speed at both ends (Hermite)
    double T = stage.T, f = least(1, (stage.t += dt) / T), f2 = f * f, f3 = f2 * f;
    auto curve = [&](double p0, double v0, double p1, double v1, double& p, double& v) { p = (2 * f3 - 3 * f2 + 1) * p0 + (f3 - 2 * f2 + f) * v0 * T + (3 * f2 - 2 * f3) * p1 + (f3 - f2) * v1 * T; v = (6 * f2 - 6 * f) * (p0 - p1) / T + (3 * f2 - 4 * f + 1) * v0 + (3 * f2 - 2 * f) * v1; };
    for (size_t i = 0; i < 3; i++) { Sun& s = suns[i]; const Star &p = stage.from[i], &q = stage.to[stage.who[i]]; curve(p.x, p.vx, W / 2 + q.x, q.vx, s.x, s.vx); curve(p.y, p.vy, MIDDLE + q.y, q.vy, s.y, s.vy); s.x = clamp(s.x, 90, W - 90); s.y = clamp(s.y, 90, H - 90); }
    if (f >= 1) stage.on = false;
  }
  void stir(double v) { double a = rnd() * TAU; for (int k = 0; k < 3; k++) { suns[k].vx += std::cos(a + k * TAU / 3) * v; suns[k].vy += std::sin(a + k * TAU / 3) * v; } } // back to chaos: each gets a push, all of them together none
  Sun& flier() { for (size_t i = 0; i < 3; i++) if (thrown.who[i] == size_t(suns::THROWN)) return suns[i]; return suns[0]; }
  // A slingshot toward the angle a, seen from the middle, so that the thrown sun comes by at the distance d. Gives that sun once it is on its way
  Sun* throwOut(double dt, double k, double least_, double a, double d) {
    auto& q = thrown; if (!q.on) { vector<Three> all; for (int i = 0; i < 24; i++) all.push_back(suns::sling(i / 24.0 * TAU)); goTo(all, least_); q = {true, false, 0, -suns::PASS, stage.who, 0}; sfx("charge"); }
    if (stage.on) { // they still glide, and the whole scene turns with the one it aims at
      Vec best = suns::way()[0]; for (Vec p : suns::way()) if (std::abs(len(p.x, p.y) - d) < std::abs(len(best.x, best.y) - d)) best = p; double want = a - std::atan2(best.y, best.x);
      q.a = q.aimed ? q.a + angDiff(q.a, want) * damp(4, dt) : want; q.aimed = true; stage.to = suns::sling(q.a); return nullptr;
    }
    double was = q.t; q.t += dt * k; if (was < 0 && q.t >= 0) { cam.shake(0.3); sfx("tachyonDash"); } return q.t >= 0 ? &flier() : nullptr;
  }
  void drawWay(Canvas& c) { // the way it will be thrown, until it is
    if (!thrown.on || !thrown.aimed || thrown.t >= 0) return; double co = std::cos(thrown.a), n = std::sin(thrown.a); c.setLineDash({10, 10}); c.lineWidth = 2; c.strokeStyle = ink(PAL[flier().hue], 0.6); c.beginPath(); bool first = true;
    for (Vec p : suns::way()) { double x = W / 2 + p.x * co - p.y * n, y = MIDDLE + p.x * n + p.y * co; if (first) c.moveTo(x, y); else c.lineTo(x, y); first = false; if (x < 90 || x > W - 90 || y < 90 || y > H - 90) break; } c.stroke(); c.setLineDash({});
  }

  bool think(double dt) override {
    double k = speed(); for (auto& s : suns) { s.px = s.x; s.py = s.y; s.wall = false; } // in later phases their time runs faster, which leaves every orbit as it is
    if (stage.on) glideOn(dt * k); else suns::fly({&suns[0], &suns[1], &suns[2]}, dt * k, [](Star& s) { if (world::contain(s, 90, true)) { static_cast<Sun&>(s).wall = true; s.vx *= 0.9; s.vy *= 0.9; } });
    b.x = (suns[0].x + suns[1].x + suns[2].x) / 3; b.y = (suns[0].y + suns[1].y + suns[2].y) / 3;
    bool was = close1 >= 0; close1 = close2 = -1; for (int i = 0; i < 3; i++) for (int j = i + 1; j < 3; j++) if (len(suns[i].x - suns[j].x, suns[i].y - suns[j].y) < 260) { close1 = i; close2 = j; } if (close1 >= 0 && !was) sfx("window"); // two suns close together tear at each other
    for (auto& s : suns) { if (mass::shows(mass::Dense)) grid::attract(s.x, s.y, 6000, 300, dt); if ((s.trailT -= dt) <= 0) { s.trailT = 0.05; leave(s.trail, s.x, s.y, 40); } } return true;
  }

 public:
  vector<Vec> bodies() override { return {{suns[0].x, suns[0].y}, {suns[1].x, suns[1].y}, {suns[2].x, suns[2].y}}; }
  ThreeBody(Enemy& e) : Fighter(e, "threebody") {
    parts = Acc; glows = false; b.y = MIDDLE; const int hues[] = {Hue::gold, Hue::coral, Hue::ice};
    for (int k = 0; k < 3; k++) { double a = k * TAU / 3 - PI / 2, x = W / 2 + std::cos(a) * 300, y = MIDDLE + std::sin(a) * 300; double v = 220 * rnd(0.7, 1.3); suns[k] = {{x, y, -std::sin(a) * v, std::cos(a) * v}, hues[k], k * 0.5, x, y}; }
    move("orbit").tick = [this](double dt, double k) { for (auto& s : suns) if ((s.fire -= dt) <= 0) { s.fire = 1.25 / k; volley::ring(s.x, s.y, phase >= 3 ? 17 : 14, 160, {.hue = s.hue, .r = 6.5, .life = 8}, rnd(TAU)); sfx("bossShot"); } };

    auto& f = move("eight"); f.start = [this] { beat = -1; goTo(suns::eight(), 0.9); }; f.end = [this] { stage.on = false; stir(90); };
    f.fire = [this](double) { for (auto& s : suns) { double vx = s.x - s.px, vy = s.y - s.py, l = len(vx, vy), k = chance(0.5) ? 55 : -55; if (!l) l = 1; volley::fire(s.x, s.y, -vy / l * k, vx / l * k, {.hue = s.hue, .r = 6, .life = 6}); } };
    f.tick = [this](double, double) { if (int k = int(at / 1.1); k != beat) { beat = k; for (auto& s : suns) aimFrom(s.x, s.y, 260, {.hue = Hue::white, .r = 6.5, .shape = Long}); } };

    auto& g = move("sling"); g.end = [this] { stage.on = thrown.on = false; };
    g.tick = [this](double dt, double k) {
      Sun* s = throwOut(dt, k, 0.9 * tele(), std::atan2(game.target.y - MIDDLE, game.target.x - W / 2), most(250, len(game.target.x - W / 2, game.target.y - MIDDLE))); if (!s || thrown.walls) return;
      if ((slingFire -= dt) <= 0) { slingFire = 0.045; sideways(*s, s->vx, s->vy, 95, 7); } if (s->wall) thrown.walls = 1; // it leaves a trail of bullets until it meets a wall
    };
    g.draw = [this](Canvas& c) { drawWay(c); };

    auto& z = move("syzygy");
    z.start = [this] { double way = chance(0.5) ? 1 : -1; vector<Three> all; for (int k = 0; k < 24; k++) all.push_back(suns::line(k / 24.0 * TAU, way)); goTo(all, 1.1 * tele()); for (size_t i = 0; i < 3; i++) if (stage.who[i] == 1) mid = i; };
    z.end = [this] { stage.on = false; stir(90); };
    z.tick = [this](double, double) { if (lined()) { Ray r = ray(); for (double s : {0.0, PI}) game.beam(r.x, r.y, r.a + s, 1500, 11, name); } };
    z.fire = [this](double) { for (auto& s : suns) volley::ring(s.x, s.y, 10, 130, {.hue = s.hue, .r = 6.5}, b.t); };
    z.draw = [this](Canvas& c) { Ray r = ray(); for (double s : {0.0, PI}) warn::beam(c, r.x, r.y, r.a + s, 1500, 11, PAL[Hue::gold], lined() ? warn::Live : at < length - 0.4 ? warn::Soon : warn::Off, b.t); };

    auto& m = move("comet"); m.end = [this] { comet.on = false; }; // a fourth body falls in from outside
    m.start = [this] { double f = rnd(0.2, 0.8); Vec from[] = {{f * W, 30}, {W - 30, f * H}, {f * W, H - 30}, {30, f * H}}, p = looks().pick(from); double a = std::atan2(b.y - p.y, b.x - p.x) + rnd(-0.3, 0.3); comet = {true, p.x, p.y, std::cos(a) * 380, std::sin(a) * 380, 0, {}}; sfx("charge"); };
    m.tick = [this](double dt, double) {
      auto& o = comet; for (auto& s : suns) { double dx = s.x - o.x, dy = s.y - o.y, r = most(suns::CORE, len(dx, dy)), g = suns::GM / (r * r * r); o.vx += dx * g * dt; o.vy += dy * g * dt; }
      cap(o.vx, o.vy, 700); o.x += o.vx * dt; o.y += o.vy * dt; if (o.x < 20 || o.x > W - 20) o.vx *= -1; if (o.y < 20 || o.y > H - 20) o.vy *= -1; o.x = clamp(o.x, 20, W - 20); o.y = clamp(o.y, 20, H - 20);
      if ((o.trailT -= dt) <= 0) { o.trailT = 0.06; double l = len(o.vx, o.vy); if (!l) l = 1; for (int k : {-1, 1}) volley::fire(o.x, o.y, -o.vy / l * 60 * k, o.vx / l * 60 * k, {.hue = Hue::ice, .r = 5.5, .life = 5}); leave(o.trail, o.x, o.y, 30); }
      player.hit(player.near(o.x, o.y, 22), name);
    };
    m.draw = [this](Canvas& c) { if (!comet.on) return; c.lineWidth = 2; drawTrail(c, comet.trail, PAL[Hue::ice], 0.5); halo(c, Hue::ice, comet.x, comet.y, 60, 0.6); pen::spot(c, comet.x, comet.y, 13, hex(0xe8f6ff)); };

    auto& j = move("eject"); // chaos: one of them is thrown out of the system. The slingshot again, but away from the cat, and what it hits is the wall
    j.start = [this] { outA = std::atan2(MIDDLE - game.target.y, W / 2 - game.target.x) + rnd(-0.6, 0.6); }; j.end = [this] { stage.on = thrown.on = false; };
    j.tick = [this](double dt, double k) {
      Sun* s = throwOut(dt, k, 0.8 * tele(), outA, 600); if (!s || thrown.walls >= 3 || !s->wall) return; thrown.walls++;
      volley::ring(s->x, s->y, kinds::gaps(18), 190, {.hue = s->hue, .r = 7}, rnd(TAU)); fx::ring(s->x, s->y, 10, 160, 0.4, s->hue, 4); cam.shake(0.2); sfx("thud");
    };
    j.draw = [this](Canvas& c) { drawWay(c); };
  }


  void acc(Enemy*, double x, double y, Kind k, Vec& o, double) override { // the suns bend every bullet, yours more gently
    if (k != Kind::Shot && k != Kind::Bullet) return; double G = k == Kind::Shot ? 1.4e6 : phase >= 2 ? 3.6e6 : 3e6;
    for (auto& s : suns) { double dx = s.x - x, dy = s.y - y, r2 = dx * dx + dy * dy + 4900; if (r2 < 490000) { double a = G / (r2 * std::sqrt(r2)); o.x += dx * a; o.y += dy * a; } }
  }
  bool anySun(double x, double y, double r) const { for (auto& s : suns) if (sq(x - s.x) + sq(y - s.y) < r * r) return true; return false; }
  double hit(double x, double y) override { return anySun(x, y, 44) ? 1 : 0; }
  bool touches(double x, double y, double r) override { return anySun(x, y, 36 + r); }
  const char* window() override { return close1 >= 0 ? "TIDAL STRESS" : nullptr; }
  Vec aimPoint(double x, double y) override { const Sun* best = suns; for (auto& s : suns) if (sq(s.x - x) + sq(s.y - y) < sq(best->x - x) + sq(best->y - y)) best = &s; return {best->x, best->y}; }
  void onDeath() override { for (auto& s : suns) { fx::burst(s.x, s.y, 50, 520, {s.hue, Hue::white}, {.life = 1, .size = 5}); fx::ring(s.x, s.y, 20, 360, 0.9, s.hue, 6); } lastWords("No closed-form solution exists.", Hue::gold); }

  void draw(Canvas& c) override {
    c.lineWidth = 3; c.cap = Cap::Round; for (auto& s : suns) drawTrail(c, s.trail, PAL[s.hue], 0.18); c.cap = Cap::Butt; drawMove(c);
    if (close1 >= 0) warn::line(c, suns[close1].x, suns[close1].y, suns[close2].x, suns[close2].y, WHITE, 0.8, 3, {4, 6}); for (auto& s : suns) drawSun(c, s.x, s.y, s.hue, b.t);
  }
  void icon(Canvas& c, double t) override { auto& E = suns::eight(); size_t n = E.size(); double u = std::fmod(t / 7, 1) * double(n), z = 92 / suns::EIGHT; size_t i = size_t(u) % n, j = (i + 1) % n; double f = u - std::floor(u); for (size_t k = 0; k < 3; k++) drawSun(c, mix(E[i][k].x, E[j][k].x, f) * z, mix(E[i][k].y, E[j][k].y, f) * z, suns[k].hue, t, 0.42); }
};
}
std::shared_ptr<Boss> bosses::threebody(Enemy& e) { return std::make_shared<ThreeBody>(e); }

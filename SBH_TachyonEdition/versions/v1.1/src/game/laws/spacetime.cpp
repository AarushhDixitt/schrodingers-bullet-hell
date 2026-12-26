// Laws about space, time and light.
#include "game/laws/kit.h"

namespace {
// ----- tunnelling: the edges of the arena are joined -----
struct Tunnel : Law { void start() override { world::wrap = true; } void stop() override { world::wrap = false; } };

// ----- black holes: early on a single stellar one, later more of them and heavier ones -----
struct Singularity : Law {
  void start() override {
    int w = lab() ? 10 : game.wave; auto ten = [](double lo, double hi) { return std::pow(10, rnd(lo, hi)); }; vector<double> M;
    if (w < 12) M = {ten(0.9, 1.8)}; else if (w < 24) M = {ten(2.3, 3.6), ten(0.25, 0.42)}; else M = {ten(3.8, 4.9), ten(1, 1.9), ten(0.25, 0.42)};
    for (size_t k = 0; k < M.size(); k++) holes::spawn({.M = M[k], .arrive = 1.6 + double(k) * 1.5, .tag = "law"});
  }
  void stop() override { holes::evaporate("law"); }
};

// ----- Godel's universe: it rotates -----
struct Godel : Law {
  double w = 0, t = 0; Godel() { parts = Rot; } void start() override { w = t = 0; cam.free = true; }
  void update(double dt) override { t += dt; w = least(0.42, 0.14 + t * 0.006); if (settings.camRotate) cam.rot += w * dt; sound::pan(std::sin(cam.rot)); }
  double rot(Enemy*, double, double, Kind k) override { return k == Kind::Shot || k == Kind::Bullet ? -1.8 * w : 0; }
};

// ----- gravity: everything falls to a floor, and the floor turns -----
struct Gravity : Law {
  static constexpr double G = 520; static constexpr Vec DIR[4] = {{0, 1}, {-1, 0}, {0, -1}, {1, 0}}; static constexpr const char* NAME[4] = {"DOWN", "LEFT", "UP", "RIGHT"}; static constexpr double PULL[5] = {2600, G * 0.75, G * 0.9, G * 1.3, G * 0.6}; // cats, enemies, your shots, bullets, power-ups
  int dir = 0, next = -1; double t = 10; Gravity() { parts = Acc; }
  void face(int d) { dir = d; next = -1; fx::gx = DIR[d].x * G * 0.6; fx::gy = DIR[d].y * G * 0.6; }
  void start() override { face(0); t = 10; } void stop() override { fx::gx = fx::gy = 0; }
  void update(double dt) override {
    t -= dt; if (t < 2 && next < 0) { next = (dir + (chance(0.5) ? 1 : 3)) % 4; sfx("charge"); } if (t > 0) return;
    face(next); t = lab() ? 12 : 10; banner(string("GRAVITY ") + NAME[dir], "The floor has moved.", 1); cam.shake(0.3); sfx("slam"); rumble(0.4, 160);
  }
  void acc(Enemy*, double, double, Kind k, Vec& o, double) override { double g = PULL[int(k)]; o.x += DIR[dir].x * g; o.y += DIR[dir].y * g; }
  void onFire(Bullet& b) override { b.bounces = std::max<u8>(b.bounces, 1); }
  static void edge(Canvas& c, int d, Rgb col, double a, double w) { double x = d == 3 ? W : 0, y = d == 0 ? H : 0; bool flat = d % 2 == 0; pen::line(c, x, y, flat ? W : x, flat ? y : H, ink(col, a), w); }
  void drawUnder(GpuCanvas& c) override { // the floor glows, and an arrow shows where it goes next
    if (world::wrap) return; bool hot = next >= 0 && std::sin(game.now * 18) > 0; edge(c, dir, PAL[Hue::amber], 0.9, 10); if (next >= 0) edge(c, next, PAL[Hue::red], hot ? 0.9 : 0.4, 8); if (player.dead) return; Vec d = DIR[next >= 0 ? next : dir];
    pen::fainter(c, next >= 0 ? (hot ? 1 : 0.6) : 0.35, [&] { pen::at(c, cam.nearX(player.x), cam.nearY(player.y) - 70, std::atan2(d.y, d.x), 1, [&] { c.fillStyle = next >= 0 ? hex(0xff3b55) : hex(0xffba48); c.beginPath(); c.poly({{22, 0}, {4, -12}, {4, -5}, {-18, -5}, {-18, 5}, {4, 5}, {4, 12}}); c.fill(); }); });
  }
  bool hasHud() override { return true; }
  void hud(Canvas& c, double x, double y) override { int s = int(std::ceil(t)); static const char* const LOW[] = {"down", "left", "up", "right"}; if (next >= 0) hudLine(c, str("FLOOR TURNS %s IN %d", NAME[next], s), x, y, hex(0xff3b55)); else hudLine(c, str("g ↓ %s · turns in %d", LOW[dir], s), x, y); }
};

// ----- proper time: the faster you move, the faster everything else does -----
struct ProperTime : Law {
  double g = 1; void start() override { g = 1; } void stop() override { sound::tempo(1); } double worldTime() override { return g; }
  void update(double dt) override { double b = least(0.92, catSpeed() / 410), gamma = 1 / std::sqrt(1 - b * b); g += (least(2.2, 0.55 + (gamma - 1) * 1.6) - g) * damp(5, dt); sound::tempo(clamp(g, 0.7, 1.6)); }
  bool hasHud() override { return true; }
  void hud(Canvas& c, double x, double y) override { hudLine(c, str("γ = %.2f", g), x, y, hex(0xece7ff), true); }
};

// ----- cosmic expansion: bullets speed up as they fly -----
struct Hubble : Law {
  double t = 0; Hubble() { steers = true; } void start() override { t = 0; } void update(double dt) override { t += dt; }
  void moveBullets(double dt) override { float k = float(1 + 0.6 * dt); for (int i = 0; i < bullets.n; i++) { auto& b = bullets[i]; if (b.pace > 0 && (b.own ? b.own * b.own : b.vx * b.vx + b.vy * b.vy) < 1e6f) { b.vx *= k; b.vy *= k; b.own *= k; } } } // own: with the Doppler law, its speed is worked out from this one
  void drawUnder(GpuCanvas& c) override { pen::glowing(c, [&] { for (int k = 0; k < 4; k++) { double f = fract(t * 0.12 + k / 4.0); pen::circle(c, W / 2, H / 2, 60 + f * f * 1500, ink(theme::now.hot, 0.16 * (1 - f)), 2); } }); }
};

// ----- slow light: you see enemies where they were -----
struct SlowLight : Law {
  static constexpr double SPEED = 650; static constexpr size_t MOST = 270; double t = 0, wait = 0; // `past` holds time, x, y, time, x, y ...
  void start() override { t = wait = 0; } void stop() override { for (Enemy* e : game.enemies.list()) e->past.clear(); }
  void update(double dt) override { t += dt; if ((wait += dt) < 1 / 30.0) return; wait = 0; for (Enemy* e : game.enemies.list()) { if (e->boss || e->dead) continue; auto& p = e->past; if (p.size() >= MOST) p.erase(p.begin(), p.begin() + 3); p.insert(p.end(), {float(t), float(e->x), float(e->y)}); } }
  bool seen(Enemy& e, Vec& where, bool& nowhere) { // where the light left it that reaches the cat right now
    auto& p = e.past; nowhere = true; if (p.empty()) return false; double then = t - world::dist(e.x, e.y, player.x, player.y) / SPEED; size_t k = 0;
    if (then < p[0]) { if (p.size() < MOST) return false; } else { k = p.size() - 3; while (k && p[k] > then) k -= 3; } where = {p[k + 1], p[k + 2]}; nowhere = false; return true;
  }
};

// ----- symmetry breaking: everything rolls into a ring -----
struct Symmetry : Law {
  static constexpr double R = 480; Symmetry() { parts = Acc; }
  void acc(Enemy*, double x, double y, Kind k, Vec& o, double) override {
    double stiff, cap, swirl; if (k == Kind::Cat) { stiff = 2.4; cap = 620; swirl = 150; } else if (k == Kind::Enemy) { stiff = 1.6; cap = 420; swirl = 90; } else if (k == Kind::Bullet) { stiff = 0.7; cap = 260; swirl = 0; } else return;
    double dx = x - W / 2, dy = y - H / 2, r = len(dx, dy); if (!r) r = 1; double f = clamp(-stiff * (r - R), -cap, cap), g = std::abs(r - R) < 160 ? swirl : 0; o.x += dx / r * f - dy / r * g; o.y += dy / r * f + dx / r * g;
  }
  void drawUnder(GpuCanvas& c) override {
    double x = W / 2, y = H / 2; Rgb hot = theme::now.hot; for (int k = 0; k < 17; k++) { double f = (k - 8) / 8.0; pen::circle(c, x, y, R + f * 170, ink(hot, 0.13 * (1 - std::abs(f))), 170 / 8.0 + 0.5); }
    c.dash.shift = -game.now * 30; warn::ring(c, x, y, R, hot, 0.4, {10, 12}); c.dash.shift = 0; for (double r : {90, 200, 640, 760}) pen::circle(c, x, y, r, ink(hot, 0.16), 1.2); pen::word(c, "φ = 0 is unstable", x, y + 5, {Type::TextItalic, 15}, ink(hot, 0.55));
  }
};

// ----- Casimir: two metal plates squeeze the arena -----
struct Casimir : Law {
  double t = 0, p = 0, shed = 1.5; void start() override { t = p = 0; shed = 1.5; world::boxed = true; world::box = {}; } void stop() override { world::boxed = false; world::box = {}; }
  void onFire(Bullet& b) override { b.bounces = std::max<u8>(b.bounces, 1); }
  static double closed(double c) { auto ease = [](double x) { return x < 0.5 ? 4 * x * x * x : 1 - std::pow(-2 * x + 2, 3) / 2; }; return c < 2.5 ? 0 : c < 5.5 ? ease((c - 2.5) / 3) : c < 10 ? 1 : c < 13 ? 1 - ease((c - 10) / 3) : 0; } // over 14 seconds
  void update(double dt) override {
    t += dt; double k = closed(std::fmod(t, 14)); auto& b = world::box; p = k * 600 * (lab() ? 0.8 : 1); b.x0 = p; b.x1 = W - p; if (k <= 0.98 || game.mode == Mode::Attract || (shed -= dt) > 0) return; shed = 1.7 / game.fireRate;
    double gap = rnd(0.2, 0.8); Fire f{.hue = Hue::ice, .r = 6.5, .life = 8}; for (int j = 0; j < 8; j++) { double at = (j + 0.5) / 8; if (std::abs(at - gap) < 0.1 * game.D.gap) continue; volley::fire(b.x0 + 8, at * H, 130, 0, f); volley::fire(b.x1 - 8, (1 - at) * H, -130, 0, f); }
  }
  void drawUnder(GpuCanvas& c) override {
    auto& b = world::box; Rgb hot = theme::now.hot; pen::glowing(c, [&] { c.lineWidth = 1.2; c.strokeStyle = ink(hot, 0.07); for (int m = 1; m <= 4; m++) { double k = std::cos(game.now * (1 + m * 0.7)) * 220; c.beginPath(); for (double x = b.x0; x <= b.x1 + 1; x += 20) { double y = H / 2 + std::sin((x - b.x0) / most(1, b.x1 - b.x0) * PI * m) * k; if (x == b.x0) c.moveTo(x, y); else c.lineTo(x, y); } c.stroke(); } }); // only whole waves fit between them
    for (int s : {-1, 1}) { double x = s < 0 ? b.x0 : b.x1; c.fillStyle = c.linear(x, 0, x + s * 40, 0, {{0, hex(0xcfd6e6)}, {0.3, hex(0x6f7894)}, {1, hex(0x262b3a)}}); c.fillRect(s < 0 ? x - 40 : x, -20, 40, H + 40); pen::line(c, x, -20, x, H + 20, ink(hot, 0.9), 3); }
  }
};

// ----- wormholes: into one, out of its twin -----
struct Wormholes : Law {
  static constexpr double R = 42, AGAIN = 0.5, REST = 1; /* seconds until your cats and an enemy can travel again */ struct Bridge { int hue; Vec a, b; }; vector<Bridge> now, next; double move = 15, wait = 0; Wormholes() { steers = true; }
  Vec spot(const vector<Bridge>& taken, const Vec* also = nullptr) { for (int k = 0; k < 30; k++) { Vec p = game.farPoint(260, 220); auto clear = [&](Vec q) { return len(q.x - p.x, q.y - p.y) > 380; }; bool ok = !also || clear(*also); for (auto& q : taken) ok = ok && clear(q.a) && clear(q.b); if (ok) return p; } return game.farPoint(200, 220); }
  vector<Bridge> places() { vector<Bridge> out; for (int hue : {Hue::orange, Hue::cyan}) { Vec a = spot(out), b = spot(out, &a); out.push_back({hue, a, b}); } return out; }
  double pause() const { return lab() ? 20 : 15; }
  void start() override { wait = 0; move = pause(); next.clear(); now = places(); }
  // calls fn(in, out, hue) for the mouth that x, y is in
  template <class F> bool through(double x, double y, F fn) { for (auto& q : now) { if (world::dist2(x, y, q.a.x, q.a.y) < R * R) { fn(q.a, q.b, q.hue); return true; } if (world::dist2(x, y, q.b.x, q.b.y) < R * R) { fn(q.b, q.a, q.hue); return true; } } return false; }
  template <class B> bool jump(B& o) {
    return through(o.x, o.y, [&](Vec in, Vec out, int hue) {
      double v = len(o.vx, o.vy), ux = v > 20 ? o.vx : world::dx(o.x - in.x), uy = v > 20 ? o.vy : world::dy(o.y - in.y), u = len(ux, uy); if (!u) { ux = u = 1; } o.x = out.x + ux / u * (R + 30); o.y = out.y + uy / u * (R + 30);
      fx::ring(in.x, in.y, 8, R * 1.6, 0.35, hue, 3); fx::ring(out.x, out.y, R * 1.6, 8, 0.35, hue, 3); grid::impulse(out.x, out.y, 300, 160);
    });
  }
  template <class P> void carry(P& pool) { for (int i = 0; i < pool.n; i++) { auto& b = pool[i]; through(b.x, b.y, [&](Vec, Vec out, int) { double v = len(b.vx, b.vy); if (!v) v = 1; b.x = float(out.x + b.vx / v * (R + 4)); b.y = float(out.y + b.vy / v * (R + 4)); if constexpr (requires { b.warp; }) b.warp = FAINT; }); } }
  void moveBullets(double) override { carry(bullets); } void moveShots(double) override { carry(shots); }
  void update(double dt) override {
    if ((move -= dt) < 2 && next.empty()) next = places();
    if (move <= 0) { for (auto& q : now) for (Vec p : {q.a, q.b}) fx::ring(p.x, p.y, R, 6, 0.4, q.hue, 3); now = std::move(next); next.clear(); move = pause(); sfx("door"); }
    if ((wait -= dt) <= 0 && !player.dead && player.folding <= 0 && jump(player)) { wait = AGAIN; player.safeT = most(player.safeT, FAINT); world::contain(player, 18); sfx("foldStart"); }
    for (Enemy* e : game.enemies.list()) if (!e->boss && !e->dead && (e->portal -= dt) <= 0) { double x = e->x, y = e->y; if (jump(*e)) took(*e, e->x - x, e->y - y); }
  }
  static void took(Enemy& first, double dx, double dy) { // it went that far. Those that share a centre with it go along, and so does the place where it really is (law of h-bar = 1)
    first.portal = REST; first.leap.x += dx; first.leap.y += dy; first.leap.lx += dx; first.leap.ly += dy; if (!first.rides) return; first.rides->x += dx; first.rides->y += dy;
    for (Enemy* e : game.enemies.list()) if (e != &first && e->rides == first.rides) { e->portal = REST; e->x += dx; e->y += dy; e->leap.x += dx; e->leap.y += dy; e->leap.lx += dx; e->leap.ly += dy; }
  }
  void drawUnder(GpuCanvas& c) override {
    double t = game.now; for (size_t k = 0; k < now.size(); k++) {
      auto& q = now[k]; Rgb col = PAL[q.hue]; double ax = cam.nearX(q.a.x), ay = cam.nearY(q.a.y); warn::line(c, ax, ay, ax + world::dx(q.b.x - q.a.x), ay + world::dy(q.b.y - q.a.y), col, 0.08, 1, {3, 14});
      for (Vec p : {q.a, q.b}) { double x = cam.nearX(p.x), y = cam.nearY(p.y); halo(c, q.hue, x, y, R * 2.6, 0.5); pen::glowing(c, [&] { for (int j = 0; j < 4; j++) { double a = t * (2 + j) * (k ? -1 : 1) + j; pen::arc(c, x, y, R * (0.35 + j * 0.2), a, a + 4, ink(col, 0.5 - j * 0.1), 2.5); } }); pen::spot(c, x, y, R * 0.3, hex(0x05030c)); }
      if (k < next.size()) for (Vec p : {next[k].a, next[k].b}) warn::ring(c, cam.nearX(p.x), cam.nearY(p.y), R, col, 0.5 + 0.3 * std::sin(t * 16));
    }
  }
  void post(Looks& p) override { for (auto& q : now) for (Vec w : {q.a, q.b}) { Vec s = cam.toScene(cam.nearX(w.x), cam.nearY(w.y)); p.lenses.push_back({s.x, s.y, 26 * cam.zoom, 0}); } }
};

// ----- Doppler: bullets coming at you are blue and fast, those leaving are red and slow -----
struct Doppler : Law {
  Doppler() { steers = true; }
  void moveBullets(double dt) override {
    if (player.dead) return; for (int i = 0; i < bullets.n; i++) {
      auto& b = bullets[i]; if (b.pace <= 0) continue; double v = len(b.vx, b.vy); if (!v) v = 1; if (!b.own) b.own = float(v); else if (b.acc) b.own = float(clamp(b.own + b.acc * dt, b.low, b.top)); double dx = world::dx(player.x - b.x), dy = world::dy(player.y - b.y), d = len(dx, dy); if (!d) d = 1;
      double c = (b.vx * dx + b.vy * dy) / (v * d), k = b.own * (c > 0 ? 1 + 0.6 * c : 1 + 0.5 * c) / v; b.vx = float(b.vx * k); b.vy = float(b.vy * k); if (!b.neutral) b.hue = c > 0.35 ? Hue::ice : c < -0.35 ? Hue::red : Hue::violet;
    }
  }
};
}
bool laws::seenLate(Enemy& e, Vec& where, bool& nowhere) { return static_cast<SlowLight&>(get(LawId::slowlight)).seen(e, where, nowhere); }
void laws::floorTurnsIn(double seconds) { static_cast<Gravity&>(get(LawId::gravity)).t = seconds; }
void laws::flipHoles() { auto& w = static_cast<Wormholes&>(get(LawId::wormhole)); for (auto* row : {&w.now, &w.next}) for (auto& q : *row) { q.a.x = W - q.a.x; q.b.x = W - q.b.x; } }
vector<Vec> laws::mouths() { vector<Vec> v; if (on(LawId::wormhole)) for (auto& q : static_cast<Wormholes&>(get(LawId::wormhole)).now) { v.push_back(q.a); v.push_back(q.b); } return v; }
void laws::spacetime() {
  put(LawId::tunnel, std::make_unique<Tunnel>()); put(LawId::blackhole, std::make_unique<Singularity>()); put(LawId::godel, std::make_unique<Godel>()); put(LawId::gravity, std::make_unique<Gravity>()); put(LawId::propertime, std::make_unique<ProperTime>()); put(LawId::hubble, std::make_unique<Hubble>());
  put(LawId::slowlight, std::make_unique<SlowLight>()); put(LawId::symmetry, std::make_unique<Symmetry>()); put(LawId::casimir, std::make_unique<Casimir>()); put(LawId::wormhole, std::make_unique<Wormholes>()); put(LawId::doppler, std::make_unique<Doppler>());
}

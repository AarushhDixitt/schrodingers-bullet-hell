// The Celestial Die: a real die in three dimensions. It tumbles, lands, and plays the attack of the number on top.
// In its last phase it becomes a die with 20 faces.
#include "game/bosses/kit.h"

namespace {
// ----- turning things in space -----
struct V3 { double x = 0, y = 0, z = 0; V3 operator+(V3 o) const { return {x + o.x, y + o.y, z + o.z}; } V3 operator*(double k) const { return {x * k, y * k, z * k}; } };
double dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
V3 unit(V3 a) { double l = std::sqrt(dot(a, a)); return l ? a * (1 / l) : a; }
struct Turn { // a quaternion: four numbers that say how something is turned. Multiplying two of them does one turn after the other
  double w = 1; V3 v;
  Turn operator*(Turn o) const { return {w * o.w - dot(v, o.v), o.v * w + v * o.w + cross(v, o.v)}; }
  V3 operator()(V3 p) const { V3 t = cross(v, p) * 2; return p + t * w + cross(v, t); }
  static Turn about(V3 axis, double angle) { return {std::cos(angle / 2), unit(axis) * std::sin(angle / 2)}; }
  static Turn from(V3 a, V3 b) { double d = dot(a, b); return d < -0.99999 ? Turn{0, {1, 0, 0}} : Turn{1 + d, cross(a, b)}.tidy(); } // the turn that brings direction a to b
  Turn tidy() const { double l = std::sqrt(w * w + dot(v, v)); return {w / l, v * (1 / l)}; }
  static Turn between(Turn a, Turn b, double t) { // part of the way from one to the other
    double d = a.w * b.w + dot(a.v, b.v); if (d < 0) { b = {-b.w, b.v * -1}; d = -d; } double p = 1 - t, q = t;
    if (d <= 0.9995) { double angle = std::acos(d), s = std::sin(angle); p = std::sin(p * angle) / s; q = std::sin(q * angle) / s; }
    return Turn{a.w * p + b.w * q, a.v * p + b.v * q}.tidy();
  }
};

// ----- the two dice -----
struct Face { V3 out; int number; V3 across, down; int corner[3] = {0, 0, 0}; };  // out: where it points
const Face CUBE[] = {{{0, 0, 1}, 1, {1, 0, 0}, {0, 1, 0}}, {{0, 0, -1}, 6, {-1, 0, 0}, {0, 1, 0}}, {{1, 0, 0}, 3, {0, 0, -1}, {0, 1, 0}}, {{-1, 0, 0}, 4, {0, 0, 1}, {0, 1, 0}}, {{0, 1, 0}, 2, {1, 0, 0}, {0, 0, -1}}, {{0, -1, 0}, 5, {1, 0, 0}, {0, 0, 1}}};
const vector<Vec> PIPS[] = {{}, {{0, 0}}, {{-.5, -.5}, {.5, .5}}, {{-.5, -.5}, {0, 0}, {.5, .5}}, {{-.5, -.5}, {.5, -.5}, {-.5, .5}, {.5, .5}}, {{-.5, -.5}, {.5, -.5}, {0, 0}, {-.5, .5}, {.5, .5}}, {{-.5, -.55}, {.5, -.55}, {-.5, 0}, {.5, 0}, {-.5, .55}, {.5, .55}}};
struct Twenty { // the icosahedron. Opposite faces add up to 21
  vector<V3> corners; vector<Face> faces;
  Twenty() {
    double p = (1 + std::sqrt(5.0)) / 2; for (double s : {1.0, -1.0}) for (double q : {p, -p}) corners.insert(corners.end(), {unit({0, s, q}), unit({s, q, 0}), unit({q, 0, s})});
    auto gap = [&](int a, int b) { V3 d = corners[size_t(a)] + corners[size_t(b)] * -1; return dot(d, d); }; double edge = 9; for (int k = 1; k < 12; k++) edge = least(edge, gap(0, k)); auto near = [&](int a, int b) { return std::abs(gap(a, b) - edge) < 1e-3; };
    for (int i = 0; i < 12; i++) for (int j = i + 1; j < 12; j++) for (int k = j + 1; k < 12; k++) if (near(i, j) && near(j, k) && near(i, k)) faces.push_back({unit(corners[size_t(i)] + corners[size_t(j)] + corners[size_t(k)]), 0, {}, {}, {i, j, k}});
    int n = 1; for (auto& f : faces) if (!f.number) { f.number = n; for (auto& g : faces) if (dot(f.out, g.out) < -0.999) g.number = 21 - n; n++; }
  }
};
const Twenty& twenty() { static const Twenty t; return t; }

class Die : public Fighter {
  enum { Roll, Land, Act } state = Roll; enum { Crit = 20, Fumble = 21 };
  double st = 1.4, vx = rnd(-1, 1) * 420, vy = rnd(-1, 1) * 420, spin = 9, turned = 0, stun = 0, laser = 0; bool d20 = false; int result = 1, knocks = 0;
  Turn q = Turn::about({1, 1, 0}, 0.6), from, to; V3 axis{rnd(), rnd(), rnd()};
  struct Attack { int pattern = 0; double t = 0, reload = 0.2; bool once = false, burst = false; int beat = -1; }; Attack a1, a2; bool again = false; int walls = 0; // two at once if it is loaded. again: an exploding six rolls again at once

  bool think(double dt) override {
    if (phase >= 3 && !d20) { d20 = true; banner("CRITICAL PHASE", "The die has become a d20", 2); fx::ring(b.x, b.y, 30, 400, 0.8, Hue::white, 6); cam.shake(0.6); sfx("bossPhase"); }
    if (stun > 0) { stun -= dt; q = Turn::about({0, 0, 1}, dt * 0.5) * q; return false; }
    st -= dt; if (state == Roll) tumble(dt); else if (state == Land) settle(dt); else act(dt); return false;
  }
  void tumble(double dt) {
    b.x += vx * dt; b.y += vy * dt; bool sideX = b.x < 120 || b.x > W - 120, sideY = !sideX && (b.y < 120 || b.y > H - 120);
    if (sideX || sideY) { (sideX ? vx : vy) *= -1; b.x = clamp(b.x, 120, W - 120); b.y = clamp(b.y, 120, H - 120); cam.shake(0.2); grid::impulse(b.x, b.y, 500, 220); sfx("thud"); }
    q = (Turn::about(axis, spin * dt) * q).tidy(); if ((turned += spin * dt) > PI / 2 || sideX || sideY) { turned = 0; sfx("dice"); } // a knock for every face that goes by
    if (st > 0) return;
    result = rndi(1, d20 ? 20 : 6); V3 out; if (d20) { for (auto& f : twenty().faces) if (f.number == result) out = f.out; } else for (auto& f : CUBE) if (f.number == result) out = f.out;
    from = q; to = (Turn::from(q(out), {0, 0, 1}) * q).tidy(); state = Land; st = 0.45; knocks = 0; sfx("diceSwell");
  }
  void settle(double dt) {
    double k = std::exp(-6 * dt); vx *= k; vy *= k; b.x += vx * dt; b.y += vy * dt; double p = easeOut(clamp(1 - st / 0.45, 0, 1)); q = Turn::between(from, to, p); int n = int(p * 3.3); if (n > knocks) { knocks = n; sfx("dice"); } // three more, slower and slower
    if (st <= 0) land();
  }
  void land() {
    q = to; state = Act; at = 0; int n = result; bool crit = d20 && n == 20, fumble = d20 && n == 1; length = crit ? 5 : fumble ? 3 : 3.6; again = false; a1 = {}; a2 = {}; a1.pattern = crit ? int(Crit) : fumble ? int(Fumble) : (n - 1) % 6 + 1;
    auto& R = game.stats.rolls; R.push_back(n); if (R.size() > 12) R.erase(R.begin()); announce(crit ? "crit" : fumble ? "fumble" : std::to_string(a1.pattern)); sfx("window");
    banner(crit ? "NATURAL 20" : fumble ? "NATURAL 1" : str("ROLLED %d", n), crit ? "Critical hit." : fumble ? "Critical fumble. It hurt itself." : "", 1.2); sfx("diceLand"); sfx("roll", n); fx::ring(b.x, b.y, 40, 200, 0.5, Hue::white, 4);
    if (fumble) { b.hp -= b.maxHp * 0.08; stun = 3; b.flash = 0.5; cam.shake(0.5); fx::burst(b.x, b.y, 60, 400, {Hue::white, Hue::gold}, {.life = 0.9}); if (b.hp <= 0) game.kill(b, "shot"); return; } if (crit) return;
    if (hard("postdoc") && chance(0.3)) { a2.pattern = 7 - a1.pattern; announce("loaded", "Opposite faces of a die add up to seven."); banner(str("LOADED: %d AND %d", a1.pattern, a2.pattern), "It plays both faces at once.", 1.2); }
    if (a1.pattern == 6 && hard("reviewer2")) { again = true; announce("explode", "Roll a six and it rolls again."); }
  }
  void act(double dt) {
    at += dt; play(a1, dt, d20 ? 1.25 : 1); if (a2.pattern) play(a2, dt, 1); if (at < length) return;
    double a = rnd(TAU), v = rnd(380, 560); state = Roll; st = again ? 0.4 : phase >= 2 ? 1 : 1.4; again = false; vx = std::cos(a) * v; vy = std::sin(a) * v; axis = {rnd(-0.5, 0.5), rnd(-0.5, 0.5), rnd(-0.5, 0.5)}; spin = rnd(8, 13);
  }
  void play(Attack& A, double dt, double k) { // one attack for every face, and two special ones for the big die
    A.t += dt; A.reload -= dt; bool ready = A.reload <= 0; auto wait = [&](double s) { A.reload = s; };
    switch (A.pattern) {
      case 1: // one huge orb that bursts
        if (!A.once) { A.once = true; shot(b.x, b.y, toCat(), 170, {.hue = Hue::white, .r = 34, .shape = Core, .life = 2.4}); }
        if (A.t > 2.3 && !A.burst) {
          A.burst = true; int big = -1; for (int i = 0; i < bullets.n; i++) if (bullets[i].r > 30 && (big < 0 || bullets[i].r > bullets[big].r)) big = i; if (big < 0) return;
          double x = bullets[big].x, y = bullets[big].y; bullets.kill(big); volley::ring(x, y, int(std::round(44 * k)), 170, {.hue = Hue::white, .r = 7}); volley::ring(x, y, 22, 110, {.hue = Hue::gold, .r = 9, .shape = Core}, 0.1); fx::ring(x, y, 10, 160, 0.4, Hue::white, 4); cam.shake(0.3); sfx("boom");
        } break;
      case 2: if (ready) { wait(0.06 / k); for (int s : {1, -1}) for (double o : {0.0, PI}) shot(b.x, b.y, A.t * 2.6 * s + o, 200, {.hue = s > 0 ? Hue::ice : Hue::pink, .r = 6}); } break; // a double spiral
      case 3: // three beams
        laser += dt * 0.75 * k; if (A.t < 0.8 * tele()) return; for (int i = 0; i < 3; i++) game.beam(b.x, b.y, laser + i * TAU / 3, 1500, 9, name);
        if (ready) { wait(0.7); volley::ring(b.x, b.y, 9, 130, {.hue = Hue::white, .r = 6}, laser); } break;
      case 4: if (ready) { // walls from all sides, each with a gap
        wait(0.95 / k); int side = ++walls % 4; double gap = rnd(0.2, 0.8); Fire o{.hue = Hue::red, .r = 8, .life = 10};
        for (int i = 0; i < 26; i++) { double f = (i + 0.5) / 26; if (std::abs(f - gap) < 0.09 * game.D.gap) continue; if (side == 0) volley::fire(f * W, 10, 0, 150, o); else if (side == 1) volley::fire(W - 10, f * H, -150, 0, o); else if (side == 2) volley::fire(f * W, H - 10, 0, -150, o); else volley::fire(10, f * H, 150, 0, o); } sfx("bossShot");
      } break;
      case 5: if (!A.once) { A.once = true; for (int i = 0; i < 5; i++) { double a = i / 5.0 * TAU; shot(b.x + std::cos(a) * 90, b.y + std::sin(a) * 90, a, 120, {.hue = Hue::orange, .r = 11, .shape = Gear, .life = 4.2 * k, .mine = true}); } sfx("bossShot"); } break; // mines that follow
      case 6: if (ready) { wait(0.09 / k); double a = toCat() + std::sin(A.t * 2) * 0.6; for (int i = 0; i < 6; i++) shot(b.x, b.y, a + i * TAU / 6, 300, {.hue = Hue::yellow, .r = 5.5, .shape = Long}); } break; // six fast streams
      case Crit: if (ready) { // rain over the whole arena; the gap in it wanders
        wait(0.16); double gap = W / 2 + std::sin(A.t * 0.9) * W * 0.32; for (double x = 30; x < W; x += 52) if (std::abs(x - gap) >= 120 * game.D.gap) volley::fire(x + rnd(-8, 8), 5, rnd(-10, 10), 260, {.hue = Hue::red, .r = 7, .shape = Long, .life = 6});
        if (int n = int(A.t / 0.8); n != A.beat) { A.beat = n; volley::ring(b.x, b.y, 30, 150, {.hue = Hue::white, .r = 7}, A.t); }
      } break;
      default: break;
    }
  }

 public:
  Die(Enemy& e) : Fighter(e, "die") { b.y = H / 2 - 150; }
  double hit(double x, double y) override { return within(x, y, 90) ? 1 : 0; }
  const char* window() override { return stun > 0 ? "STUNNED" : state == Land || (state == Act && at < 1.1 * tele()) ? "LANDED" : nullptr; }
  void onDeath() override {
    const int hues[] = {Hue::white, Hue::red, Hue::gold}; for (int k = 0; k < 60; k++) fx::spawn(b.x + rnd(-60, 60), b.y + rnd(-60, 60), rnd(-400, 400), rnd(-400, 400), rnd(0.8, 1.6), rnd(5, 10), looks().pick(hues), fx::Square, 1.5);
    say(-130, "Alea iacta est.", Hue::white, 26, 2.6, -14);
  }
  void draw(Canvas& c) override {
    for (auto* A : {&a1, &a2}) if (state == Act && A->pattern == 3) for (int k = 0; k < 3; k++) warn::beam(c, b.x, b.y, laser + k * TAU / 3, 1500, 9, WHITE, A->t < 0.8 * tele() ? warn::Soon : warn::Live, b.t);
    halo(c, stun > 0 ? Hue::red : Hue::violet, b.x, b.y, 160, 0.15); solid(c, b.x, b.y); if (stun > 0) pen::word(c, "STUNNED", b.x, b.y - 110, Font{Type::HudBold, 18}, PAL[Hue::red]);
  }
  void icon(Canvas& c, double t) override { q = Turn::about({0.4, 1, 0.3}, t * 0.8); halo(c, Hue::violet, 0, 0, 125, 0.3); pen::at(c, 0, 0, 0, 0.85, [&] { solid(c, 0, 0); }); }
  void solid(Canvas& c, double x, double y) { // the faces that can be seen, the farthest first, with a little perspective
    struct Seen { const Face* f; double z; }; vector<Seen> front; auto add = [&](const Face& f) { double z = q(f.out).z; if (z > 0.001) front.push_back({&f, z}); }; if (d20) for (auto& f : twenty().faces) add(f); else for (auto& f : CUBE) add(f);
    std::sort(front.begin(), front.end(), [](const Seen& p, const Seen& r) { return p.z < r.z; }); auto put = [&](V3 v) { V3 p = q(v); double f = 5 / (5 - p.z * 0.6) * 66; return Vec{x + p.x * f, y - p.y * f}; }; c.join = Join::Round;
    for (auto& [f, z] : front) {
      double light = (d20 ? 0.6 : 0.55) * z + 0.25; c.beginPath();
      if (d20) {
        c.poly({put(twenty().corners[size_t(f->corner[0])] * 1.25), put(twenty().corners[size_t(f->corner[1])] * 1.25), put(twenty().corners[size_t(f->corner[2])] * 1.25)}); c.fillStyle = ink(Rgb{40 + 60 * light, 16 + 20 * light, 50 + 60 * light}, 0.97); c.fill(); c.strokeStyle = PAL[f->number * 3 % PHASE_N]; c.lineWidth = 2.5; c.stroke();
        if (z > 0.3) { V3 m = (twenty().corners[size_t(f->corner[0])] + twenty().corners[size_t(f->corner[1])] + twenty().corners[size_t(f->corner[2])]) * (1.25 / 3); Vec p = put(m); pen::word(c, std::to_string(f->number), p.x, p.y, Font{Type::TextBold, std::round(22 * z)}, f->number == 20 ? PAL[Hue::gold] : f->number == 1 ? PAL[Hue::red] : WHITE, Base::Middle); }
      } else {
        auto on = [&](double s, double t) { return put(f->out + f->across * s + f->down * t); };
        c.poly({on(-1, -1), on(1, -1), on(1, 1), on(-1, 1)}); c.fillStyle = ink(Rgb{22 + 30 * light, 18 + 22 * light, 44 + 50 * light}, 0.97); c.fill(); c.strokeStyle = ink(0xb080ff, 0.9); c.lineWidth = 3; c.stroke();
        for (Vec p : PIPS[f->number]) { Vec o = on(p.x, p.y); pen::spot(c, o.x, o.y, (f->number == 1 ? 13 : 8.5) * std::sqrt(z), f->number == 1 ? PAL[Hue::red] : hex(0x8d84b5)); } // the pips stay darker than any bullet
      }
    }
  }
};
}
std::shared_ptr<Boss> bosses::die(Enemy& e) { return std::make_shared<Die>(e); }

// The heavy ones: turrets, atoms, the Higgs boson, dark matter, and the elites that are stars or nuclei.
#include "game/enemies/kinds.h"

using namespace enemies; using namespace pen; using namespace kinds;
namespace {
struct Turret { double x, y, angle, flip, stay; int arms; bool placed; };
struct Beam { double angle, cycle; int state; double pulse; };                       // two beams, warned by a dashed line first
struct Shells { int left[8]; double a, spin, regrow; int shots; };                   // electrons in orbit that catch shots
struct Jets { double angle, t, hawk; int state; };
struct Heat { double burst; float dots[70][3]; };

void turret(Enemy& e, double dt) { // parks somewhere and sprays spirals
  auto& T = e.own<Turret>(); if (!T.placed) { Vec p = game.farPoint(320); T.x = p.x; T.y = p.y; T.placed = true; } double d = world::dist(T.x, T.y, e.x, e.y); if (d > 8) { steer(e, T.x, T.y, 125, 2, dt); move(e, dt); } else slowDown(e, 12.6, dt);
  if ((T.stay -= dt) <= 0) { T.placed = false; T.stay = 14; } if ((T.flip -= dt) <= 0) { T.flip = 4.5; e.orb = -e.orb; if (game.inView(e.x, e.y)) seen(e, "flip"); words(e.x, e.y - 30, e.orb > 0 ? "spin ↑" : "spin ↓", Hue::violet); } T.angle += e.orb * 1.7 * dt;
  if ((e.fire -= dt) > 0 || d >= 40) return; e.fire = 0.13 / game.fireRate; Vec p = firePos(e); for (int k = 0; k < T.arms; k++) { double a = T.angle + k * TAU / T.arms, c = std::cos(a), s = std::sin(a); volley::fire(p.x + c * 20, p.y + s * 20, c * 165, s * 165, {.hue = k % 2 ? Hue::ice : Hue::violet, .r = 6.5, .life = 8}); }
}
// turns two beams around it: `soon` seconds of warning, `live` seconds of beam, then a break
void beams(Enemy& e, Beam& b, double dt, double turn, double soon, double live, double pause, double length, double half, const char* cause) {
  b.angle += turn * dt; b.cycle = std::fmod(b.cycle + dt, soon + live + pause); b.state = b.cycle < soon ? warn::Soon : b.cycle < soon + live ? warn::Live : warn::Off; if (b.state != warn::Live) return; for (double s : {0.0, PI}) game.beam(e.x, e.y, b.angle + s, length, half, cause); if (game.inView(e.x, e.y, 200)) seen(e, "beam");
}
void drawBeams(Canvas& c, double x, double y, double angle, double length, double half, Rgb col, int state, double t) { if (state) for (double s : {0.0, PI}) warn::beam(c, x, y, angle + s, length, half, col, state, t); }

struct Magnet : mass::StarField { Magnet() { parts |= Rot; } double rot(Enemy* me, double x, double y, Kind k) override { if (k != Kind::Shot) return 0; double d = world::dist(x, y, me->x, me->y); return d < 170 ? 9 * (1 - d / 170) : 0; } } magnet; // bends your shots around it
struct Weight : Field { // the Higgs field: things in it are heavy and slow
  Weight() { parts = Slow | Heft; } static bool in(Enemy* me, double x, double y) { double R = me->kind->aura > 0 ? me->kind->aura : 230; return world::dist2(x, y, me->x, me->y) <= R * R; }
  double slow(Enemy* me, double x, double y, Kind k, Enemy* who) override { if ((k != Kind::Enemy && k != Kind::Bullet) || !in(me, x, y)) return 1; if (k == Kind::Bullet) return 0.5; if (!who || who->boss || who->kind == me->kind) return 1; who->heavy = true; return 0.6; }
  double heft(Enemy* me, double x, double y) override { return in(me, x, y) ? mass::HIGGS : 1; }
} higgsField;
struct Dark : Field { Dark() { parts = Acc; } void acc(Enemy* me, double x, double y, Kind k, Vec& o, double w) override { if (k == Kind::Shot || k == Kind::Bullet) fields::pull(o, x, y, me->x, me->y, w * (k == Kind::Shot ? 4.4e6 : 2.2e6), 3600, 300); } } darkField;
mass::StarField star;

Vec atomOrbit(Shells& S, int k) { double t = S.a * (1 + 0.18 * k) + k * 2.1, p = S.spin + k * PI / 3, x = std::cos(t) * 42, y = std::sin(t) * 15; return {x * std::cos(p) - y * std::sin(p), x * std::sin(p) + y * std::cos(p)}; }
Vec leadOrbit(Shells& S, int k) { double a = S.a * (k % 2 ? -1 : 1) + k * TAU / 8, r = k % 2 ? 88 : 66; return {std::cos(a) * r, std::sin(a) * r}; }
// a shot at x, y is caught by an electron of the shell, if one is there. out: the electron was knocked loose
int caught(Enemy& e, int n, Vec (*orbit)(Shells&, int), double x, double y, double reach, bool& out) {
  auto& S = e.own<Shells>(); out = false; for (int k = 0; k < n; k++) { if (S.left[k] <= 0) continue; Vec o = orbit(S, k); if (world::dist2(x, y, e.x + o.x, e.y + o.y) >= reach * reach) continue; fx::sparks(e.x + o.x, e.y + o.y, 3, 160, Hue::amber, 0, TAU, 0.25); if (--S.left[k] <= 0) { out = true; words(e.x + o.x, e.y + o.y - 14, "ionised", Hue::amber, 11, 0.7); seen(e, "ionise"); } return k; } return -1;
}
void nucleon(Canvas& c, double x, double y, double r, int k) { spot(c, x, y, r, k % 2 ? hex(0xcfcbe6) : PAL[Hue::coral]); }
}
void kinds::heavy() {
  auto& tu = edit("turret"); tu.pose = [](Enemy& e, double dt) { auto& T = e.own<Turret>(); T.arms = 3; T.angle += dt * 1.7; }; tu.init = [](Enemy& e, const Extra&) { auto& T = e.own<Turret>(); T.angle = rnd(TAU); T.flip = 4.5; T.stay = 14; T.arms = game.wave >= 9 ? 3 : 2; e.orb = chance(0.5) ? 1 : -1; e.fire = 0; }; tu.update = turret; tu.mirrored = [](Enemy& e) { auto& T = e.own<Turret>(); T.x = W - T.x; };
  tu.draw = [](Enemy& e, Canvas& c, double x, double y) {
    auto& T = e.own<Turret>(); Rgb col = PAL[e.col]; c.strokeStyle = col; c.lineWidth = 3; c.beginPath(); for (int k = 0; k < 6; k++) { double a = k * TAU / 6 + PI / 6, px = x + std::cos(a) * 21, py = y + std::sin(a) * 21; if (k) c.lineTo(px, py); else c.moveTo(px, py); } c.closePath(); c.stroke(); fainter(c, 0.16, [&] { c.fillStyle = col; c.fill(); });
    for (int k = 0; k < T.arms; k++) { double a = T.angle + k * TAU / T.arms; spot(c, x + std::cos(a) * 21, y + std::sin(a) * 21, 3.5, WHITE); } double s = e.orb; c.strokeStyle = WHITE; c.lineWidth = 2.5; c.beginPath(); c.poly({{x, y + 8 * s}, {x, y - 8 * s}}, false); c.poly({{x - 5, y - 3 * s}, {x, y - 8 * s}, {x + 5, y - 3 * s}}, false); c.stroke(); // which way it spins
  };

  auto& ma = edit("magnetar"); ma.pose = [](Enemy& e, double dt) { auto& b = e.own<Beam>(); b.angle += dt * 0.6; b.state = std::fmod(e.t, 3) < 1 ? warn::Soon : std::fmod(e.t, 3) < 2 ? warn::Live : warn::Off; }; ma.init = [](Enemy& e, const Extra&) { e.own<Beam>().angle = rnd(TAU); }; ma.field = &magnet; ma.tick = [](Enemy& e, double dt) { beams(e, e.own<Beam>(), dt, 0.55 * game.fireRate, 0.9 * game.tele(), 1.7, 1.6, 1400, 9, "magnetar"); };
  ma.draw = [](Enemy& e, Canvas& c, double x, double y) {
    auto& b = e.own<Beam>(); drawBeams(c, x, y, b.angle, 1400, 7, PAL[Hue::ice], b.state, e.t); c.fillStyle = PAL[e.col]; c.beginPath(); for (int k = 0; k < 16; k++) { double a = k * TAU / 16 + e.t * 0.6, r = k % 2 ? 12 : 25; if (k) c.lineTo(x + std::cos(a) * r, y + std::sin(a) * r); else c.moveTo(x + std::cos(a) * r, y + std::sin(a) * r); } c.closePath(); c.fill();
    spot(c, x, y, 7, WHITE); for (int s : {-1, 1}) oval(c, x + s * 40, y, 40, 22, 0, ink(PAL[Hue::ice], 0.22), 1.2);
  };

  auto& at_ = edit("atom"); at_.pose = [](Enemy& e, double dt) { auto& S = e.own<Shells>(); S.left[0] = S.left[1] = S.left[2] = 3; S.a += dt * 2.3; S.spin += dt * 0.4; }; at_.init = [](Enemy& e, const Extra&) { auto& S = e.own<Shells>(); S.left[0] = S.left[1] = S.left[2] = 3; S.a = rnd(TAU); S.spin = rnd(TAU); }; at_.fireHue = [] { static const int LINES[] = {Hue::red, Hue::cyan, Hue::violet, Hue::green}; return LINES[rndi(0, 3)]; };
  at_.tick = [](Enemy& e, double dt) { auto& S = e.own<Shells>(); S.a += dt * 2.3; S.spin += dt * 0.4; };
  at_.shield = [](Enemy& e, double x, double y, double) { bool out; int k = caught(e, 3, atomOrbit, x, y, 11, out); if (out) { Vec o = atomOrbit(e.own<Shells>(), k); if (Enemy* f = game.add("electron", e.x + o.x, e.y + o.y)) { f->vx = o.x * 5; f->vy = o.y * 5; } } return k >= 0; };
  at_.draw = [](Enemy& e, Canvas& c, double x, double y) {
    auto& S = e.own<Shells>(); for (int k = 0; k < 3; k++) oval(c, x, y, 42, 15, S.spin + k * PI / 3, ink(PAL[Hue::violet], S.left[k] > 0 ? 0.55 : 0.18), 1.4); for (int k = 0; k < 5; k++) { double a = k * TAU / 5 + e.t * 0.8, r = k == 4 ? 0 : 6; nucleon(c, x + std::cos(a) * r, y + std::sin(a) * r, 5, k); }
    for (int k = 0; k < 3; k++) if (S.left[k] > 0) { Vec o = atomOrbit(S, k); spot(c, x + o.x, y + o.y, 4.6, PAL[Hue::amber]); spot(c, x + o.x, y + o.y, 1.8, WHITE); }
  };

  auto& hi = edit("higgs"); hi.pose = [](Enemy& e, double) { e.life = 20; }; hi.aura = 0; hi.field = &higgsField; hi.init = [](Enemy& e, const Extra&) { e.life = rnd(18, 22); e.orb = chance(0.5) ? 1 : -1; };
  hi.tick = [](Enemy& e, double dt) { decays(e, dt, [](Enemy& e) { seen(e, "decay"); double a = std::atan2(game.target.y - e.y, game.target.x - e.x) + rnd(-0.3, 0.3); for (double s : {0.0, PI}) volley::fire(e.x, e.y, std::cos(a + s) * 520, std::sin(a + s) * 520, {.hue = Hue::white, .shape = Long, .neutral = true}); words(e.x, e.y - 26, "H → γγ", Hue::yellow, 14, 1); fx::ring(e.x, e.y, 10, 230, 0.5, Hue::yellow, 3); sfx("annihilate"); }); };
  hi.draw = [](Enemy& e, Canvas& c, double x, double y) {
    Rgb col = PAL[Hue::yellow]; halo(c, Hue::yellow, x, y, 230, 0.16 * c.alpha); glowing(c, [&] { warn::ring(c, x, y, 230, col, 0.35, {2, 7}); for (int k = 0; k < 2; k++) { double f = fract(e.t * 0.5 + k * 0.5); circle(c, x, y, 20 + f * 210, ink(col, 0.25 * (1 - f)), 2); } }); spot(c, x, y, 14, col); word(c, "H", x, y + 1, {Type::TextBold, 17}, hex(0x2a2208), Base::Middle);
  };

  auto& da = edit("darkmatter"); da.pose = [](Enemy& e, double) { e.flash = 0.1; }; da.field = &darkField; da.tick = [](Enemy& e, double dt) { grid::attract(e.x, e.y, 2600, 260, dt); };
  da.draw = [](Enemy& e, Canvas& c, double x, double y) { // hardly to be seen, except near your cats
    double close = 1e9; if (!player.dead) for (auto& b : player.cats) close = least(close, world::dist(b.x, b.y, e.x, e.y)); glowing(c, [&] { for (int k = 0; k < 6; k++) { double a = e.t * 0.8 + k * 1.05 + e.ph, r = 16 + 12 * std::sin(e.t * 1.6 + k * 1.9); fainter(c, most(0, 0.1 + 0.09 * std::sin(e.t * 4.3 + k * 2.2)), [&] { spot(c, x + std::cos(a) * r, y + std::sin(a) * r, 2, hex(0xb8c8ff)); }); } });
    fainter(c, clamp(clamp(1 - (close - 110) / 230, 0, 1) * 0.6 + least(1, e.flash * 10) * 0.6 + (game.state == State::Title ? 0.3 : 0.06), 0, 1), [&] { warn::ring(c, x, y, 22, PAL[Hue::blue], 1, {2, 5}); for (int k = 0; k < 6; k++) { double a = e.t * 0.7 + k * TAU / 6; spot(c, x + std::cos(a) * 34, y + std::sin(a) * 34, 1.6, ink(Rgb{140, 170, 255}, 0.8)); } spot(c, x, y, 12, ink(Rgb{30, 40, 90}, 0.8)); });
  };

  // ----- elites -----
  auto& ns = edit("neutronstar"); ns.pose = [](Enemy& e, double dt) { e.own<Beam>().angle += dt * 0.4; }; ns.field = &star; ns.init = [](Enemy& e, const Extra&) { auto& b = e.own<Beam>(); b.angle = rnd(TAU); b.pulse = 2; eliteSays(e, {"…"}); };
  ns.tick = [](Enemy& e, double dt) {
    auto& b = e.own<Beam>(); beams(e, b, dt, 0.7, 1.1 * game.tele(), 2.2, 1.8, 1500, 8, "pulsar"); if ((b.pulse -= dt) <= 0) { b.pulse = 2.6 / game.fireRate; volley::ring(e.x, e.y, gaps(18), 170, {.hue = Hue::ice, .r = 6.5}, rnd(TAU)); fx::ring(e.x, e.y, 20, 120, 0.3, Hue::ice, 3); sfx("eshot"); } if (mass::shows(mass::Dense)) grid::attract(e.x, e.y, 6000, 420, dt); };
  ns.draw = [](Enemy& e, Canvas& c, double x, double y) { auto& b = e.own<Beam>(); Rgb col = PAL[Hue::ice]; drawBeams(c, x, y, b.angle, 1500, 8, col, b.state, e.t); warn::ring(c, x, y, mass::far(e.mass), col, 0.1, {3, 12}); halo(c, Hue::ice, x, y, 160, 0.6 * c.alpha); spot(c, x, y, 26, hex(0xe8f6ff)); spot(c, x, y, 13, WHITE); for (int s : {-1, 1}) oval(c, x + s * 66, y, 66, 34, 0, ink(col, 0.4), 1.4); };

  auto& qs = edit("quasar"); qs.pose = [](Enemy& e, double dt) { e.own<Jets>().angle += dt * 0.4; }; qs.field = &star; qs.init = [](Enemy& e, const Extra&) { auto& J = e.own<Jets>(); J.angle = rnd(TAU); J.t = 2; J.hawk = 1; e.orb = chance(0.5) ? 1 : -1; eliteSays(e, {"…"}); };
  qs.tick = [](Enemy& e, double dt) { // keeps its distance and fires jets from both poles
    auto& J = e.own<Jets>(); J.t -= dt;
    if (J.state == warn::Off) { J.angle = std::atan2(game.target.y - e.y, game.target.x - e.x) + PI / 2 + std::sin(e.t * 0.9 + e.ph) * 0.6; if (J.t <= 0) { J.state = warn::Soon; J.t = 1.2 * game.tele(); sfx("charge"); } }
    else if (J.state == warn::Soon) { if (J.t <= 0) { J.state = warn::Live; J.t = 2.4; sfx("zap"); cam.shake(0.2); seen(e, "jets"); } }
    else { J.angle += dt * 0.55 * e.orb; for (double s : {0.0, PI}) game.beam(e.x, e.y, J.angle + s, 1600, 12, "quasar jet"); if (J.t <= 0) { J.state = warn::Off; J.t = rnd(2.2, 3.4) / game.fireRate; } }
    if ((J.hawk -= dt) <= 0) { J.hawk = 0.9 / game.fireRate; aim(e, 240, {.hue = Hue::amber, .r = 6.5}, 3, 0.4); }
  };
  qs.draw = [](Enemy& e, Canvas& c, double x, double y) { auto& J = e.own<Jets>(); warn::ring(c, x, y, mass::far(e.mass), PAL[Hue::orange], 0.1, {3, 12}); drawBeams(c, x, y, J.angle, 1600, 12, {255, 200, 140}, J.state, e.t); halo(c, Hue::orange, x, y, 200, 0.55 * c.alpha); oval(c, x, y, 66, 18, J.angle + PI / 2, ink(Rgb{255, 170, 80}, 0.85), 8); spot(c, x, y, 22, BLACK); circle(c, x, y, 23, hex(0xfff1d6), 2.5); };

  auto& le = edit("lead"); le.pose = [](Enemy& e, double dt) { auto& S = e.own<Shells>(); for (int& n : S.left) n = 4; S.a += dt * 1.2; }; le.init = [](Enemy& e, const Extra&) { auto& S = e.own<Shells>(); for (int& n : S.left) n = 4; S.regrow = 4; e.fire = 2; e.orb = chance(0.5) ? 1 : -1; eliteSays(e, {"…"}); };
  le.tick = [](Enemy& e, double dt) { // its shell of electrons catches shots, and grows back
    auto& S = e.own<Shells>(); S.a += dt * 1.2; if ((S.regrow -= dt) <= 0) { S.regrow = 4; for (int& n : S.left) if (n <= 0) { n = 4; words(e.x, e.y - 50, "e⁻ captured", Hue::violet, 11, 0.6); break; } }
    if ((e.fire -= dt) <= 0 && game.inView(e.x, e.y)) { e.fire = ++S.shots % 3 ? 0.22 : rnd(2, 2.8) / game.fireRate; aim(e, 200, {.hue = Hue::violet, .r = 11}); sfx("bossShot"); }
  };
  le.shield = [](Enemy& e, double x, double y, double) { bool out; int k = caught(e, 8, leadOrbit, x, y, 18, out); if (out) sfx("pop"); return k >= 0; };
  le.draw = [](Enemy& e, Canvas& c, double x, double y) {
    auto& S = e.own<Shells>(); for (double r : {66.0, 88.0}) circle(c, x, y, r, ink(PAL[Hue::violet], 0.3), 1.2); for (int k = 0; k < 12; k++) { double a = k * 2.4 + e.t * 0.3, r = k ? 9 + (k % 3) * 7 : 0; nucleon(c, x + std::cos(a) * r, y + std::sin(a) * r, 8.5, k); }
    for (int k = 0; k < 8; k++) if (S.left[k] > 0) { Vec o = leadOrbit(S, k); spot(c, x + o.x, y + o.y, 7.5, PAL[Hue::amber]); spot(c, x + o.x, y + o.y, 2.8, WHITE); }
  };

  auto& de = edit("decoherer"); de.pose = [](Enemy& e, double dt) { auto& Q = e.own<Heat>(); if (e.t <= dt) for (auto& d : Q.dots) { d[0] = float(rnd(TAU)); d[1] = float(std::sqrt(rnd())); d[2] = float(rnd()); } }; de.init = [](Enemy& e, const Extra&) { auto& Q = e.own<Heat>(); e.fire = 0.5; Q.burst = 4; for (auto& d : Q.dots) { d[0] = float(rnd(TAU)); d[1] = float(std::sqrt(rnd())); d[2] = float(rnd()); } eliteSays(e, {"…"}); };
  de.tick = [](Enemy& e, double dt) { // a hot lump of environment: in its haze coherence drains several times faster
    auto& Q = e.own<Heat>(); static const int HOT[] = {Hue::amber, Hue::orange, Hue::white}; if (due(e, e.fire, dt, 0.16, 0.16, 60)) { double a = rnd(TAU), s = rnd(110, 190); volley::fire(e.x + std::cos(a) * 30, e.y + std::sin(a) * 30, std::cos(a) * s, std::sin(a) * s, {.hue = HOT[rndi(0, 2)], .r = 5.5, .life = 5}); }
    if (due(e, Q.burst, dt, 4.5, 5.5)) { volley::ring(e.x, e.y, gaps(20), 170, {.hue = Hue::orange}, rnd(TAU)); fx::ring(e.x, e.y, 30, 200, 0.4, Hue::amber, 3); sfx("eshot"); }
  };
  de.draw = [](Enemy& e, Canvas& c, double x, double y) {
    double R = e.kind->aura; glowing(c, [&] { c.fillStyle = c.radial(x, y, 20, x, y, R, {{0, ink(Rgb{255, 170, 70}, 0.18)}, {1, ink(Rgb{255, 120, 40}, 0)}}); c.dot(x, y, R); c.fillStyle = ink(Rgb{255, 220, 170}, 0.5); for (auto& d : e.own<Heat>().dots) if (std::sin(e.t * 9 + d[2] * 40) > 0.3) { double a = d[0] + e.t * 0.2, r = d[1] * R; c.fillRect(x + std::cos(a) * r, y + std::sin(a) * r, 2, 2); } });
    warn::ring(c, x, y, R, PAL[Hue::amber], 0.25, {2, 10}, 1.5); at(c, x, y, e.t * 0.6, 1, [&] { c.fillStyle = hex(0xffd59a); c.beginPath(); for (int k = 0; k <= 14; k++) { double a = k / 14.0 * TAU, r = 24 + 6 * std::sin(k * 3.7 + e.t * 7); if (k) c.lineTo(std::cos(a) * r, std::sin(a) * r); else c.moveTo(std::cos(a) * r, std::sin(a) * r); } c.closePath(); c.fill(); }); spot(c, x, y, 11, WHITE);
  };
}

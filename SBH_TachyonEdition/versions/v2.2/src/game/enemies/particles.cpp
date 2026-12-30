// The small ones: electrons, protons, muons, tachyons, quarks, positrons, neutrinos, neutrons, alpha particles, virtual pairs.
#include "game/enemies/kinds.h"

using namespace enemies; using namespace pen; using namespace kinds;
namespace {
enum { Rest, Aiming, Dash }; struct Tachyon { double x, y; };          // where it is going
struct Neutrino { float trail[20]; int n; double wait; };
struct Alpha { double x, y, spin; }; struct Logical { double fix, gap; }; // fix: it is repairing a hit, gap: how far its shell is open
const int FLAVOURS[] = {Hue::green, Hue::orange, Hue::violet};

bool twoAtOnce() { return player.cats.size() + player.ghosts.size() > 1 || game.inFold; } // two errors at the same time: more than a logical qubit can fix
void tachyon(Enemy& e, double dt) { // rests, draws a line to where it will go, then dashes along it
  auto& T = e.own<Tachyon>(); e.st -= dt;
  if (e.state == Rest) {
    slowDown(e, 3, dt); move(e, dt); if (e.st > 0) return; Aim a = toCat(e); double go = least(a.d + 260, 900); T = {e.x + a.x * go, e.y + a.y * go}; if (!world::wrap) T = {clamp(T.x, 20, W - 20), clamp(T.y, 20, H - 20)};
    e.state = Aiming; e.st = 0.95 * game.tele() / game.fireRate; sfx("tachyonAim");
  } else if (e.state == Aiming) { slowDown(e, 12.6, dt); if (e.st <= 0) { e.state = Dash; e.st = 0.75; sfx("tachyonDash"); if (game.inView(e.x, e.y)) seen(e, "dash"); } }
  else {
    double dx = world::dx(T.x - e.x), dy = world::dy(T.y - e.y), d = len(dx, dy), sp = 1350; if (!d) d = 1; if (d < sp * dt || e.st <= 0) { e.state = Rest; e.st = rnd(0.7, 1.3); e.vx = dx / d * 120; e.vy = dy / d * 120; return; }
    e.vx = dx / d * sp; e.vy = dy / d * sp; move(e, dt, false); if (rnd() < 0.8) fx::spawn(e.x, e.y, 0, 0, 0.35, 6, e.col);
  }
}
void neutrino(Enemy& e, double dt) { // straight through the arena; only the green flavour is solid
  auto& N = e.own<Neutrino>(); e.state = int(std::fmod(e.t * 0.85 + e.ph, 3)); e.ghost = e.state != 0; e.col = FLAVOURS[e.state]; double k = pace(e); e.x += e.vx * dt * k; e.y += e.vy * dt * k;
  if ((N.wait -= dt) <= 0) { N.wait = 0.03; if (N.n == 20) { std::copy(N.trail + 2, N.trail + 20, N.trail); N.n = 18; } N.trail[N.n++] = float(e.x); N.trail[N.n++] = float(e.y); }
  if (world::wrap) { e.x = world::inX(e.x); e.y = world::inY(e.y); } if (world::wrap ? e.t > 7 : e.x < -80 || e.x > W + 80 || e.y < -80 || e.y > H + 80) { e.noBox = true; game.kill(e, "escape", true); }
}
void splitNeutron(Enemy& e) { // n -> p e
  if (e.state) return; e.state = 1; words(e.x, e.y - 24, "n → p e⁻ ν̄", Hue::chalk, 13, 1); seen(e, "decay"); double a = rnd(TAU), c = std::cos(a), s = std::sin(a);
  if (Enemy* p = game.add("proton", e.x + c * 16, e.y + s * 16)) { p->vx = c * 170; p->vy = s * 170; p->hp = std::ceil(p->hp * 0.6); } if (Enemy* q = game.add("electron", e.x - c * 16, e.y - s * 16)) { q->vx = -c * 260; q->vy = -s * 260; }
  fx::burst(e.x, e.y, 16, 200, {Hue::chalk, Hue::coral, Hue::amber}, {.life = 0.45});
}
void alpha(Enemy& e, double dt) { // tunnels: a ghost marks where it will come out, then it is there and fires
  auto& A = e.own<Alpha>(); e.st -= dt; A.spin += dt * 1.4;
  if (!e.state) {
    steer(e, game.target.x, game.target.y, 58 * pace(e), 1, dt); move(e, dt); if (e.st > 0) return; double a = rnd(TAU), d = rnd(230, 330); auto& b = world::box; A.x = game.target.x + std::cos(a) * d; A.y = game.target.y + std::sin(a) * d;
    if (world::wrap) { A.x = world::inX(A.x); A.y = world::inY(A.y); } else { A.x = clamp(A.x, b.x0 + 60, b.x1 - 60); A.y = clamp(A.y, 60, H - 60); } e.state = 1; e.st = e.st0 = 0.8 * game.tele() / std::sqrt(game.fireRate); sfx("tachyonAim");
  } else {
    slowDown(e, 12.6, dt); move(e, dt); if (e.st > 0) return; fx::burst(e.x, e.y, 14, 160, Hue::gold, {.life = 0.35}); e.x = A.x; e.y = A.y; e.vx = e.vy = 0; e.flash = 0.1; fx::ring(e.x, e.y, 6, 70, 0.35, Hue::gold, 3); words(e.x, e.y - 28, "tunnelled", Hue::gold, 11, 0.7); seen(e, "tunnel");
    Vec p = firePos(e); volley::ring(p.x, p.y, 8, 150, {.hue = Hue::gold, .r = 6.5}, rnd(TAU)); volley::aimed(p.x, p.y, game.target.x, game.target.y, 250, {.hue = Hue::amber, .shape = Long}); sfx("eshot"); e.state = 0; e.st = rnd(2.2, 3.2) / game.fireRate;
  }
}
void virtualPair(Enemy& e, double dt) { // they fly apart, come back and annihilate. Without its partner, one becomes real
  Enemy* p = e.other.get(); if (!p || p->dead) { e.kind = kind("electron"); e.col = Hue::amber; e.score = 50; e.mass = e.kind->mass; e.kind->init(e, {}); words(e.x, e.y - 16, "now real", Hue::white); learned("enemy:virtual", "real"); return; }
  if (e.t > 1.1) { double dx = world::dx(p->x - e.x), dy = world::dy(p->y - e.y), d = len(dx, dy); if (!d) d = 1; e.vx += dx / d * 520 * dt; e.vy += dy / d * 520 * dt; if (d < 16 && e.id < p->id) { game.annihilate((e.x + p->x) / 2, (e.y + p->y) / 2, 80, 3, true); game.kill(e, "annihilate", true); game.kill(*p, "annihilate", true); return; } }
  else slowDown(e, 1.2, dt); move(e, dt);
}
}
bool kinds::repairing(Enemy& e) { return e.kind == kind("logical") && e.own<Logical>().fix > 0; }
void kinds::particles() {
  auto& el = edit("electron"); el.init = [](Enemy& e, const Extra&) { e.spd = rnd(150, 185); };
  el.draw = [](Enemy& e, Canvas& c, double x, double y) { at(c, x, y, e.t * 2 + e.ph, 1, [&] { fainter(c, 0.75, [&] { oval(c, 0, 0, 13, 5.5, 0, PAL[e.col], 1.6); }); spot(c, std::cos(e.t * 9) * 13, std::sin(e.t * 9) * 5.5, 2.2, WHITE); }); spot(c, x, y, 5.5, PAL[e.col]); };

  edit("proton").draw = [](Enemy& e, Canvas& c, double x, double y) { circle(c, x, y, 15, PAL[e.col], 2.6); fainter(c, 0.18, [&] { spot(c, x, y, 15, PAL[e.col]); }); for (int k = 0; k < 3; k++) { double a = e.t * 2.2 + k * TAU / 3; spot(c, x + std::cos(a) * 7, y + std::sin(a) * 7, 3.6, PAL[k == 2 ? Hue::violet : Hue::orange]); } };

  // a quantum error-correcting code: it repairs one error at a time, so the shots of a single cat do nothing. Two cats (or drones), or a fold, get through
  auto& lo = edit("logical"); lo.tick = [](Enemy& e, double dt) { auto& q = e.own<Logical>(); q.fix = most(0, q.fix - dt); q.gap += ((twoAtOnce() ? 1 : 0) - q.gap) * damp(9, dt); };
  lo.armour = [](Enemy& e, double dmg, double x, double y) {
    if (twoAtOnce()) { seen(e, "two"); return dmg; } auto& q = e.own<Logical>(); if (q.fix <= 0) fx::text(e.x, e.y - 30, "corrected", Hue::chalk, {.size = 13, .life = 0.8, .serif = true});
    if (q.fix < 0.5) q.fix = 0.9; seen(e, "fixed"); fx::sparks(x, y, 2, 120, Hue::chalk, 0, TAU, 0.2); return 0.0;
  };
  lo.draw = [](Enemy& e, Canvas& c, double x, double y) { // three qubits that check each other, in a shell that is closed to one cat and opens for two
    auto& q = e.own<Logical>(); double g = q.gap, a = e.t * 0.7; Rgb col = PAL[e.col]; Vec p[3]; for (int k = 0; k < 3; k++) p[k] = {x + std::cos(a + k * TAU / 3) * 8.5, y + std::sin(a + k * TAU / 3) * 8.5};
    fainter(c, 0.7, [&] { c.strokeStyle = col; c.lineWidth = 1.6; c.beginPath(); c.poly({p[0], p[1], p[2]}); c.stroke(); }); for (auto& d : p) spot(c, d.x, d.y, 4.2, g > 0.5 ? WHITE : col);
    fainter(c, 1 - 0.35 * g, [&] { for (int k = 0; k < 3; k++) { double m = -a * 0.6 + k * TAU / 3, h = PI / 3 - 0.55 * g; arc(c, x, y, 18 + 3 * g, m - h, m + h, q.fix > 0.5 ? WHITE : col, 3.4 - 1.6 * g); } });
  };

  auto& mu = edit("muon"); mu.pose = [](Enemy& e, double dt) { e.life = (e.life <= 0 ? 7 : e.life) - dt; e.st0 = 7; }; mu.init = [](Enemy& e, const Extra&) { e.life = e.st0 = rnd(5.5, 7.5); };
  mu.tick = [](Enemy& e, double dt) { decays(e, dt, [](Enemy& e) { seen(e, "decay"); volley::ring(e.x, e.y, 8, 190, {.hue = Hue::orange, .r = 6.5}, rnd(TAU)); words(e.x, e.y - 18, "μ⁻ → e⁻ ν̄ ν", Hue::orange, 12, 0.9); }); };
  mu.draw = [](Enemy& e, Canvas& c, double x, double y) {
    at(c, x, y, std::atan2(e.vy, e.vx), 1, [&] { c.fillStyle = PAL[e.col]; c.beginPath(); c.poly({{14, 0}, {0, 7}, {-10, 0}, {0, -7}}); c.fill(); });
    double f = clamp(e.life / e.st0, 0, 1); arc(c, x, y, 17, -PI / 2, -PI / 2 + f * TAU, f < 0.3 && std::sin(e.t * 30) > 0 ? WHITE : PAL[Hue::yellow], 2);
  };

  auto& ta = edit("tachyon"); ta.pose = [](Enemy& e, double) { e.vx = std::cos(e.t * 0.8); e.vy = std::sin(e.t * 0.8); }; ta.init = [](Enemy& e, const Extra&) { e.st = rnd(0.4, 1.2); e.own<Tachyon>() = {e.x, e.y}; }; ta.update = tachyon; ta.mirrored = [](Enemy& e) { auto& T = e.own<Tachyon>(); T.x = W - T.x; };
  ta.draw = [](Enemy& e, Canvas& c, double x, double y) {
    auto& T = e.own<Tachyon>(); double tx = x + world::dx(T.x - e.x), ty = y + world::dy(T.y - e.y);
    if (e.state == Aiming) { warn::line(c, x, y, tx, ty, PAL[Hue::pink], 0.55); fainter(c, 0.35 + 0.25 * std::sin(e.t * 25), [&] { circle(c, tx, ty, 13, PAL[e.col], 2); }); }
    at(c, x, y, e.state == Rest ? std::atan2(e.vy, e.vx) : std::atan2(ty - y, tx - x), 1, [&] { c.strokeStyle = PAL[e.col]; c.lineWidth = 3; c.join = Join::Round; c.beginPath(); c.poly({{-10, -10}, {8, 0}, {-10, 10}}, false); c.poly({{-2, -10}, {14, 0}, {-2, 10}}, false); c.stroke(); });
  };

  auto& qu = edit("quark"); qu.init = [](Enemy& e, const Extra& o) { static const int RGB[] = {Hue::red, Hue::green, Hue::blue}; e.rides = o.body; e.col = RGB[o.slot % 3]; };
  qu.update = [](Enemy& e, double dt) {
    Body* T = e.rides.get(); if (!T) { move(e, dt); return; } double a = T->a + T->way * e.slot * TAU / 3, r = 34 + 6 * std::sin(game.t * 3 + e.slot), nx = T->x + std::cos(a) * r, ny = T->y + std::sin(a) * r, k = 1 / most(dt, 1e-4);
    e.vx = world::dx(nx - e.x) * k; e.vy = world::dy(ny - e.y) * k; e.x = world::wrap ? world::inX(nx) : nx; e.y = world::wrap ? world::inY(ny) : ny;
  };
  qu.draw = [](Enemy& e, Canvas& c, double x, double y) { spot(c, x, y, 8.5, PAL[e.col]); spot(c, x - 2.5, y - 2.5, 2.6, ink(WHITE, 0.85)); };
  qu.onDeath = [](Enemy& e) {
    if (!e.rides || e.zombie) return; auto& T = static_cast<Triad&>(*e.rides); T.members[e.slot].clear(); T.regen[e.slot] = 2.8; for (auto& m : T.members) if (m) return;
    if (T.regen[0] > 0 && T.regen[1] > 0 && T.regen[2] > 0) game.addScore(300, T.x, T.y - 20, "colour neutral"); T.done = true;
  };

  auto& po = edit("positron"); po.onDeath = [](Enemy& e) { game.annihilate(e.x, e.y, 120, 5); seen(e, "annihilate"); };
  po.draw = [](Enemy& e, Canvas& c, double x, double y) { circle(c, x, y, 10 * (1 + 0.12 * std::sin(e.t * 12)), PAL[e.col], 2.4); line(c, x - 5, y, x + 5, y, WHITE, 2.6); line(c, x, y - 5, x, y + 5, WHITE, 2.6); };

  auto& nu = edit("neutrino"); nu.pose = [](Enemy& e, double) { e.state = int(e.t * 0.8) % 3; e.ghost = e.state != 0; e.col = FLAVOURS[e.state]; e.own<Neutrino>().n = 0; }; nu.init = [](Enemy& e, const Extra& o) { e.ph = rnd(3); double a = o.angle < 1e8 ? o.angle : std::atan2(game.target.y - e.y, game.target.x - e.x) + rnd(-0.12, 0.12); e.vx = std::cos(a) * 420; e.vy = std::sin(a) * 420; }; nu.update = neutrino; nu.mirrored = [](Enemy& e) { auto& N = e.own<Neutrino>(); for (int k = 0; k < N.n; k += 2) N.trail[k] = float(W - N.trail[k]); };
  nu.draw = [](Enemy& e, Canvas& c, double x, double y) {
    static const char* NAMES[] = {"νₑ", "ν_μ", "ν_τ"}; auto& N = e.own<Neutrino>(); bool real = !e.ghost; Rgb col = PAL[e.col];
    if (N.n > 2 && !world::wrap) fainter(c, 0.5, [&] { c.strokeStyle = col; c.lineWidth = real ? 2.4 : 1.4; c.beginPath(); c.moveTo(N.trail[0] + x - e.x, N.trail[1] + y - e.y); for (int k = 2; k < N.n; k += 2) c.lineTo(N.trail[k] + x - e.x, N.trail[k + 1] + y - e.y); c.lineTo(x, y); c.stroke(); });
    if (real) { spot(c, x, y, 7, col); spot(c, x, y, 3, WHITE); } else fainter(c, 0.55, [&] { c.setLineDash({3, 4}); circle(c, x, y, 8, col, 1.6); c.setLineDash({}); });
    word(c, NAMES[e.state], x, y - 14, {Type::TextItalic, 12}, col);
  };

  auto& ne = edit("neutron"); ne.pose = [](Enemy& e, double) { e.life = 9; }; ne.init = [](Enemy& e, const Extra&) { e.life = rnd(14, 18); }; ne.tick = [](Enemy& e, double dt) { decays(e, dt, splitNeutron); }; ne.onDeath = splitNeutron;
  ne.draw = [](Enemy& e, Canvas& c, double x, double y) {
    c.fillStyle = c.radial(x, y, 0, x, y, 15, {{0, ink(0xece7ff, 0.55)}, {1, ink(Rgb{120, 114, 160}, 0.18)}}); c.dot(x, y, 15); circle(c, x, y, 15, hex(0xcfcbe6), 2.2); static const int Q[] = {Hue::blue, Hue::green, Hue::red}; for (int k = 0; k < 3; k++) { double a = -e.t * 1.6 + k * TAU / 3; spot(c, x + std::cos(a) * 6.5, y + std::sin(a) * 6.5, 3.2, PAL[Q[k]]); }
    if (e.life < 5) arc(c, x, y, 21, -PI / 2, -PI / 2 + TAU * clamp(e.life / 5, 0, 1), std::sin(e.t * 26) > 0 ? WHITE : PAL[Hue::dim], 2);
  };

  auto& al = edit("alpha"); al.pose = [](Enemy& e, double dt) { e.own<Alpha>().spin += dt * 1.4; }; al.init = [](Enemy& e, const Extra&) { e.st = rnd(1.2, 2); e.own<Alpha>() = {e.x, e.y, rnd(TAU)}; }; al.update = alpha; al.mirrored = [](Enemy& e) { auto& A = e.own<Alpha>(); A.x = W - A.x; };
  al.draw = [](Enemy& e, Canvas& c, double x, double y) {
    auto& A = e.own<Alpha>(); Rgb gold = PAL[Hue::gold]; if (e.state) { double k = 1 - clamp(e.st / e.st0, 0, 1), gx = x + world::dx(A.x - e.x), gy = y + world::dy(A.y - e.y); warn::line(c, x, y, gx, gy, gold, 0.45); warn::ring(c, gx, gy, 18, gold, 0.45); circle(c, gx, gy, 40 - 22 * k, ink(gold, 0.9), 2); }
    circle(c, x, y, 17, ink(gold, 0.5), 1.5); for (int k = 0; k < 4; k++) { double a = A.spin + k * PI / 2; spot(c, x + std::cos(a) * 6, y + std::sin(a) * 6, 6, k % 2 ? hex(0xcfcbe6) : PAL[Hue::coral]); } spot(c, x - 3, y - 3, 2, ink(WHITE, 0.75));
  };

  auto& vi = edit("virtual"); vi.init = [](Enemy& e, const Extra& o) { e.col = o.anti ? Hue::violet : Hue::white; double a = o.angle < 1e8 ? o.angle : 0; e.vx = std::cos(a) * 150; e.vy = std::sin(a) * 150; e.noDrop = true; }; vi.update = virtualPair;
  vi.draw = [](Enemy& e, Canvas& c, double x, double y) { warn::ring(c, x, y, 8, PAL[e.col], 1, {3, 3}); spot(c, x, y, 3.5, PAL[e.col]); Enemy* p = e.other.get(); if (p && !p->dead && e.id < p->id) line(c, x, y, x + world::dx(p->x - e.x), y + world::dy(p->y - e.y), ink(WHITE, 0.25), 1); };
}

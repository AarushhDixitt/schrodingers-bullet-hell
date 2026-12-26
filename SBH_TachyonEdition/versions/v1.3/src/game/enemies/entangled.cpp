// Pairs whose fates are linked, and two elites made of the same idea. What a link does to the partner is in game/fight.cpp.
// (Real entanglement doesn't work like that: it ties the results of measurements together, it never carries an influence.
// The lab notes say so.)
#include "game/enemies/kinds.h"

using namespace enemies; using namespace pen; using namespace kinds;
namespace {
struct Bell { double angle, cycle, glow; }; struct Cooper { double hit[2], spin, repel, next; int side; }; struct Titan { double spin, slam; bool made; };

void mirror(Enemy& e, double dt) { // two that always sit opposite each other around a drifting centre
  if (e.stunT > 0) { e.stunT -= dt; e.vx = e.vy = 0; return; } Body* M = e.rides.get(); Enemy* p = e.link.get();
  if (!M || !p || p->dead) { if (!e.state) { e.state = 1; e.rides.reset(); words(e.x, e.y - 22, "decorrelated", Hue::cyan); seen(e, "alone"); } chase(e, 165, 2, dt); }
  else {
    if (!e.slot || p->stunT > 0) { steer(*M, game.target.x, game.target.y, 72 * pace(e), 1.2, dt); M->x = clamp(M->x + M->vx * dt, 160, W - 160); M->y = clamp(M->y + M->vy * dt, 160, H - 160); M->a += M->way * dt * 1.1; }
    double a = M->a + e.slot * PI, k = damp(10, dt), ox = e.x, oy = e.y, q = 1 / most(dt, 1e-4); e.x += (M->x + std::cos(a) * 150 - e.x) * k; e.y += (M->y + std::sin(a) * 150 - e.y) * k; e.vx = (e.x - ox) * q; e.vy = (e.y - oy) * q;
  }
  if (due(e, e.fire, dt, 2, 2.6)) { aim(e, 230, {.hue = Hue::cyan, .r = 6.5}, 2, 0.2); sfx("eshot"); }
}
void bellFire(Enemy& e, bool fan, double twist) { // both halves of a Bell pair fire the same pattern, mirrored
  if (fan) volley::fan(e.x, e.y, std::atan2(world::dy(game.target.y - e.y), world::dx(game.target.x - e.x)) + twist * 0.35, 5, 0.64, 210, {.hue = Hue::pink, .r = 6.5}); else volley::ring(e.x, e.y, gaps(12), 168, {.hue = Hue::magenta, .r = 6.5}, twist * 2);
  e.own<Bell>().glow = 0.3; fx::ring(e.x, e.y, 8, 40, 0.25, Hue::pink, 2);
}
void bell(Enemy& e, double dt) {
  auto& B = e.own<Bell>(); Enemy* p = e.link && !e.link->dead ? e.link.get() : nullptr; bool leads = !e.slot || !p; if (leads) B.angle += dt * 0.35; else B.angle = p->own<Bell>().angle + PI; steer(e, game.target.x + std::cos(B.angle) * 420, game.target.y + std::sin(B.angle) * 420, 260 * pace(e), 2.4, dt); move(e, dt);
  B.glow = most(0, B.glow - dt); if (!leads || (B.cycle -= dt) > 0) return; B.cycle = 2.6 / game.fireRate; bool fan = chance(0.5); double twist = rnd(-0.6, 0.6); bellFire(e, fan, twist); if (p) { bellFire(*p, fan, -twist); seen(e, "sync"); } sfx("bossShot");
}
Vec half(Enemy& e, int k) { double a = e.own<Cooper>().spin + k * PI; return {e.x + std::cos(a) * 80, e.y + std::sin(a) * 80}; }
struct Meissner : Field { Meissner() { parts = Acc; } void acc(Enemy* me, double x, double y, Kind k, Vec& o, double) override { if (k != Kind::Shot || me->own<Cooper>().repel <= 0) return; double dx = world::dx(x - me->x), dy = world::dy(y - me->y), d = len(dx, dy); if (d < 190 && d > 0) { o.x += dx / d * 26000; o.y += dy / d * 26000; } } } meissner; // sometimes it throws your shots out
}
void kinds::entangled() {
  auto& tw = edit("twin"); tw.pose = [](Enemy& e, double) { e.face = 1; }; tw.init = [](Enemy& e, const Extra& o) { e.spd = rnd(95, 115); e.face = o.side < 0 ? -1 : 1; e.fire = rnd(1.4, 2.8); };
  tw.update = [](Enemy& e, double dt) { steer(e, game.target.x, game.target.y, e.spd * pace(e), 1.8, dt); if (Enemy* p = e.link.get(); p && !p->dead) { double dx = world::dx(e.x - p->x), dy = world::dy(e.y - p->y), d = len(dx, dy); if (!d) d = 1; double k = (110 - d) * 2.4 * dt / d; e.vx += dx * k; e.vy += dy * k; } move(e, dt); if (due(e, e.fire, dt, 2.2, 3)) { aim(e, 220, {.hue = Hue::gold, .r = 6.5}); sfx("eshot"); } };
  tw.draw = [](Enemy& e, Canvas& c, double x, double y) { circle(c, x, y, 12, PAL[e.col], 2.4); fainter(c, 0.22, [&] { spot(c, x, y, 12, PAL[e.col]); }); double s = e.face; at(c, x, y, std::sin(e.t * 3) * 0.25, 1, [&] { c.strokeStyle = WHITE; c.lineWidth = 2.2; c.cap = Cap::Round; c.beginPath(); c.poly({{0, 7 * s}, {0, -7 * s}}, false); c.poly({{-4, -3 * s}, {0, -7 * s}, {4, -3 * s}}, false); c.stroke(); }); }; // one spin up, one down

  auto& sh = edit("shade"); sh.init = [](Enemy& e, const Extra&) { e.fire = rnd(2, 3); };
  sh.armour = [](Enemy& e, double, double x, double y) { fx::sparks(x, y, 2, 120, Hue::violet, 0, TAU, 0.2); if (rnd() < 0.05) words(x, y - 16, "unharmed", Hue::dim, 11, 0.6); seen(e, "immune"); return 0.0; };
  sh.tick = [](Enemy& e, double dt) { if (due(e, e.fire, dt, 2.6, 3.4)) { volley::ring(e.x, e.y, gaps(10), 150, {.hue = Hue::violet}, rnd(TAU)); sfx("eshot"); } };
  sh.draw = [](Enemy& e, Canvas& c, double x, double y) { Rgb col = PAL[Hue::violet]; halo(c, Hue::violet, x, y, 90, 0.4 * c.alpha); spot(c, x, y, 27, hex(0x140c26)); circle(c, x, y, 28, ink(col, 0.85), 2.5); for (int k = 0; k < 6; k++) { double a = e.t * 0.9 + k * TAU / 6; arc(c, x, y, 34 + 4 * std::sin(e.t * 3 + k), a, a + 0.6, ink(col, 0.5), 2); } Aim u = toCat(e); for (int s : {-1, 1}) spot(c, x + u.x * 9 - u.y * 8 * s, y + u.y * 9 + u.x * 8 * s, 3.4, hex(0xe6d8ff)); };

  auto& an = edit("anchor"); an.init = [](Enemy& e, const Extra& o) { e.orb = chance(0.5) ? 1 : -1; if (o.tough) e.hp = e.maxHp = std::ceil(e.maxHp * 3.4); };
  an.draw = [](Enemy& e, Canvas& c, double x, double y) { at(c, x, y, e.t * 2.2, 1, [&] { c.fillStyle = PAL[e.col]; c.beginPath(); c.poly({{0, -12}, {8, 0}, {0, 12}, {-8, 0}}); c.fill(); }); circle(c, x, y, e.tough ? 20 : 16, ink(PAL[Hue::gold], 0.4 + 0.3 * std::sin(e.t * 6)), 1.5); if (e.tough) circle(c, x, y, 24, ink(PAL[Hue::violet], 0.6), 1.5); };

  auto& mi = edit("mirror"); mi.init = [](Enemy& e, const Extra& o) { e.rides = o.body; e.fire = rnd(1.2, 2) + e.slot * 0.9; }; mi.update = mirror; mi.mirrored = [](Enemy& e) { if (e.rides && !e.slot) { e.rides->x = W - e.rides->x; e.rides->vx = -e.rides->vx; e.rides->a = PI - e.rides->a; e.rides->way = -e.rides->way; } };
  mi.draw = [](Enemy& e, Canvas& c, double x, double y) { double a = (e.rides ? e.rides->a : e.t) + (e.slot ? PI : 0); circle(c, x, y, 13, PAL[e.col], 2.2); c.fillStyle = PAL[e.col]; c.beginPath(); c.arc(x, y, 13, a - PI / 2, a + PI / 2); c.closePath(); c.fill(); if (e.stunT > 0) warn::ring(c, x, y, 19, PAL[Hue::cyan], 0.8, {3, 3}, 1.5); };

  auto& be = edit("bellpair"); be.init = [](Enemy& e, const Extra& o) { e.own<Bell>() = {o.angle < 1e8 ? o.angle : 0, 2.2, 0}; }; be.update = bell;
  be.draw = [](Enemy& e, Canvas& c, double x, double y) {
    Enemy& lead = !e.slot || !e.link || e.link->dead ? e : *e.link.get(); double cyc = lead.own<Bell>().cycle, soon = cyc < 0.5 ? 1 - cyc / 0.5 : 0; halo(c, Hue::pink, x, y, 50, (0.3 + 0.5 * most(soon, e.own<Bell>().glow * 3)) * c.alpha); circle(c, x, y, 14, PAL[e.col], 2.4);
    at(c, x, y, e.t * (e.slot ? -1.5 : 1.5), 1, [&] { for (int k = 0; k < 3; k++) { c.rotate(TAU / 3); c.seg(4, 0, 13, 0); } }); spot(c, x, y, 4, WHITE); if (soon) warn::ring(c, x, y, 14 + 26 * (1 - soon), PAL[Hue::pink], 0.3 + 0.6 * soon, {4, 4}, 2);
  };

  // A Cooper pair: a shot on one half does nothing unless the other half is hit within a third of a second
  auto& co = edit("cooper"); co.pose = [](Enemy& e, double dt) { auto& C = e.own<Cooper>(); C.hit[0] = C.hit[1] = -9; C.spin += dt * 1.1; }; co.field = &meissner; co.init = [](Enemy& e, const Extra&) { auto& C = e.own<Cooper>(); C.hit[0] = C.hit[1] = -9; C.next = 6; e.fire = 1.5; eliteSays(e, {"…"}); };
  co.tick = [](Enemy& e, double dt) {
    auto& C = e.own<Cooper>(); C.spin += dt * 1.1; if (due(e, e.fire, dt, 0.75, 0.75)) { C.side ^= 1; Vec h = half(e, C.side); volley::aimed(h.x, h.y, game.target.x, game.target.y, 230, {.hue = C.side ? Hue::cyan : Hue::ice}, 2, 0.25); }
    if ((C.next -= dt) <= 0) { C.repel = 2.2; C.next = rnd(7, 9); game.say(e, "Meissner effect.", 1.2); seen(e, "meissner"); } C.repel = most(0, C.repel - dt);
  };
  co.shield = [](Enemy& e, double x, double y, double dmg) {
    auto& C = e.own<Cooper>(); for (int k = 0; k < 2; k++) { Vec h = half(e, k); if (world::dist2(x, y, h.x, h.y) >= 900) continue; C.hit[k] = game.t;
      if (game.t - C.hit[1 - k] < 0.35) { game.damage(e, dmg * 2, x, y); seen(e, "pair"); if (rnd() < 0.15) words(x, y - 14, "pair broken", Hue::cyan, 11, 0.5); } else { fx::sparks(x, y, 2, 140, Hue::cyan, 0, TAU, 0.2); if (rnd() < 0.08) words(x, y - 14, "zero resistance", Hue::dim, 10, 0.5); } return true; } return false;
  };
  co.draw = [](Enemy& e, Canvas& c, double x, double y) {
    auto& C = e.own<Cooper>(); Vec h[2] = {half(e, 0), half(e, 1)}; double ox = x - e.x, oy = y - e.y; c.strokeStyle = ink(PAL[Hue::cyan], 0.6); c.lineWidth = 2; gluon(c, h[0].x + ox, h[0].y + oy, h[1].x - h[0].x, h[1].y - h[0].y, e.t);
    for (int k = 0; k < 2; k++) { bool lit = game.t - C.hit[k] < 0.35; double hx = h[k].x + ox, hy = h[k].y + oy; halo(c, Hue::cyan, hx, hy, 72, (lit ? 0.9 : 0.35) * c.alpha); spot(c, hx, hy, 19, lit ? WHITE : PAL[Hue::cyan]); word(c, k ? "↓" : "↑", hx, hy + 7, {Type::HudBold, 20.5}, hex(0x0c0a18)); } if (C.repel > 0) warn::ring(c, x, y, 190, PAL[Hue::cyan], 0.6, {4, 6}, 2);
  };

  // Wear it down, or find its Anchor and cut the thread
  auto& ti = edit("titan"); ti.pose = [](Enemy& e, double dt) { e.own<Titan>().spin += dt * 0.9; }; ti.init = [](Enemy& e, const Extra&) { e.own<Titan>().slam = 4; e.fire = 1; eliteSays(e, {"We are one.", "Find my other half. I dare you.", "…"}); };
  ti.armour = [](Enemy& e, double dmg, double x, double y) { if (!e.link || e.link->dead) return dmg; if (rnd() < 0.04) words(x, y - 16, "anchored", Hue::violet, 11, 0.6); return dmg * 0.25; };
  ti.tick = [](Enemy& e, double dt) {
    auto& T = e.own<Titan>(); if (!T.made) { T.made = true; Vec p = game.farPoint(560, 120); Extra o; o.tough = true; tie(&e, game.add("anchor", p.x, p.y, o)); } T.spin += dt * 0.9;
    if (due(e, e.fire, dt, 0.13, 0.13)) for (int s = 0; s < 2; s++) { double a = T.spin + s * PI, c = std::cos(a), n = std::sin(a); volley::fire(e.x + c * 44, e.y + n * 44, c * 190, n * 190, {.hue = s ? Hue::violet : Hue::gold, .r = 6.5}); }
    if (due(e, T.slam, dt, 4.5, 5.5)) { volley::ring(e.x, e.y, gaps(24), 150, {.hue = Hue::violet, .r = 8}, rnd(TAU)); fx::ring(e.x, e.y, 30, 260, 0.5, Hue::violet, 4); cam.shake(0.15); sfx("bossShot"); }
  };
  ti.draw = [](Enemy& e, Canvas& c, double x, double y) { Rgb col = PAL[Hue::violet]; halo(c, Hue::violet, x, y, 150, 0.45 * c.alpha); for (int s = 0; s < 2; s++) { double a = e.own<Titan>().spin + s * PI; spot(c, x + std::cos(a) * 44, y + std::sin(a) * 44, 12, PAL[s ? Hue::violet : Hue::gold]); } spot(c, x, y, 34, hex(0x2a1850)); circle(c, x, y, 34, col, 3); word(c, "Ψ", x, y + 1, {Type::TextBoldItalic, 34}, hex(0xe6d8ff), Base::Middle); if (e.link && !e.link->dead) { c.setLineDash({5, 7}); circle(c, x, y, 52, ink(col, 0.35 + 0.2 * std::sin(e.t * 5)), 2); c.setLineDash({}); } };
}

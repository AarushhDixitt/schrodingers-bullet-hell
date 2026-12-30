#include "game/bosses/demon.h"
#include "core/rng.h"
#include "look/pen.h"
#include "look/sprites.h"
#include "look/theme.h"

namespace {
const Rgb HOT = hex(0xc93027), COLD = hex(0x246fc4), DARK_HOT = hex(0x8c1b2c), DARK_COLD = hex(0x174689), LINE = hex(0xd8b49e), INK = hex(0x140a1c), TONGUE = hex(0xe0567c);
Rgb dark(int half) { return half < 0 ? DARK_HOT : DARK_COLD; }
Paint skin(Canvas& c, double w) { return c.linear(-w, 0, w, 0, {{0, HOT}, {0.46, hex(0x8f2036)}, {0.54, hex(0x1d428c)}, {1, COLD}}); } // half hot, half cold
template <class F> void outlined(Canvas& c, double w, Rgb col, double edge, Rgb edgeCol, F path) { for (int k : {0, 1}) { c.strokeStyle = k ? col : edgeCol; c.lineWidth = k ? w : w + edge; c.beginPath(); path(); c.stroke(); } }
void filled(Canvas& c) { c.fill(); c.stroke(); }
}

DemonPuppet::DemonPuppet(double y) : y(y), t(rnd(9)) {
  const Vec rest[PARTS] = {{26, 0}, {40, 74}, {0, -60}, {76, 34}, {-6, 122}, {8, 138}}; for (int i = 0; i < PARTS; i++) { p[i].x = rest[i].x; p[i].y = y + rest[i].y; }
}

// ----- how it moves -----
void DemonPuppet::step(double dt, double to, double cx, double cy, Mode m, double dx) {
  if (dt <= 0) return; if (std::abs(to - y) > 300) { for (auto& o : p) o.y += to - y; y = to; } // carried off: don't stretch across the arena
  if (mode == Dizzy && m != Dizzy) twirlT = 0.5;                  // awake again, and showing off
  for (int i = 0; i < PARTS; i++) if (i != HandA) p[i].x -= clamp(dx * 0.6, -4, 4); // a sliding wall drags it along
  mode = m; int n = std::clamp(int(std::ceil(dt * 120 - 1e-6)), 1, 12); double from = y; for (int i = 1; i <= n; i++) tick(least(dt / n, 1 / 60.0), from + (to - from) * i / n, cx, cy);
}
void DemonPuppet::tick(double dt, double to, double cx, double cy) {
  t += dt; int want = cx >= 0 ? 1 : -1; vy += ((to - y) / dt - vy) * damp(6, dt); y = to; side += (want - side) * damp(7, dt); Pose q = mode == Dizzy ? hang() : climb(dt); bool aims = mode == Aims;
  roll += (q.roll - roll) * damp(12, dt); slide += (q.slide - slide) * damp(9, dt); recoil = most(0, recoil - dt * 5);
  if (aims) { double x = p[Head].x + want * 10, h = p[Head].y + 44, a = std::atan2(cy - h, cx - x), r = 62 - recoil * 20; q.at[HandB] = {x + std::cos(a) * r, h + std::sin(a) * r}; q.fork = a + PI / 2; if ((jab -= dt) <= 0) { jab = 0.34; recoil = 1; } }
  if (twirl > 0) twirl = most(0, twirl - dt * (mode == Work ? 0.85 : 2.4)); else if (mode == Work && (twirlT -= dt) <= 0) { twirl = 1; twirlT = rnd(5, 9); }
  const double pull[PARTS] = {340, 230, 2400, aims ? 700.0 : 190.0, q.loose ? 90.0 : 1500.0, q.loose ? 80.0 : 1100.0};
  for (int i = 0; i < PARTS; i++) { Point& o = p[i]; double k = pull[i], c = 1.24 * std::sqrt(k); o.vx += ((q.at[i].x - o.x) * k - o.vx * c) * dt; o.vy += ((q.at[i].y - o.y) * k - o.vy * c) * dt; o.x += o.vx * dt; o.y += o.vy * dt; }
  forkV += (angDiff(fork, q.fork) * (aims ? 420 : 130) - forkV * (aims ? 28 : 12)) * dt; fork += forkV * dt;
  tailV += ((clamp(-p[Hip].vx * 0.0052, -1.5, 1.5) - tail) * 60 - tailV * 6) * dt; tail += tailV * dt; lift += (clamp(-p[Hip].vy * 0.004, -0.9, 0.9) - lift) * damp(3.6, dt);
  double dx = cx - p[Head].x, dy = cy - p[Head].y, l = len(dx, dy), s = damp(7, dt); if (!l) l = 1; lookX += (dx / l - lookX) * s; lookY += (dy / l - lookY) * s;
  if ((blinkT -= dt) <= 0) blinkT = rnd(1.4, 4.4); blink = blinkT < 0.13 ? std::abs(blinkT / 0.065 - 1) : 1; squash += (clamp(p[Head].vy * 0.0011, -0.2, 0.2) - squash) * damp(15, dt);
}
DemonPuppet::Pose DemonPuppet::hang() const { // from one hand, swinging a little, every part a bit later than the one above it
  const double A = 0.2, w = 2, gy = y - 60, now = A * std::sin(t * w); const int d = catSide(); auto at = [&](double r, double late) { double a = A * std::sin((t - late) * w) + side * 0.12; return Vec{std::sin(a) * r, gy + std::cos(a) * r}; };
  Vec h = at(74, 0), hand = at(158, 0.3), f1 = at(212, 0.34), f2 = at(206, 0.42); return {{{h.x + d * 6, h.y}, at(150, 0.14), {0, gy}, {hand.x + d * 34, hand.y}, {f1.x - 12, f1.y}, {f2.x + 13, f2.y}}, PI * 0.94 * d + now, d * 0.18 - now, 0, true};
}
DemonPuppet::Pose DemonPuppet::climb(double dt) {
  double v = clamp(vy / 130, -1.5, 1.5), run = clamp(-v, 0, 1), fall = clamp(v, 0, 1), idle = 1 - most(run, fall), s = side; cycle += dt * (3 + run * 15);
  double st = std::sin(cycle) * run, b = std::sin(t * 2.6) * idle, peek = std::sin(t * 0.9) > 0.55 && mode != Aims ? idle : 0;
  return {{{s * (26 + b * 5 - fall * 12) * (1 - peek * 1.9), y + b * 4 - run * 5 + std::abs(st) * 7 + fall * 7}, {s * (40 + b * 4 - fall * 16) + st * 6 - s * peek * 34, y + 74 - run * 10 - fall * 14 + b * 2},
           {0, y - 60 + st * 22 - fall * 26 + b * 2}, {s * (76 + fall * 12), y + 34 - fall * 52 + b * 6 + st * 8}, {-6, y + 122 - st * 17 - fall * 26}, {8, y + 138 + st * 17 - fall * 26}},
          s * (0.22 + fall * 0.6 + b * 0.07) + st * 0.25, s * (0.1 + b * 0.05) - s * peek * 0.45 + st * 0.1, fall, false};
}
bool DemonPuppet::on(double x, double y) const {
  Vec h = p[Head], b = p[Hip], f = {(p[FootA].x + p[FootB].x) / 2, (p[FootA].y + p[FootB].y) / 2};
  auto near = [&](Vec a, Vec e, double r) { double dx = e.x - a.x, dy = e.y - a.y, l = dx * dx + dy * dy, k = l ? clamp(((x - a.x) * dx + (y - a.y) * dy) / l, 0, 1) : 0; return sq(x - a.x - dx * k) + sq(y - a.y - dy * k) < r * r; };
  return near(h, h, 46) || near(h, b, 29) || near(b, f, 22);
}

// ----- how it is drawn: rubber arms and legs, a round head -----
void DemonPuppet::hose(Canvas& c, Vec a, Vec b, double length, double bend, double w, Rgb col) const { // bends when there is slack, gets thinner when there is none
  double dx = b.x - a.x, dy = b.y - a.y, d = len(dx, dy); if (!d) d = 1; double h = std::sqrt(most(0, length * length - d * d)) * 0.62 * bend;
  outlined(c, w * clamp(length / d, 0.72, 1), col, 5, LINE, [&] { c.moveTo(a.x, a.y); c.quadraticCurveTo((a.x + b.x) / 2 - dy / d * h, (a.y + b.y) / 2 + dx / d * h, b.x, b.y); });
}
void DemonPuppet::drawFist(Canvas& c, Vec o, int half, bool onPole) const {
  c.fillStyle = dark(half); c.strokeStyle = LINE; c.lineWidth = 2.5; c.beginPath(); if (onPole) c.roundRect(o.x - 14, o.y - 9, 28, 18, 9); else { c.arc(o.x, o.y, 9.5); c.closePath(); } filled(c);
  if (onPole) { c.lineWidth = 1.7; for (int k : {-5, 2}) c.seg(o.x + k, o.y - 6, o.x + k, o.y + 5); } // fingers
}
void DemonPuppet::drawTail(Canvas& c, int d) const {
  bool diz = mode == Dizzy; Vec pts[15]; pts[0] = p[Hip]; double a = PI / 2 + d * (diz ? 0.3 : -0.95);
  for (int k = 1; k < 15; k++) { double u = k / 14.0; a += d * (diz ? 0.02 : 0.02 + u * 0.27) + std::sin(t * 4.2 - k * 0.55) * (diz ? 0.035 : 0.075) + tail * 0.09 * (1 - u * 0.4) + lift * d * 0.09; pts[k] = {pts[k - 1].x + std::cos(a) * 10.5, pts[k - 1].y + std::sin(a) * 10.5}; }
  for (int in : {0, 1}) { c.strokeStyle = in ? dark(d) : LINE; for (int k = 1; k < 15; k++) { c.lineWidth = 8.5 - k * 0.32 + (in ? 0 : 5); c.seg(pts[k - 1].x, pts[k - 1].y, pts[k].x, pts[k].y); } }
  pen::at(c, pts[14].x, pts[14].y, a + PI / 2, 1, [&] { c.fillStyle = dark(d); c.strokeStyle = LINE; c.lineWidth = 2.5; c.beginPath(); c.moveTo(0, -20); c.quadraticCurveTo(5, -6, 14, 5); c.quadraticCurveTo(0, 1, -14, 5); c.quadraticCurveTo(-5, -6, 0, -20); c.closePath(); filled(c); });
}
void DemonPuppet::drawFork(Canvas& c) const { // a Ψ. A twirl is three turns
  Rgb col = hex(mode == Aims ? 0xffeab0 : mode == Dizzy ? 0x7f78a0 : 0xf2b832); pen::at(c, p[HandB].x, p[HandB].y, fork + catSide() * TAU * 3 * (1 - smoothstep(0, 1, twirl)), 1, [&] {
    if (mode == Aims) halo(c, Hue::orange, 0, -74, 46 + recoil * 18, 0.4 + recoil * 0.3);
    outlined(c, 4.8, col, 4.2, INK, [&] { c.moveTo(0, 60); c.lineTo(0, -80); c.moveTo(-18, -78); c.bezierCurveTo(-20, -54, -11, -48, 0, -48); c.bezierCurveTo(11, -48, 20, -54, 18, -78); });
    c.fillStyle = col; for (int k : {-18, 0, 18}) { c.beginPath(); c.poly({{double(k), k ? -97.0 : -101.0}, {k + 7.5, -77}, {k - 7.5, -77}}); c.fill(); }
  });
}
void DemonPuppet::draw(Canvas& c) const {
  Vec h = p[Head], b = p[Hip]; double turn = std::atan2(b.x - h.x, b.y - h.y), ax = std::sin(turn), ay = std::cos(turn); int cat = catSide();
  auto shoulder = [&](int k) { return Vec{h.x + ax * 44 + ay * k * 19, h.y + ay * 44 - ax * k * 19}; }; c.save(); c.cap = Cap::Round; c.join = Join::Round; drawTail(c, -cat);
  int first = p[FootA].x < p[FootB].x ? -1 : 1; for (int i : {0, 1}) { // legs, and hooves that turn with them
    Vec f = p[i ? FootB : FootA]; int k = i ? -first : first; hose(c, {b.x + ay * k * 12, b.y - ax * k * 12}, f, 74, -k, 11, dark(k));
    pen::at(c, f.x, f.y, (std::atan2(f.y - b.y, f.x - b.x) - PI / 2) * 0.7, 1, [&] { c.fillStyle = hex(k < 0 ? 0x4c1c2d : 0x1c2f5e); c.strokeStyle = LINE; c.lineWidth = 2.5; c.beginPath(); c.ellipse(k * 5, 2, 15, 9); c.closePath(); filled(c); });
  }
  hose(c, shoulder(-cat), p[HandA], 118, -cat, 10, dark(-cat));
  pen::at(c, (h.x + b.x) / 2 + ax * 16, (h.y + b.y) / 2 + ay * 16, -turn, 1, [&] { // the trunk, a bean that breathes
    double l = most(1, len(b.x - h.x, b.y - h.y)), hl = l / 2 - 2, w = 25 * clamp(74 / l, 0.85, 1.2) + std::sin(t * 2.6) * 0.8; c.fillStyle = skin(c, w); c.strokeStyle = LINE; c.lineWidth = 2.8;
    c.beginPath(); c.moveTo(-w * 0.72, -hl); c.bezierCurveTo(-w * 1.25, -hl * 0.2, -w * 1.05, hl + 4, 0, hl + 4); c.bezierCurveTo(w * 1.05, hl + 4, w * 1.25, -hl * 0.2, w * 0.72, -hl); c.closePath(); filled(c);
    c.strokeStyle = ink(WHITE, 0.3); c.lineWidth = 2; c.beginPath(); for (int q : {0, 10, 20}) { c.moveTo(-8, q - 4); c.quadraticCurveTo(0, q + 1, 8, q - 4); } c.stroke();
  });
  drawFist(c, p[HandA], -cat, true); drawFork(c); hose(c, shoulder(cat), p[HandB], 68, cat * (mode == Aims ? 0.6 : 1), 10, dark(cat)); drawFist(c, p[HandB], cat, false); drawHead(c); c.restore();
}
void DemonPuppet::drawHead(Canvas& c) const {
  bool diz = mode == Dizzy, aims = mode == Aims; double turn = lookX * 5; const Point& h = p[Head]; c.save(); c.translate(h.x, h.y); c.rotate(roll + (diz ? 0 : std::sin(t * 1.7) * 0.03)); c.scale(1 - squash * 0.6, 1 + squash);
  for (int d : {-1, 1}) { c.fillStyle = hex(d < 0 ? 0x4c1422 : 0x142a54); c.strokeStyle = LINE; c.lineWidth = 2.5; c.beginPath(); c.moveTo(d * 11, -35); c.quadraticCurveTo(d * 24, -52, d * 36 - h.vx * 0.006, -66); c.quadraticCurveTo(d * 40, -42, d * 30, -25); c.closePath(); filled(c); } // horns
  c.fillStyle = skin(c, 40); c.dot(0, 0, 40); pen::circle(c, 0, 0, 40, LINE, 2.8); c.fillStyle = ink(WHITE, 0.13); c.beginPath(); c.ellipse(-15, -23, 13, 6, -0.6); c.fill();
  for (int d : {-1, 1}) {
    double ex = d * 14.5 + turn, ey = -8 + lookY * 3, open = diz ? 1 : blink, big = 1 + slide * 0.22; c.fillStyle = hex(0xd9d3e6); c.strokeStyle = INK; c.lineWidth = 1.6; c.beginPath(); c.ellipse(ex, ey, 10 * big, most(1.2, 12 * open * big)); c.closePath(); filled(c);
    if (diz) { c.lineWidth = 2; c.beginPath(); for (int k = 0; k < 18; k++) { double a = k * 0.7 + t * 9 * d, r = k * 0.47, x = ex + std::cos(a) * r, y = ey + std::sin(a) * r; if (k) c.lineTo(x, y); else c.moveTo(x, y); } c.stroke(); continue; }
    if (open > 0.35) { pen::spot(c, ex + lookX * 4.4, ey + lookY * 5, 5.4 - slide * 1.2, INK); pen::spot(c, ex + lookX * 4.4 - 1.6, ey + lookY * 5 - 1.8, 1.5, WHITE); }
    double up = -20 - slide * 7 + (aims ? 4 : 0), sl = aims ? 7 : 2.5 - slide * 5; c.lineWidth = 4; c.beginPath(); c.moveTo(ex - d * 9, ey + up + 8 + sl * 0.6 - (aims ? 0 : 2)); c.quadraticCurveTo(ex, ey + up + 3, ex + d * 10, ey + up + 6 - sl); c.stroke(); // brow
  }
  double mx = turn * 0.8, my = 9; c.fillStyle = INK; c.strokeStyle = INK; c.lineWidth = 2.6; c.beginPath();
  if (diz) { c.moveTo(mx - 15, my + 9); for (int k = 0; k <= 10; k++) c.lineTo(mx - 15 + k * 3, my + 10 + std::sin(k * 1.3 + t * 5) * 2.4); c.stroke(); c.fillStyle = TONGUE; c.beginPath(); c.roundRect(mx + 1, my + 9, 10, 15 + std::sin(t * 3) * 1.5, 5); filled(c); c.restore(); return; }
  double o = 9 + slide * 13 + (aims ? 5 * recoil : 0); auto mouth = [&] { c.beginPath(); c.moveTo(mx - 20, my); c.quadraticCurveTo(mx, my + 8, mx + 20, my); c.bezierCurveTo(mx + 16, my + 8 + o, mx - 16, my + 8 + o, mx - 20, my); c.closePath(); }; // the grin opens on the way down
  mouth(); filled(c); if (slide > 0.3) { c.save(); mouth(); c.clip(); c.fillStyle = TONGUE; c.beginPath(); c.ellipse(mx, my + 7 + o * 0.85, 10, 6); c.fill(); c.restore(); }
  c.fillStyle = hex(0xefeaf6); for (int k = -2; k <= 2; k++) { double x = mx + k * 6.4, yy = my + 4.2 - std::abs(k) * 1.2; c.beginPath(); c.poly({{x - 2.9, yy}, {x + 2.9, yy}, {x, yy + 5.6}}); c.fill(); } c.restore();
}

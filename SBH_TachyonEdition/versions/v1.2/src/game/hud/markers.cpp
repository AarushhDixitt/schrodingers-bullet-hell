// What sticks to things in the arena: the health of elites, speech bubbles, arrows to whatever is off the screen, the odds
// beside your cats, the crosshair, and the thumb sticks on a touch screen.
#include "game/boss.h"
#include "game/hud/hud.h"
#include "meta/mods.h"
#include "platform/input.h"
#include "space/holes.h"

namespace hud {
static Vec pointOf(double x, double y) { return cam.toPoint(cam.nearX(x), cam.nearY(y)); }

void markers(Canvas& c) {
  for (Enemy* e : game.enemies.list()) {
    if (!e->elite || e->dead) continue; Vec p = pointOf(e->x, e->y); double w = 110, y = p.y - (e->gridR ? e->gridR : e->r) * cam.zoom / screen.rs - 22; if (p.x < -80 || p.x > screen.w + 80 || y < -40 || y > screen.h + 40) continue;
    string name = upper(e->kind->name); c.font = label(10.5, true); c.spacing = 1.2; c.align = Align::Center; Vec d = c.inward(most(w + 4, c.measureText(name)), p.x, y - 7); p.x += d.x; y += d.y; c.spacing = 0; // close to the edge of the screen: name and bar move in together
    c.fillStyle = ink(tint::glass, 0.8); c.fillRect(p.x - w / 2 - 2, y - 2, w + 4, 9); c.fillStyle = PAL[Hue::gold]; c.fillRect(p.x - w / 2, y, w * clamp(e->hp / e->maxHp, 0, 1), 5); text(c, name, p.x, y - 7, label(10.5, true), tint::gold, Align::Center, 1.2);
  }
  holes::labels(c);
}
void speech(Canvas& c) {
  for (auto& s : game.speech) {
    if (s.who && !s.who->dead) { s.x = s.who->x; s.y = s.who->y; } Vec p = pointOf(s.x, s.y); double f = s.t / s.length, x = p.x, y = p.y - 34 * most(0.8, cam.zoom / screen.rs); c.font = serif(15); double w = c.measureText(s.text) + 18, side = most(0, screen.w / 2 - w / 2 - 6); x = clamp(x, screen.w / 2 - side, screen.w / 2 + side) + p.x - clamp(p.x, 0, screen.w);
    c.alpha = f < 0.1 ? f / 0.1 : f > 0.85 ? (1 - f) / 0.15 : 1; c.fillStyle = ink(Rgb{244, 240, 255}, 0.95); c.beginPath(); c.roundRect(x - w / 2, y - 14, w, 26, 9); c.fill(); c.beginPath(); c.poly({{x - 6, y + 11}, {x + 2, y + 21}, {x + 6, y + 11}}); c.fill();
    c.base = Base::Middle; c.align = Align::Center; c.fillStyle = hex(0x1e1838); c.fillText(s.text, x, y); c.base = Base::Line;
  }
  c.alpha = 1;
}
void offscreen(Canvas& c) {
  double m = 22, cx = at.w / 2, cy = at.h / 2;
  for (Enemy* e : game.enemies.list()) {
    if (e->dead || (e->kind && e->kind->hideArrow)) continue; Vec p = pointOf(e->x, e->y); p = p * (1 / at.size); if (p.x > -10 && p.x < at.w + 10 && p.y > -10 && p.y < at.h + 10) continue;
    bool big = e->boss != nullptr; int special = e->kind ? e->kind->arrow : -1; double dx = p.x - cx, dy = p.y - cy, edge = m + (big ? 18 : 0), k = least((cx - edge) / most(std::abs(dx), 1e-6), (cy - edge) / most(std::abs(dy), 1e-6)), a = std::atan2(dy, dx), x = cx + dx * k, y = cy + dy * k;
    double s = big ? 20 + 3 * std::sin(game.now * 7) : special >= 0 ? 9 + 2 * std::sin(game.now * 6) : 6; c.save(); c.translate(x, y); c.rotate(a);
    if (big) { c.fillStyle = tint::red; c.strokeStyle = hex(0x0c0a18); c.lineWidth = 3; c.beginPath(); c.poly({{s, 0}, {-s * 0.8, -s * 0.75}, {-s * 0.35, 0}, {-s * 0.8, s * 0.75}}); c.stroke(); c.fill(); }
    else { c.alpha = special >= 0 ? 0.95 : 0.6; c.fillStyle = PAL[special >= 0 ? special : e->col]; c.beginPath(); c.poly({{s, 0}, {-s * 0.8, -s * 0.7}, {-s * 0.8, s * 0.7}}); c.fill(); }
    c.restore(); if (!big) continue; // the boss also gets its name and health on a plate beside the arrow
    string t = e->boss->name + str(" · %.0f%%", std::ceil(100 * clamp(e->hp / e->maxHp, 0, 1))); c.font = label(11, true); double w = c.measureText(t) + 14, lx = clamp(x - std::cos(a) * 34 - w / 2, 8, at.w - w - 8), ly = clamp(y - std::sin(a) * 30 - 10, 8, at.h - 28);
    c.fillStyle = ink(tint::plate, 0.88); c.fillRect(lx, ly, w, 20); c.fillStyle = tint::red; c.fillRect(lx, ly, 2, 20); text(c, t, lx + 8, ly + 14, label(11, true), tint::chalk);
  }
}
void danger(Canvas& c) { // when a bullet is close: what a hit right now would cost
  Player& P = player; if (P.dead || P.meas) return; bool fated = run::is("sd") && !P.fate.empty(); double near = fated && P.safeT > 0 && P.safeT < 5 && !P.fated() ? 1 : clamp(P.danger * 1.6, 0, 1); if (near < 0.08) return;
  Vec p = pointOf(P.x, P.y); int n = P.n(); double y = p.y - cfg.spread[P.splits] * cam.zoom / screen.rs - 34, odds = 1.0 / std::max(1, n); c.alpha = near; c.base = Base::Middle;
  if (fated) { bool ok = P.fated(); text(c, ok ? string("SAFE") : "NEEDS " + upper(Player::fateText(P.fate[0])), p.x, y, label(13, true), ok ? risk::ok : risk::bad, Align::Center, 1.2); }
  else text(c, n == 1 ? string("HIT = DEAD") : "P(dead) " + fmtFrac(odds), p.x, y, label(n == 1 ? 12 : 13, true), odds >= 0.5 ? risk::bad : odds >= 0.2 ? risk::low : risk::ok, Align::Center, 1.2);
  c.base = Base::Line; c.alpha = 1;
}
void reticle(Canvas& c) { // the ring around the crosshair has one piece for every cat
  double x = input::mouse.x, y = input::mouse.y, t = game.now; int n = player.n(), show = std::min(n, 64); c.lineWidth = 2;
  for (int k = 0; k < show; k++) { c.strokeStyle = PAL[Player::hue(player.cats[size_t(k)])]; c.beginPath(); c.arc(x, y, 11, double(k) / n * TAU + t, double(k + 1) / n * TAU + t - (n > 1 ? 0.12 : 0)); c.stroke(); }
  c.strokeStyle = ink(tint::chalk, 0.9); c.lineWidth = 1.5; c.beginPath(); for (int k = 0; k < 4; k++) { double a = k * PI / 2; c.moveTo(x + std::cos(a) * 15, y + std::sin(a) * 15); c.lineTo(x + std::cos(a) * 21, y + std::sin(a) * 21); } c.stroke(); c.fillStyle = WHITE; c.fillRect(x - 1, y - 1, 2, 2);
}
void sticks(Canvas& c) {
  for (auto* s : {&input::moveStick, &input::aimStick}) { if (!s->on) continue; double dx = s->x - s->ox, dy = s->y - s->oy, d = len(dx, dy), k = d > 58 ? 58 / d : 1; c.strokeStyle = ink(tint::chalk, 0.3); c.lineWidth = 1.5; c.ring(s->ox, s->oy, 58); c.fillStyle = ink(PAL[s == &input::aimStick ? Hue::hud2 : Hue::hud], 0.45); c.dot(s->ox + dx * k, s->oy + dy * k, 24); }
}
}

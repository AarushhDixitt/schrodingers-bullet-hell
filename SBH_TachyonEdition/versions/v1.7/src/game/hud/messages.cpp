// The middle of the screen: news on a dark plate, the card before a wave, the moment the dice decide, and 3, 2, 1.
#include "game/hud/hud.h"
#include "meta/settings.h"
#include "platform/input.h"

namespace hud {
static double widest(Canvas& c, const vector<string>& L, Font f, double spacing = 0) { double w = 0; c.font = f; c.spacing = spacing; for (auto& l : L) w = most(w, c.measureText(l)); c.spacing = 0; return w; }
static void lines(Canvas& c, const vector<string>& L, double x, double y, double step) { for (size_t i = 0; i < L.size(); i++) c.fillText(L[i], x, y + double(i) * step); }

void banner(Canvas& c) {
  auto& b = *announce::now; double W0 = at.w, H0 = at.h; bool phone = at.small; Font tf = label(phone ? 14.5 : 27, true), sf = serif(phone ? 13 : 17.5); double gap = phone ? 2 : 3, step = phone ? 18 : 23, a = b.t < 0.15 ? b.t / 0.15 : b.t > b.length - 0.35 ? most(0, (b.length - b.t) / 0.35) : 1;
  auto L = b.sub.empty() ? vector<string>{} : wrap(c, b.sub, least(600, W0 - 48), sf); if (L.size() > size_t(phone ? 2 : 3)) L.resize(phone ? 2 : 3);
  double w = least(W0 - 24, most(widest(c, {b.title}, tf, gap), widest(c, L, sf)) + (phone ? 32 : 48)), h = (phone ? 44 : 54) + double(L.size()) * step, y = H0 * (H0 < 520 ? 0.4 : 0.34), x = W0 / 2 - w / 2, top = phone ? 28 : 34; Rgb col = b.prio >= 5 ? tint::red : b.prio >= 4 ? tint::pink : PAL[Hue::hud];
  c.alpha = a * 0.9; c.fillStyle = ink(tint::plate, 0.86); c.fillRect(x, y - top, w, h); c.alpha = a; c.fillStyle = ink(col, 0.9); c.fillRect(x, y - top, w, 2);
  c.shadowInk = ink(col, 0.55); c.shadowBlur = 14; text(c, b.title, W0 / 2, y, tf, tint::chalk, Align::Center, gap); c.shadowBlur = 0; c.font = sf; c.fillStyle = tint::pale; lines(c, L, W0 / 2, y + (phone ? 22 : 28), step); c.alpha = 1;
}

double cardAlpha() { auto& a = *announce::now; double f = a.t / a.length; return f < 0.08 ? f / 0.08 : a.t > a.length - CARD_FADE ? most(0, (a.length - a.t) / CARD_FADE) : 1; }
static double fit(Canvas& c, const string& name, double size, double width, size_t most) { while (size > 17 && wrap(c, name, width, hand(size)).size() > most) size *= 0.94; return size; } // a long name gets smaller until it fits
static void experiment(Canvas& c, Announcement& d, double a) { // a new chapter: aim and method, set out like a lab sheet, and what somebody once said
  double W0 = at.w, H0 = at.h, mid = W0 / 2, wide = W0 - 48; bool phone = at.small, flat = H0 < 520; double y = H0 * (flat ? 0.16 : 0.24); c.alpha = a; Font tf = label(phone ? 11 : 13, true); auto tag = wrapTag(c, d.tag, W0 - 40, tf, 5);
  c.font = tf; c.fillStyle = tint::gold; c.align = Align::Center; c.spacing = 5; lines(c, tag, mid, y - double(tag.size() - 1) * 16, 16); c.spacing = 0;
  double size = fit(c, d.title, least(phone ? 24 : 56, W0 / 15, H0 / 9), wide, flat ? 1 : 2); c.shadowInk = ink(PAL[Hue::hud], 0.45); c.shadowBlur = 24; int n = paragraph(c, d.title, mid, y + size + 12, wide, size * 1.05, hand(size), tint::chalk); c.shadowBlur = 0; double yy = y + size + 12 + (n - 1) * size * 1.05;
  double step = phone ? 19 : 23; if (!d.sub.empty()) { yy += phone ? 28 : 34; yy += (paragraph(c, d.sub, mid, yy, least(640, wide), step, serif(phone ? 13.5 : 17.5), tint::soft) - 1) * step; }
  double w = least(620, flat ? W0 - 256 : wide), x = mid - w / 2; Font bf = serif(phone ? 13 : 16.5); double n1 = double(wrap(c, d.aim, w - 78, bf).size()), n2 = double(wrap(c, d.method, w - 78, bf).size()), h = (n1 + n2) * 21 + 34;
  c.alpha = a * 0.9; c.fillStyle = ink(tint::glass, 0.78); c.fillRect(x - 14, yy + 14, w + 28, h); c.strokeStyle = ink(PAL[Hue::hud2], 0.35); c.lineWidth = 1; c.strokeRect(x - 13.5, yy + 14.5, w + 27, h - 1); c.alpha = a;
  auto row = [&](const char* name, const string& s, double ry) { text(c, name, x, ry, label(10.5, true), tint::gold, Align::Left, 1.6); paragraph(c, s, x + 78, ry, w - 78, 21, bf, tint::chalk, Align::Left); }; row("AIM", d.aim, yy + 36); row("METHOD", d.method, yy + 42 + n1 * 21);
  double ey = yy + h + 44; if (!d.saying.empty() && H0 >= 420) { double ew = least(560, wide); Font q = serif(phone ? 12.5 : 16); string s = "“" + d.saying + "”"; double k = double(wrap(c, s, ew, q).size()); if (ey + k * 21 + 34 < H0 - 24) { c.alpha = a * 0.92; paragraph(c, s, mid, ey, ew, 21, q, tint::soft); text(c, "— " + d.author, mid + ew / 2, ey + k * 21 + 4, serif(phone ? 12.5 : 14), tint::dim, Align::Right); ey += k * 21 + 34; } }
  if (d.t > 0.8) { c.alpha = a * (0.55 + 0.3 * std::sin(game.now * 4)); text(c, input::touch ? "TAP TO BEGIN" : "PRESS ANY KEY TO BEGIN", mid, least(H0 - 30, ey), label(10.5, true), tint::dim, Align::Center, 2.4); } c.alpha = 1;
}
void card(Canvas& c) { // a wave: three short lines on a plate, then out of the way
  auto& d = *announce::now; double a = cardAlpha(); if (d.experiment) { experiment(c, d, a); return; }
  double W0 = at.w, H0 = at.h, mid = W0 / 2, wide = W0 - 48; bool phone = at.small, flat = H0 < 520; double y0 = H0 * (flat ? 0.22 : 0.3), room = W0 - (flat ? 256 : 80), size = fit(c, d.title, least(phone ? 22 : 46, W0 / 15, H0 / 10), wide, 2); Font lf = serif(phone ? 13.5 : 18), gf = label(phone ? 10.5 : 12, true); Rgb col = d.boss ? tint::pink : tint::gold;
  auto tag = wrapTag(c, d.tag, room, gf, 3), name = wrap(c, d.title, wide, hand(size)), sub = d.sub.empty() ? vector<string>{} : wrap(c, d.sub, least(620, room), lf); if (name.size() > 2) name.resize(2); if (sub.size() > 4) sub.resize(4);
  double extra = double(tag.size() - 1) * 16, y = y0 + extra, w = least(W0 - 24, most(most(widest(c, name, hand(size)), widest(c, sub, lf)), most(widest(c, tag, gf, 3), 260)) + 56), h = 57 + extra + double(name.size()) * size * 1.05 + double(sub.size()) * 24;
  c.alpha = a * 0.88; c.fillStyle = ink(tint::plate, 0.86); c.fillRect(mid - w / 2, y0 - 30, w, h); c.alpha = a; c.fillStyle = col; c.fillRect(mid - w / 2, y0 - 30, w, 2); c.font = gf; c.spacing = 3; c.align = Align::Center; lines(c, tag, mid, y0 - 6, 16); c.spacing = 0;
  c.shadowInk = d.boss ? ink(tint::pink, 0.55) : ink(PAL[Hue::hud], 0.45); c.shadowBlur = 20; c.font = hand(size); c.fillStyle = tint::chalk; double ny = y + size * 0.95 + 5; lines(c, name, mid, ny, size * 1.05); c.shadowBlur = 0; c.font = lf; c.fillStyle = tint::pale; lines(c, sub, mid, ny + double(name.size() - 1) * size * 1.05 + 30, 24); c.alpha = 1;
}

void countdown(Canvas& c) { // by the cat: a ring closes on it, so that you find it again
  constexpr double BEAT = 0.65; double k = game.countdown / BEAT, n = std::ceil(k), f = n - k, far = at.h < 520 ? 66 : 92, size = at.h < 520 ? 56 : 84; Vec p = cam.toPoint(cam.nearX(player.x), cam.nearY(player.y)) * (1 / at.size); double x = clamp(p.x, 60, at.w - 60), low = p.y + far + size * 0.8, y = low < at.h - 16 ? low : p.y - far - 8;
  c.save(); c.strokeStyle = tint::gold; c.lineWidth = 2; c.alpha = 0.75; c.ring(x, p.y, 34 + (far - 34) * k / 3); c.alpha = least(1, f * 8, (1 - f) * 5); c.translate(x, y); if (settings.flashes) c.scale(1.2 - 0.2 * easeOut(least(1, f * 2.2)));
  c.font = {Type::HandBold, size}; c.align = Align::Center; c.join = Join::Round; c.lineWidth = 10; c.strokeStyle = ink(tint::glass, 0.85); string s = std::to_string(int(n)); c.strokeText(s, 0, 0); c.shadowInk = tint::gold; c.shadowBlur = 18; c.fillStyle = tint::gold; c.fillText(s, 0, 0); c.restore();
}

// The world nearly stops, and the odds appear right beside the cat that was touched. A needle swings and settles.
void measurement(Canvas& c) {
  auto& m = *player.meas; double f = clamp(m.t / m.length, 0, 1); bool fixed = !m.decided.empty(), hit = m.what == Measurement::Hit, all = m.what == Measurement::Full; auto r = [](double a, double b) { return a + (b - a) * rnd(); };
  if (m.needle < 0) m.needle = all ? (std::floor(rnd() * m.n) + r(0.25, 0.75)) / m.n : m.out ? 1 - m.p + m.p * r(0.2, 0.8) : (1 - m.p) * r(0.15, 0.85);
  double k = fixed ? 1 : clamp(m.t / (m.length * 0.55), 0, 1), u = clamp(m.needle + std::cos(k * PI * 5.5) * (1 - easeOut(k)) * 0.45, 0, 1); Vec p = cam.toPoint(cam.nearX(m.x), cam.nearY(m.y)); double bw = least(220, screen.w - 40), bh = 10, x = clamp(p.x - bw / 2, 16, screen.w - bw - 16), y = clamp(p.y - 92, 70, screen.h - 120); bool bad = hit && m.p >= 0.5;
  c.alpha = f < 0.06 ? f / 0.06 : f > 0.86 ? (1 - f) / 0.14 : 1; c.fillStyle = ink(tint::glass, 0.82); c.fillRect(x - 12, y - 44, bw + 24, bh + 78); c.strokeStyle = bad ? ink(risk::bad, 0.9) : ink(Rgb{58, 49, 102}); c.lineWidth = bad ? 2 : 1; c.strokeRect(x - 11.5, y - 43.5, bw + 23, bh + 77);
  text(c, hit ? string(fixed ? "ALREADY DECIDED" : "P(DEAD)") : all ? string("DECOHERENCE") : "OBSERVED · P(" + (m.yes.empty() ? "HERE" : m.yes) + ")", x, y - 28, label(9.5, true), tint::dim, Align::Left, 1.6);
  if (fixed) text(c, "needed " + m.decided, m.out ? x : x + bw, y - 13, label(12, true), m.out ? risk::bad : risk::ok, m.out ? Align::Left : Align::Right); else text(c, all ? str("1 of %d", m.n) : fmtFrac(m.p), x + bw, y - 10, label(24, true), bad ? risk::bad : !hit || m.p >= 0.2 ? risk::low : risk::ok, Align::Right);
  if (all) for (int i = 0; i < m.n; i++) { c.fillStyle = PAL[i * PHASE_N / m.n % PHASE_N]; c.fillRect(x + i * bw / m.n + 0.5, y, bw / m.n - 1, bh); } else { double w0 = bw * (1 - m.p); c.fillStyle = risk::ok; c.fillRect(x, y, w0, bh); c.fillStyle = hit ? risk::bad : risk::low; c.fillRect(x + w0, y, bw - w0, bh); }
  double nx = x + u * bw; c.fillStyle = WHITE; c.beginPath(); c.poly({{nx, y - 2}, {nx - 6, y - 9}, {nx + 6, y - 9}}); c.fill(); c.fillRect(nx - 1, y - 2, 2, bh + 5);
  if (k >= 1) { string s = m.yes; for (char& q : s) q = char(std::tolower(q)); text(c, hit ? string(m.out ? "DEAD" : "ALIVE") : all ? string("One cat left") : (m.out ? "Found " : "Not ") + s, x + bw / 2, y + bh + 24, serif(20, true), hit ? (m.out ? risk::bad : risk::ok) : all ? PAL[m.hue] : risk::low, Align::Center); }
  c.strokeStyle = ink(tint::chalk, 0.35); c.lineWidth = 1; c.seg(clamp(p.x, x, x + bw), y + bh + 34, p.x, p.y - 12); c.alpha = 1;
}
}

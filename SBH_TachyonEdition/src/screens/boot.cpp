// The start of the program: a gold box drops in and shakes, its flaps fold open, a cat in two states rises out of it, and
// then it is measured. The two become one, a ring spreads, and the title page appears behind it. A key or a tap skips the wait.
//
// Nothing is stored between two pictures: every part asks "how far am I at this moment?", with the same times and curves as
// the web version's style sheet. The box is drawn in a square of 200 x 200 units.
#include "screens/screens.h"
#include "meta/settings.h"
#include "page/style.h"
#include "sound/sound.h"

namespace screens::boot {
bool on = false; static double t = 0, measured = -1; static bool hurry = false; static int frames = 0, heard = 0;
static constexpr double WAIT = 1.7, FADES = 1, GONE = 1.7; // seconds until it is measured by itself; after that: when it starts to fade, and when it has

// ----- time -----
struct Curve { double c[4]; double operator()(double x) const { return page::curveAt(c, x); } };
static constexpr Curve LINE{{0, 0, 1, 1}}, BOTH{{0.42, 0, 0.58, 1}}, SOFT{{0.4, 0, 0.2, 1}}, LATE{{0, 0, 0.58, 1}};
struct Key { double at, v; };
static double along(std::initializer_list<Key> keys, double x, const Curve& each = LINE) { // the value at x of a line through these points, each stretch with that curve
  const Key* a = keys.begin(); if (x <= a->at) return a->v; for (const Key* b = a + 1; b != keys.end(); a = b++) if (x < b->at) return mix(a->v, b->v, each((x - a->at) / (b->at - a->at))); return a->v;
}
static double part(double from, double length, double now) { return clamp((now - from) / length, 0, 1); } // 0 before it starts, 1 when it is done

// ----- the box -----
static const Rgb PINK = hex(0xff3fb4), CYAN = hex(0x4cf2ff), GOLD = hex(0xffcf4a);
static void shape(Canvas& c, std::initializer_list<Vec> pts, Paint fill, Ink line = {{}, 0}) { c.beginPath(); c.poly(pts); c.fillStyle = fill; c.fill(); if (line.a > 0) { c.strokeStyle = line; c.lineWidth = 1; c.stroke(); } }
// A flap turns around the edge it hangs on. Folded flat onto the picture that is a stretch and a slant along this edge
static void flap(Canvas& c, double now, bool front, bool left) {
  static constexpr double FRONT[11][2] = {{1, 0}, {1.407, 53.66}, {0.011, 64.16}, {-1.063, 62.39}, {-1.491, 57.32}, {-1.598, 52.85}, {-1.613, 51.11}, {-1.607, 51.92}, {-1.583, 53.89}, {-1.545, 55.69}, {-1.522, 56.45}},
                          BACK[11][2] = {{1, 0}, {-0.138, 6.07}, {-0.964, -11.05}, {-1.38, -28.7}, {-1.541, -38.78}, {-1.591, -43.31}, {-1.602, -44.62}, {-1.597, -44.04}, {-1.583, -42.43}, {-1.564, -40.68}, {-1.555, -39.84}}; // a tenth of the way each: how high, how slanted
  double x = part(front ? left ? 0.7 : 0.75 : left ? 0.82 : 0.86, 0.36, now) * 10; int k = std::min(9, int(x)); auto* T = front ? FRONT : BACK; double high = mix(T[k][0], T[k + 1][0], x - k), slant = mix(T[k][1], T[k + 1][1], x - k) * PI / 180 * (left ? 1 : -1), a = 22.93 * PI / 180 * (left == front ? 1 : -1);
  double ox = left ? 74 : 126, oy = front ? 119 : 97; Mat was = c.m; c.translate(ox, oy); c.rotate(a); c.scale(1, high); c.m = c.m * Mat{1, 0, std::tan(slant), 1, 0, 0}; c.rotate(-a); c.translate(-ox, -oy);
  c.join = Join::Round; Paint gold = c.linear(48, 86, 126, 130, {{0, hex(0xffe591)}, {1, hex(0xe8ae35)}}); Ink edge = ink(0x9a6812);
  if (front) left ? shape(c, {{48, 108}, {100, 130}, {126, 119}, {74, 97}}, gold, edge) : shape(c, {{100, 130}, {152, 108}, {126, 97}, {74, 119}}, gold, edge); else left ? shape(c, {{48, 108}, {100, 86}, {126, 97}, {74, 119}}, gold, edge) : shape(c, {{100, 86}, {152, 108}, {126, 119}, {74, 97}}, gold, edge);
  c.m = was;
}
static void sides(Canvas& c) { // the two sides that you see, with what is printed on them
  shape(c, {{48, 108}, {100, 130}, {100, 174}, {48, 152}}, c.linear(0, 108, 0, 174, {{0, hex(0xffd866)}, {1, hex(0xd9981f)}}), ink(0x8a5a0c, 0.5)); shape(c, {{100, 130}, {152, 108}, {152, 152}, {100, 174}}, c.linear(0, 108, 0, 174, {{0, hex(0xd4921c)}, {1, hex(0x94600f)}}), ink(0x6b4408, 0.6));
  c.join = Join::Round; c.strokeStyle = ink(0xfff3c4); c.lineWidth = 1.6; c.beginPath(); c.poly({{48, 108}, {100, 130}, {152, 108}}, false); c.stroke(); c.strokeStyle = ink(0xfff0b0, 0.55); c.lineWidth = 1; c.seg(100, 130, 100, 174);
  double slant = std::tan(22.93 * PI / 180); Mat was = c.m; c.m = c.m * Mat{1, slant, 0, 1, 60, 146}; c.font = {Type::TextItalic, 17}; c.align = Align::Left; c.base = Base::Line; c.fillStyle = ink(0x7a4d08, 0.8); c.fillText("|ψ⟩", 0, 0);
  c.m = was * Mat{1, -slant, 0, 1, 120, 140}; c.strokeStyle = ink(0x5e3b06, 0.75); c.lineWidth = 1.6; c.cap = Cap::Round; for (double x : {2, 12}) { c.beginPath(); c.moveTo(x, 14); c.lineTo(x, 3); c.moveTo(x - 4, 7); c.lineTo(x, 3); c.lineTo(x + 4, 7); c.stroke(); } c.m = was;
}
static void cat(Canvas& c, Rgb col, double x, double y, double size) { // x, y: how far from the middle, as parts of its own size
  Mat was = c.m; c.translate(100 + x * 48, 96.25 + y * 52.5); c.scale(0.75 * size); c.translate(-50, -47); c.fillStyle = col; c.beginPath(); c.moveTo(24, 82); c.quadraticCurveTo(18, 82, 18, 74); c.lineTo(18, 40); c.lineTo(24, 12); c.lineTo(40, 30); c.lineTo(60, 30); c.lineTo(76, 12); c.lineTo(82, 40); c.lineTo(82, 74); c.quadraticCurveTo(82, 82, 74, 82); c.closePath(); c.fill();
  c.fillStyle = hex(0x0c0a18); for (double e : {34, 62}) { c.beginPath(); c.roundRect(e, 46, 10, 10, 2); c.fill(); } c.m = was;
}
static Vec wobble(bool pink, double now) { // out of step with one another
  double x = now < 1 ? 0 : fract((now - 1) / (pink ? 1.9 : 1.6)); return pink ? Vec{along({{0, -0.13}, {0.3, -0.09}, {0.55, -0.16}, {0.8, -0.11}, {1, -0.13}}, x, BOTH), along({{0, 0.07}, {0.3, 0.1}, {0.55, 0.05}, {0.8, 0.04}, {1, 0.07}}, x, BOTH)} : Vec{along({{0, 0.1}, {0.25, 0.13}, {0.6, 0.07}, {0.85, 0.11}, {1, 0.1}}, x, BOTH), along({{0, -0.04}, {0.25, -0.07}, {0.6, -0.03}, {0.85, -0.01}, {1, -0.04}}, x, BOTH)};
}
static void drop(Canvas& c, double now) { // falls in, lands with a squash, then something inside shakes it
  double x = part(0, 0.52, now), y = 0, sx = 1, sy = 1, turn = 0; static constexpr Curve FALL{{0.55, 0, 1, 0.6}}, LAND{{0, 0.4, 0.4, 1}}, RISE{{0.3, 0, 0.3, 1}};
  if (x < 0.58) { double k = FALL(x / 0.58); y = mix(-0.38, 0, k); sx = sy = mix(0.94, 1, k); } else if (x < 0.72) { double k = LAND((x - 0.58) / 0.14); sx = mix(1, 1.1, k); sy = mix(1, 0.86, k); } else if (x < 0.87) { double k = RISE((x - 0.72) / 0.15); y = mix(0, -0.03, k); sx = mix(1.1, 0.97, k); sy = mix(0.86, 1.05, k); } else { double k = (x - 0.87) / 0.13; y = mix(-0.03, 0, k); sx = mix(0.97, 1, k); sy = mix(1.05, 1, k); }
  if (x >= 1) { double s = part(0.52, 0.28, now); turn = along({{0, 0}, {0.18, -5}, {0.4, 4.5}, {0.62, -3}, {0.82, 1.5}, {1, 0}}, s, BOTH); y = along({{0, 0}, {0.18, -0.02}, {0.4, 0}, {0.62, -0.01}, {0.82, 0}}, s, BOTH); }
  c.fade *= least(1, x / 0.12); c.translate(100, 174 + y * 200); c.rotate(turn * PI / 180); c.scale(sx, sy); c.translate(-100, -174);
}
static void motes(Canvas& c, double now, double left) {
  struct Mote { double x, y; Rgb col; double from; }; static const Mote ALL[] = {{39, 52, GOLD, 1.15}, {46, 50, CYAN, 1.3}, {54, 51, PINK, 1.22}, {60.5, 52.5, GOLD, 1.42}, {43, 54, hex(0xece7ff), 1.55}, {57, 54, CYAN, 1.62}, {50, 52, GOLD, 1.38}};
  for (auto& m : ALL) { if (now < m.from) continue; double x = fract((now - m.from) / 1.5), a = left * along({{0, 0}, {0.2, 1}, {1, 0}}, x, LATE), k = LATE(x), px = m.x * 2 + 1.6, py = m.y * 2 + 1.6 - 50 * k, r = 1.6 * mix(0.6, 1.1, k); if (a <= 0) continue; c.fillStyle = c.radial(px, py, r * 0.4, px, py, r + 4, {{0, ink(m.col, 0.55 * a)}, {1, ink(m.col, 0)}}); c.dot(px, py, r + 4); c.fillStyle = ink(m.col, a); c.dot(px, py, r); }
}

void draw(GpuCanvas& c) {
  if (!on) return; double w = screen.w, h = screen.h, size = least(280, least(w, h) * 0.56), m = measured < 0 ? -1 : t - measured, now = m < 0 ? t : 99; // once it is measured, the box itself has finished opening
  double away = SOFT(part(FADES, 0.65, m)); c.m = Mat(); c.scale(screen.rs); c.alpha = 1; c.blend = Blend::Over; c.fade = 1 - away; c.fillStyle = hex(0x0c0a18); c.fillRect(0, 0, w, h);
  c.save(); c.translate(w / 2, h / 2 - 10); double k = size / 200 * (1 + 0.07 * away); c.scale(k); c.translate(-100, -100 - 4 * away); double whole = c.fade;
  c.save(); drop(c, now);
  shape(c, {{48, 108}, {100, 86}, {152, 108}, {100, 130}}, hex(0x1c1206)); shape(c, {{48, 108}, {100, 86}, {100, 130}}, hex(0x3b2709)); shape(c, {{100, 86}, {152, 108}, {100, 130}}, hex(0x2a1b07));
  { double x = part(0.86, 0.7, now), a = along({{0, 0}, {0.6, 1}, {1, 0.6}}, x, {{0.2, 0.8, 0.3, 1}}), tall = 100 * mix(0.2, 1, Curve{{0.2, 0.8, 0.3, 1}}(x)); if (a > 0) shape(c, {{100 - 48, 112 - tall}, {100 + 48, 112 - tall}, {100 + 21.1, 112}, {100 - 21.1, 112}}, c.linear(0, 112, 0, 112 - tall, {{0, ink(0xffd76e, 0.38 * a)}, {1, ink(0xffd76e, 0)}})); } // the light from inside
  { double a = LATE(part(0.84, 0.5, now)), s = 1; if (m > 0.15) { double x = part(0.15, 1, m); a = along({{0, 1}, {0.55, 1}, {1, 0.85}}, x, BOTH); s = along({{0, 1}, {0.55, 1.4}, {1, 1.15}}, x, BOTH); } if (a > 0) { double r = 50.7 * s; c.fillStyle = c.radial(100, 112, 0, 100, 112, r, {{0, ink(GOLD, 0.55 * a)}, {1, ink(GOLD, 0)}}); c.dot(100, 112, r); } }
  flap(c, now, false, true); flap(c, now, false, false);
  for (bool pink : {true, false}) { // when it is measured, each glides to the middle from wherever it was
    double x = part(pink ? 0.94 : 1.01, 0.42, now), up = 0.62 * (1 - Curve{{0.2, 1.25, 0.4, 1}}(x)), a = least(1, x * 4), pop = 1; Vec p = wobble(pink, m < 0 ? t : measured); if (m >= 0) { p = p * (1 - Curve{{0.65, 0, 0.35, 1}}(part(0, 0.52, m))); a *= pink ? 1 - SOFT(part(0.16, 0.42, m)) : mix(0.82, 1, part(0.1, 0.5, m)); } else if (!pink) a *= 0.82;
    if (!pink && m > 0.44) pop = along({{0, 1}, {0.4, 1.12}, {1, 1}}, part(0.44, 0.55, m), {{0.3, 0, 0.3, 1}}); if (a <= 0) continue; double f = c.fade; c.fade *= a; cat(c, pink ? PINK : CYAN, p.x, p.y + up, pop); c.fade = f;
  }
  sides(c); flap(c, now, true, true); flap(c, now, true, false); motes(c, t, m < 0 ? 1 : 1 - part(0, 0.45, m)); c.restore(); c.fade = whole;
  if (m > 0.46) { static constexpr Curve WIDE{{0.2, 0.65, 0.3, 1}}; double x = part(0.46, 1, m), s = along({{0, 0.4}, {1, 3.6}}, x, WIDE), a = along({{0, 0}, {0.15, 0.8}, {1, 0}}, x, WIDE); c.strokeStyle = ink(0xece7ff, a); c.lineWidth = 1.5 * s; c.ring(100, 96, 19.3 * s); }
  c.restore(); c.fade = 1 - away;
  if (double a = m < 0 ? part(2.6, 0.6, t) : 0; a > 0) { c.font = {Type::MonoSemi, 11}; c.spacing = 2.6; c.align = Align::Center; c.base = Base::Top; c.fillStyle = ink(0x9a93c4, 0.75 * a); c.fillText("OPENING THE BOX…", w / 2, h / 2 + size / 2); c.spacing = 0; c.align = Align::Left; c.base = Base::Line; } // only if something takes long
  if (m > 0.42 && settings.flashes) { double a = along({{0, 0}, {0.28, 0.2}, {1, 0}}, part(0.42, 0.8, m), BOTH); if (a > 0) { c.fade = 1; c.fillStyle = ink(WHITE, a); c.fillRect(0, 0, w, h); } } c.fade = 1;
}

// ----- the parts the program asks for -----
void start() { on = true; t = 0; measured = -1; hurry = false; frames = heard = 0; }
bool covers() { return on && (measured < 0 || t - measured < FADES - 0.1) && ++frames > 6; } // the page and the demo behind it can rest. A few pictures of them first, so that everything they need is on the graphics card
void tick(double dt) {
  if (!on) return; if (frames <= 6 && measured < 0) return; t += least(dt, 0.05); // the first pictures are slow, the clock waits for them
  static constexpr std::pair<double, const char*> SOUNDS[] = {{0.3, "box-thud"}, {0.7, "box-open"}}; if (measured < 0 && heard < 2 && t >= SOUNDS[heard].first) sound::clip(SOUNDS[heard++].second, 0.15);
  if (measured < 0 && (hurry || t >= WAIT)) { measured = t; sound::music("title"); } if (measured >= 0 && t - measured > GONE) on = false;
}
bool event(const SDL_Event& e) { // everything belongs to the box until it is measured
  if (!on || measured >= 0) return false; if ((e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_FINGER_DOWN || e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) hurry = true;
  return e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_KEY_UP || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_BUTTON_UP || e.type == SDL_EVENT_FINGER_DOWN || e.type == SDL_EVENT_FINGER_UP || e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e.type == SDL_EVENT_GAMEPAD_BUTTON_UP;
}
}

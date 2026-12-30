// The Cyclotron: a particle accelerator. Its magnetic field bends every charged bullet into a circle. When it turns the
// field around its magnets quench: for a few seconds there is no field, and no armour.
#include "game/bosses/kit.h"

namespace {
constexpr double FLASH = 0.35;                                    // how long a discharge lasts

void drawDees(Canvas& c, double x, double y, double turn, double t, double k = 1, bool hurt = false) { // the two half discs a real cyclotron has, called dees
  c.save(); c.translate(x, y); c.rotate(turn); c.scale(k); halo(c, Hue::ice, 0, 0, 130, 0.25); bool swap = std::sin(t * 7) > 0;
  for (int s : {-1, 1}) { c.fillStyle = c.linear(s * 70, -60, 0, 60, {{0, hex(0x3b4a66)}, {1, hex(0x141c2c)}}); c.beginPath(); c.arc(s * 9, 0, 66, s < 0 ? PI / 2 : -PI / 2, s < 0 ? PI * 1.5 : PI / 2); c.closePath(); c.fill(); c.strokeStyle = (s > 0) == swap ? PAL[Hue::red] : hex(0x5a8cff); c.lineWidth = 3; c.stroke(); }
  pen::spot(c, 0, 0, 9, hex(hurt ? 0xffd0d8 : 0xe6f6ff)); c.restore();
}
void lightning(Canvas& c, double x0, double y0, double x1, double y1, double seed, double wild) {
  double dx = x1 - x0, dy = y1 - y0, l = len(dx, dy); if (!l) l = 1; double nx = -dy / l * 26 * wild, ny = dx / l * 26 * wild; int n = std::max(6, int(l / 40)); c.beginPath(); c.moveTo(x0, y0);
  for (int k = 1; k < n; k++) { double f = double(k) / n, j = std::fmod(std::sin(seed * 12.9898 + k * 78.233) * 43758.5453, 1) * 2 - 1; c.lineTo(x0 + dx * f + nx * j, y0 + dy * f + ny * j); } c.lineTo(x1, y1); c.stroke();
}

class Cyclotron : public Fighter {
  double B = 1, wanted = 1, turn = 0, orbit = -PI / 2, E = 0, Ea = 0, quench = 0, trapX = 0, trapY = 0; // the magnetic field, and an electric one (how strong, which way)
  struct Arc { double x, y, t, seed; bool on = false; }; vector<Arc> arcs;                        // discharges

  bool think(double dt) override {
    quench = most(0, quench - dt); B += ((quench > 0 ? 0 : wanted * (phase >= 2 ? 1.25 : 1)) - B) * damp(quench > 0 ? 5 : 2.4, dt); turn += dt * (B < 0 ? -0.7 : 0.7);
    if (phase >= 3) { orbit += dt * 0.4; glide(W / 2 + std::cos(orbit) * 440, H / 2 + std::sin(orbit) * 300, 1.3, dt); } else glide(W / 2 + std::sin(b.t * 0.21) * 220, H / 2 + std::cos(b.t * 0.17) * 110, 1.3, dt);
    double soon = 0.75 * tele(); std::erase_if(arcs, [&](Arc& a) { a.t += dt; if (a.t <= soon) return false; if (!a.on) { a.on = true; sfx("zap"); cam.shake(0.12); } game.beam(b.x, b.y, std::atan2(a.y - b.y, a.x - b.x), len(a.x - b.x, a.y - b.y), 9, name); return a.t > soon + FLASH; });
    return true;
  }

 public:
  Cyclotron(Enemy& e) : Fighter(e, "cyclotron") {
    parts = Acc | Rot; glows = false; b.y = H / 2;
    move("spiral").fire = [this](double) { for (int s : {0, 1}) { double a = turn + s * PI; shot(b.x + std::cos(a) * 12, b.y + std::sin(a) * 12, a, 70, {.hue = s ? Hue::ice : Hue::blue, .r = 6, .life = 7, .acc = 80, .top = 330}); } };
    move("reverse").start = [this] { wanted = -wanted; quench = 4; banner("QUENCH", "The field is reversing and the magnets have quenched. It is weak for four seconds.", 1.3); sfx("gate"); sfx("window"); volley::ring(b.x, b.y, 26, 170, {.hue = Hue::ice, .r = 6.5, .life = 7}, b.t); };
    move("arcs").fire = [this](double) { for (int k = 0; k < (phase >= 2 ? 4 : 3); k++) { double a = rnd(TAU), d = rnd(30, 170); arcs.push_back({game.target.x + std::cos(a) * d, game.target.y + std::sin(a) * d, 0, rnd(100)}); } sfx("charge"); };
    auto& d = move("drift"); d.tick = [this](double dt, double) { Ea += dt * 0.5; E = 150; }; d.end = [this] { E = 0; }; d.fire = [this](double) { volley::ring(b.x, b.y, 18, 150, {.hue = Hue::blue, .r = 6.5, .life = 7}, b.t); };
    move("synchro").fire = [this](double) { for (double s : {-0.15, 0.0, 0.15}) shot(b.x, b.y, orbit + PI / 2 + s, 420, {.hue = Hue::white, .r = 6, .shape = Long, .life = 5, .neutral = true}); }; // light has no charge, so the field can't bend it
    move("brems").fire = [this](double) { shot(b.x, b.y, toCat() + std::sin(at * 5) * 0.5, 520, {.hue = Hue::white, .r = 6, .life = 6, .acc = -420, .low = 45}); };
    auto& m = move("bottle"); m.start = [this] { trapX = game.target.x; trapY = game.target.y; };
    m.fire = [this](double) { for (int j = 0; j < 6; j++) { double a = j / 6.0 * TAU + at; shot(trapX + std::cos(a) * 60, trapY + std::sin(a) * 60, a + PI / 2, 160, onSpring({.hue = Hue::blue, .r = 6, .life = 6, .turn = 2.2}, trapX, trapY, sq(TAU / 3))); } };
    m.draw = [this](Canvas& c) { for (int s : {-1, 1}) warn::ring(c, trapX + s * 240, trapY, 70, PAL[Hue::ice], 0.35, {6, 6}); };
  }

  double rot(Enemy*, double, double, Kind k) override { return (k == Kind::Shot ? -0.5 : k == Kind::Bullet ? 1.25 : 0) * B; } // your shots carry the opposite charge
  void acc(Enemy*, double, double, Kind k, Vec& o, double) override { if (k == Kind::Bullet && E) { o.x += std::cos(Ea) * E; o.y += std::sin(Ea) * E; } }
  double hit(double x, double y) override { return within(x, y, 24) ? 1.5 : within(x, y, 68) ? 1 : 0; }
  const char* window() override { return quench > 0 ? "QUENCHED" : nullptr; }
  void onDeath() override { lastWords("Field collapsed.", Hue::ice, -120); for (int k = 0; k < 8; k++) { double a = rnd(TAU); fx::track(b.x + std::cos(a) * 120, b.y + std::sin(a) * 120, 4, {Hue::ice, Hue::white}, 520); } }

  void drawUnder(Canvas& c) override { // the field all over the arena: a dot in a ring comes out of the screen, a cross goes into it
    const View& v = game.view; Ink col = ink(theme::now.hot, clamp(std::abs(B) * 0.16, 0, 0.22)); if (col.a < 0.01) return; c.strokeStyle = c.fillStyle = col; c.lineWidth = 1.5;
    for (double x = std::floor(v.x0 / 160) * 160 + 80; x < v.x1; x += 160) for (double y = std::floor(v.y0 / 160) * 160 + 80; y < v.y1; y += 160) { c.ring(x, y, 9); if (B >= 0) c.dot(x, y, 2.5); else { c.seg(x - 6, y - 6, x + 6, y + 6); c.seg(x + 6, y - 6, x - 6, y + 6); } }
  }
  void draw(Canvas& c) override {
    drawMove(c); if (E) { double s = std::cos(Ea), n = std::sin(Ea), x = b.x + s * 140, y = b.y + n * 140; c.strokeStyle = ink(PAL[Hue::gold], 0.6); c.lineWidth = 3; c.seg(b.x + s * 80, b.y + n * 80, x, y); for (double d : {-0.4, 0.4}) c.seg(x, y, x - std::cos(Ea + d) * 16, y - std::sin(Ea + d) * 16); pen::word(c, "E", x + s * 18, y + n * 18 + 6, Font{Type::TextBold, 18}, PAL[Hue::gold]); }
    pen::glowing(c, [&] {
      for (auto& a : arcs) if (!a.on) { c.strokeStyle = ink(0x8cd4ff, 0.35); c.lineWidth = 1.5; c.setLineDash({6, 8}); lightning(c, b.x, b.y, a.x, a.y, a.seed, 0.3); c.setLineDash({}); } // a dashed warning, then the bolt
        else { double seed = a.seed + std::floor(game.now * 30); c.strokeStyle = ink(0x5a8cff, 0.5); c.lineWidth = 10; lightning(c, b.x, b.y, a.x, a.y, seed, 1); c.strokeStyle = ink(0xc8f0ff, 0.95); c.lineWidth = 4; lightning(c, b.x, b.y, a.x, a.y, seed, 1); }
    });
    drawDees(c, b.x, b.y, turn, b.t, 1, b.flash > 0); if (quench > 0) pen::glowing(c, [&] { pen::fainter(c, 0.5 + 0.3 * std::sin(b.t * 30), [&] { c.drawImage(sprites::soft(Hue::white, 64), b.x - 90, b.y - 90, 180, 180); }); });
    pen::word(c, str("B = %.2f T", B), b.x, b.y + 92, Font{Type::HudBold, 11}, hex(0xcfe9ff));
  }
  void icon(Canvas& c, double t) override { drawDees(c, 0, 0, t * 0.6, t, 0.95); c.strokeStyle = ink(0x8cd4ff, 0.6); c.lineWidth = 1.5; c.beginPath(); for (int k = 0; k < 160; k++) { double a = k * 0.16 + t * 2, r = 6 + k * 0.62; if (k) c.lineTo(std::cos(a) * r, std::sin(a) * r); else c.moveTo(std::cos(a) * r, std::sin(a) * r); } c.stroke(); }
};
}
std::shared_ptr<Boss> bosses::cyclotron(Enemy& e) { return std::make_shared<Cyclotron>(e); }

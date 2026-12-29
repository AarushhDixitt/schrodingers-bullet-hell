// The Observer: an enormous eye. Whatever it looks at gets measured.
//
// Escaping its gaze: sprint (or dash) across its line of sight and it cannot pin you down. No measurement lands, and it turns
// more slowly than you run. Once you are out of the middle of it, it loses you: for a moment it keeps staring at the place
// where you were. Then it has to find you again before it can be shaken off again. Running straight at it or away does nothing.
#include "game/bosses/kit.h"

namespace {
// The first gaze of a fight is a lesson: it turns at half the speed (rad/s) and only looks for a while (s). Walking sideways also
// keeps it from measuring, because the edge of a slow cone would catch more walking cats than a fast one does
constexpr double RATE[2] = {0.42, 0.85}, LOOKS[2] = {1.5, 0.6};   // the first, every later one
constexpr double LOST = 1.3, KEEPS = 0.4;                         // seconds it stays lost; how much of your own turning it keeps up with while you sprint

class Observer : public Fighter {
  double look = PI / 2, open = 1, pupX = 0, pupY = 0, dazzle = 0; // the eye. dazzle: seconds it can barely see
  double gaze = PI / 2, gazeT = 0, want = 0, lost = 0, lostK = 0; bool found = false; // where it stares, where it would like to, and whether it has lost you
  int gazes = 0;
  int later() const { return gazes > 1; }
  double both[2] = {0, 0}, bothT = 0; bool called = false; int rings = 0;

  // the cats' speed across the line of sight, or 0 if they mostly run toward it or away
  double across() const {
    double dx = game.target.x - b.x, dy = game.target.y - b.y, d = len(dx, dy), v = std::abs(dx * player.vy - dy * player.vx) / (d ? d : 1);
    return v > 100 && v > 0.5 * len(player.vx, player.vy) ? v : 0;
  }
  double slip() const { return player.dead || !(player.dashT > 0 || (player.sprinting && !player.focusing)) ? 0 : across(); } // only a sprint or a dash loses it
  // turns toward the cats. edge: how far off the middle counts as out of it. True while it can see them
  bool follow(double dt, double rate, double edge) {
    if (lost > 0) return false;
    double off = angDiff(gaze, want), across = slip();
    if (std::abs(off) < edge) found = true; else if (found && across) { lose(); return false; }
    double top = found && across ? least(rate, KEEPS * across / most(1, len(game.target.x - b.x, game.target.y - b.y))) : rate;
    gaze += clamp(off, -top * dt, top * dt); return !across;
  }
  void lose() { lost = LOST; found = false; fx::text(game.target.x, game.target.y - 120, "IT LOST YOU", Hue::white, {.size = 24, .life = 1.2, .vy = -16, .always = true}); sfx("lostYou"); seen("escape"); }
  double glow() const { return 1 - lostK * (0.6 + 0.12 * std::sin(b.t * 26)); }                     // its cone flickers while it has lost you
  bool sees(const Cat& c, double angle, double half) const { return std::abs(angDiff(angle, std::atan2(c.y - b.y, c.x - b.x))) < half; }
  void measure(double angle, double half) { player.measureRegion([=, this](const Cat& c) { return sees(c, angle, half); }, b.x + std::cos(angle) * 200, b.y + std::sin(angle) * 200, "IN SIGHT"); }
  void spit(double angle, double wide, double v) { double a = angle + (rnd() - 0.5) * wide; shot(b.x + std::cos(a) * 80, b.y + std::sin(a) * 80, a, v, {.hue = Hue::pink, .r = 5.5, .shape = Long}); }
  // wounded, it looks two ways at once. When it loses you, both cones close in on the place where you were
  template <class F> void cones(F f) const { double w = 0.32 * (1 - lostK); if (phase >= 2) { f(gaze - w); f(gaze + w); } else f(gaze); }

  double speed() override { return phase >= 2 ? 1.3 : 1; }
  bool think(double dt) override {
    glide(W / 2 + std::sin(b.t * 0.23) * 560, 330 + std::sin(b.t * 0.37) * 150, 1.2, dt); want = toCat();
    lost = most(0, lost - dt); lostK += ((lost > 0 ? 1 : 0) - lostK) * damp(9, dt);
    look += angDiff(look, lost > 0 ? gaze + std::sin(b.t * 11) * 0.9 : want) * damp(lost > 0 ? 12 : 5, dt); // lost: the pupil darts about, searching
    pupX += (std::cos(look) * 28 - pupX) * damp(8, dt); pupY += (std::sin(look) * 22.4 - pupY) * damp(8, dt);
    open += ((doing("blink") && at > 0.15 && at < length - 0.25 ? 0 : 1) - open) * damp(14, dt); safe = open < 0.35; dazzle = most(0, dazzle - dt); return true;
  }

 public:
  Observer(Enemy& e) : Fighter(e, "observer") {
    b.y = 300; auto forget = [this] { lost = 0; found = false; };
    auto& g = move("gaze"); g.end = forget; g.start = [this, forget] { forget(); gazes++; };
    g.tick = [this](double dt, double k) {
      bool clear = follow(dt, RATE[later()] * k, phase >= 2 ? 0.12 : 0.2); gazeT -= dt; if (!clear || (!later() && across())) gazeT = most(gazeT, 0.12); if (gazeT > 0 || at < LOOKS[later()]) return;
      gazeT = 0.75; cones([&](double a) { measure(a, 0.2); });
    };
    g.fire = [this](double) { if (later() || at >= LOOKS[0]) cones([&](double a) { spit(a, 0.24, 470); }); };
    g.draw = [this](Canvas& c) { cones([&](double a) { cone(c, b.x, b.y, a, 0.2, PAL[Hue::pink], clamp(at / LOOKS[later()], 0, 1) * glow()); }); };

    move("rings").fire = [this](double k) {
      rings++; volley::ring(b.x, b.y, phase >= 2 ? 34 : 26, 150 * k, {.hue = rings % 2 ? Hue::red : Hue::pink, .r = 7.5}, rings * 0.11 + b.t);
      if (phase >= 2) volley::ring(b.x, b.y, 10, 110, {.hue = Hue::yellow, .r = 9, .shape = Core, .turn = 0.6}, -b.t); sfx("bossShot");
    };
    move("tears").fire = [this](double) { double a = look + (rnd() - 0.5) * 1.6; volley::fire(b.x + std::cos(a) * 60, b.y + std::sin(a) * 50 + 30, rnd(-140, 140), rnd(-260, -120), {.hue = Hue::ice, .r = rnd(6, 10), .shape = chance(0.3) ? Core : Round, .life = 6, .gy = 300}); };

    auto& k = move("blink"); // it calls graduate students. When it opens its eye again it is dazzled
    k.tick = [this](double, double) { if (at <= 0.5 || called) return; called = true; for (int n = 0; n < (phase >= 2 ? 3 : 2); n++) game.queue("physicist", b.x + rnd(-260, 260), b.y + rnd(120, 260), 0.6 + n * 0.2); };
    k.end = [this] { called = false; dazzle = 3.2; sfx("window"); };

    auto& s = move("stare");
    s.fire = [this](double) { aim(330, {.hue = Hue::red, .r = 7, .shape = Long}, 5, 0.5); volley::ring(b.x, b.y, 16, 120, {.hue = Hue::pink, .r = 6, .turn = 0.9}, b.t * 2); sfx("bossShot"); };
    s.end = [this] { dazzle = 2.4; sfx("window"); };

    auto& d = move("doubletake"); // two cones that swing toward each other. They don't follow you, but a sprint still slips through them
    d.start = [this] { both[0] = PI * 0.12; both[1] = PI * 0.88; bothT = 0; };
    d.tick = [this](double dt, double k) { both[0] += dt * 0.42 * k; both[1] -= dt * 0.42 * k; bothT -= dt; if (slip()) bothT = most(bothT, 0.12); if (bothT > 0 || at < 0.6) return; bothT = 0.7; for (double a : both) measure(a, 0.16); };
    d.fire = [this](double) { for (double a : both) spit(a, 0.2, 440); };
    d.draw = [this](Canvas& c) { for (double a : both) cone(c, b.x, b.y, a, 0.16, PAL[Hue::pink], clamp(at / 0.6, 0, 1)); };

    auto& z = move("zeno"); z.start = z.end = forget; // a watched cat never moves
    z.tick = [this](double dt, double) { follow(dt, 0.55, 0.42); if (at < 0.7 || lost > 0) return; for (auto& c : player.cats) if (sees(c, gaze, 0.42)) { player.zenoT = 0.15; seen("zenoslow"); break; } };
    z.fire = [this](double) { aim(250, {.hue = Hue::pink, .r = 7, .shape = Long}, 3, 0.35); volley::ring(b.x, b.y, 12, 110, {.hue = Hue::red, .r = 6}, b.t); sfx("bossShot"); };
    z.draw = [this](Canvas& c) { cone(c, b.x, b.y, gaze, 0.42, PAL[Hue::white], clamp(at / 0.7, 0, 1) * 0.7 * glow()); };
  }

  const char* window() override { return dazzle > 0 ? "DAZZLED" : doing("tears") && at > 0.4 ? "CRYING" : nullptr; }
  double hit(double x, double y) override { double dx = x - b.x, dy = y - b.y; if (open < 0.35 || sq(dx / 84) + sq(dy / 72) > 1) return 0; return sq(dx - pupX) + sq(dy - pupY) < 900 ? 2 : 1; } // the pupil takes double
  void onDeath() override { fx::text(b.x, b.y - 110, "OBSERVER COLLAPSED", Hue::pink, {.size = 30, .life = 2.4, .vy = -20}); }

  void draw(Canvas& c) override { drawMove(c); eye(c, b.x, b.y, b.t); }
  void icon(Canvas& c, double t) override { open = std::fmod(t, 5) > 4.8 ? 0.1 : 1; pupX = std::cos(t * 0.9) * 26; pupY = std::sin(t * 1.3) * 18; eye(c, 0, 0, t); }
  void eye(Canvas& c, double x, double y, double t) {
    bool angry = phase >= 2; double ry = 72 * most(0.04, open); halo(c, Hue::pink, x, y, 140, 0.35);
    c.save(); c.translate(x, y); c.save(); c.beginPath(); c.ellipse(0, 0, 86, ry); c.clip();
    c.fillStyle = c.radial(-20, -20, 10, 0, 0, 90, {{0, hex(0xa9a1c9)}, {0.7, hex(angry ? 0x7a4a63 : 0x5d5585)}, {1, hex(angry ? 0x4a1830 : 0x2c2650)}}); c.fillRect(-90, -80, 180, 160);
    if (angry) { c.strokeStyle = ink(0xc81432, 0.55); c.lineWidth = 1.6; c.beginPath(); for (int k = 0; k < 9; k++) { double a = k / 9.0 * TAU + 0.3; c.moveTo(std::cos(a) * 88, std::sin(a) * 74); c.quadraticCurveTo(std::cos(a + 0.2) * 60, std::sin(a + 0.25) * 52, std::cos(a - 0.1) * 42, std::sin(a - 0.1) * 36); } c.stroke(); } // veins
    for (int k = 0; k < PHASE_N; k++) { c.fillStyle = PAL[(k + int(t * 8)) % PHASE_N]; c.beginPath(); c.moveTo(pupX, pupY); c.arc(pupX, pupY, 36, k / 32.0 * TAU, (k + 1.08) / 32.0 * TAU); c.closePath(); c.fill(); } // the iris shows every phase at once
    pen::spot(c, pupX, pupY, 36, ink(0x0c0a18, 0.45)); pen::circle(c, pupX, pupY, 36, ink(0x0c0a18, 0.8), 3);
    pen::spot(c, pupX, pupY, (dazzle > 0 ? 7 : 15 + 3 * std::sin(t * 2.3)) + (doing("gaze") ? -4 + 8 * lostK : 0), hex(0x05040b)); pen::spot(c, pupX - 9, pupY - 10, 4, ink(WHITE, 0.8));
    if (dazzle > 0) pen::glowing(c, [&] { c.fillStyle = ink(WHITE, 0.12 + 0.08 * std::sin(t * 18)); c.fillRect(-90, -80, 180, 160); });
    c.restore();
    pen::oval(c, 0, 0, 86, ry, 0, PAL[Hue::pink], 4); c.lineWidth = 3; c.cap = Cap::Round; c.beginPath(); // the lid and its lashes
    for (int k = 1; k < 10; k++) { double a = PI + k / 10.0 * PI, lx = std::cos(a) * 86, ly = std::sin(a) * ry; c.moveTo(lx, ly); c.lineTo(lx * 1.16, ly - 14 - 6 * std::abs(std::sin(a))); } c.stroke(); c.restore();
  }
};
}
std::shared_ptr<Boss> bosses::observer(Enemy& e) { return std::make_shared<Observer>(e); }

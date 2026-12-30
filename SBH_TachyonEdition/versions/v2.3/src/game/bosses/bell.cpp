// The Local Realist: a Bell test that you fight. It insists that every outcome was decided in advance.
//
// It has a detector on each side, and each detector has a dial with two settings. Hit both detectors within a second of
// each other (a coincidence) and one pair of settings is tested. When all four pairs are tested the inequality is violated:
// no hidden plan can explain what you measured, and its armour falls.
#include "game/bosses/kit.h"

namespace {
const int COLOUR[2][2] = {{Hue::cyan, Hue::gold}, {Hue::pink, Hue::violet}}; const char* SETTING[2][2] = {{"A", "A′"}, {"B", "B′"}}; // left, right; first setting, second setting
constexpr double VIOLATED = 5.5;

class Bell : public Fighter {
  double arm = 420, armV[2] = {0, 0}, armTo = 0, sweep = 0, broken = 0;             // broken: seconds that its armour is gone
  struct Detector { int set = 0; double flip = 1, hitT = -9, glow = 0, answerT = 0; int hitSet = 0; } det[2]; bool tested[4] = {}; int rounds = 0;
  struct Plan { double x, y, a, t; }; vector<Plan> plans;          // bullets whose way is already decided, and shown

  Vec place(int k) const { return {b.x + (k ? arm : -arm), b.y + 40 + std::sin(b.t * 1.3 + k * PI) * 30}; }
  int hue(int k) const { return COLOUR[k][det[k].set]; }
  // both detectors fire the pattern that belongs to the current pair of settings, as mirror images of each other
  void pair(double k) {
    int which = det[0].set * 2 + det[1].set; double tw = rnd(-0.5, 0.5);
    for (int d : {0, 1}) {
      Vec p = place(d); int m = d ? -1 : 1; Fire o{.hue = hue(d), .r = 6.5, .life = 8}; det[d].glow = 0.35;
      if (which == 0) aimFrom(p.x, p.y, 240 * k, o, 5, 0.5); else if (which == 1) volley::ring(p.x, p.y, kinds::gaps(14), 170 * k, o, tw * m);
      else if (which == 2) { o.turn = -m * 0.6; for (int j = 0; j < 3; j++) shot(p.x, p.y, PI / 2 + m * (0.3 + j * 0.28 + tw * 0.2), 260 * k, o); }
      else { double gap = 0.5 + tw * 0.5 * m; for (int j = 0; j < 9; j++) if (std::abs(j / 8.0 - gap) >= 0.12 * game.D.gap) volley::fire(p.x + (j / 8.0 - 0.5) * 360, p.y + 20, 0, 190 * k, o); }
    } sfx("bossShot"); seen("mirror");
  }
  void flip(int k) {
    constexpr double EVERY[3][2] = {{1.4, 2.4}, {1.0, 1.8}, {0.75, 1.35}}; auto& e = EVERY[std::min(2, phase - 1)]; auto& D = det[k]; D.set ^= 1; D.flip = rnd(e[0], e[1]) * std::pow(0.88, rounds); Vec p = place(k); fx::ring(p.x, p.y, 10, 48, 0.25, hue(k), 2);
  }
  bool think(double dt) override {
    double was[2] = {place(0).x, place(1).x}; glide(W / 2 + std::sin(b.t * 0.23) * 300, 340 + std::sin(b.t * 0.41) * 70, 1, dt); arm += ((armTo ? armTo : phase >= 3 ? 640 : phase >= 2 ? 540 : 430) - arm) * damp(1.2, dt); if (dt > 0) for (int k : {0, 1}) armV[k] = (place(k).x - was[k]) / dt;
    for (int k : {0, 1}) { det[k].glow = most(0, det[k].glow - dt); if (broken <= 0 && (det[k].flip -= dt) <= 0) flip(k); } std::erase_if(plans, [&](Plan& p) { return (p.t -= dt) <= 0; });
    if (broken > 0 && (broken -= dt) <= 0) { for (bool& t : tested) t = false; rounds++; game.bossLine("Hidden variables restored. Again."); } return true;
  }
  void probe(int k) { // a detector was hit
    auto &D = det[k], &O = det[1 - k]; D.hitT = b.t; D.hitSet = D.set; if (doing("steer") && D.answerT < b.t) { D.answerT = b.t + 0.35; Vec p = place(1 - k); aimFrom(p.x, p.y, 300, {.hue = Hue::pink, .r = 6.5, .shape = Long}, 3, 0.25); seen("steered"); } // touch one side and the other answers
    if (broken > 0 || b.t - O.hitT > 1) return; int c = det[0].hitSet * 2 + det[1].hitSet; if (tested[c]) return;
    tested[c] = true; seen("coincidence"); say(-100, str("%s · %s tested", SETTING[0][det[0].hitSet], SETTING[1][det[1].hitSet]).c_str(), Hue::white, 16, 1.1); sfx("window"); for (bool t : tested) if (!t) return;
    broken = VIOLATED; seen("violated"); banner("INEQUALITY VIOLATED", "S = 2√2 > 2. No local hidden variables: its armour is gone for a few seconds.", 2); fx::ring(b.x, b.y, 20, 420, 0.8, Hue::white, 6); game.post.flashOf(1, 0.8, 1, 0.5); cam.shake(0.5); sfx("bossPhase");
  }
  double beamAngle(int k) const { double a = PI / 2 + 0.75 * std::sin(sweep); return k ? PI - a : a; }
  int over(double x, double y, double r) const { for (int k : {0, 1}) { Vec p = place(k); if (sq(x - p.x) + sq(y - p.y) < r * r) return k; } return -1; } // which detector is there

 public:
  Bell(Enemy& e) : Fighter(e, "bell") {
    b.y = 360; glows = false; det[0].flip = rnd(1, 2); det[1].flip = rnd(1.2, 2.4);
    for (const char* m : {"pairs", "freedom", "steer"}) move(m).fire = [this](double k) { pair(k); };
    move("freedom").start = [this] { double a = rnd(TAU), x = std::cos(a) * 430, y = std::sin(a) * 430; bosses::linkedPair(game.target.x + x, game.target.y + y, game.target.x - x, game.target.y - y, a); };
    auto& s = move("singlet");
    s.tick = [this](double dt, double k) { sweep += dt * 0.5 * k; if (at >= 0.9 * tele()) for (int d : {0, 1}) { Vec p = place(d); game.beam(p.x, p.y, beamAngle(d), 1600, 9, name); } };
    s.fire = [this](double) { for (int d : {0, 1}) { Vec p = place(d); volley::ring(p.x, p.y, 8, 140, {.hue = hue(d), .r = 6}, b.t * (d ? -1 : 1)); } };
    s.draw = [this](Canvas& c) { for (int d : {0, 1}) { Vec p = place(d); warn::beam(c, p.x, p.y, beamAngle(d), 1600, 9, PAL[hue(d)], at < 0.9 * tele() ? warn::Soon : warn::Live, b.t); } };
    auto& h = move("hidden"); // bullets laid out with their directions already chosen and shown, then all released at once
    h.fire = [this](double) { double wait = 1.25 * tele(); for (int j = 0; j < 16; j++) { double a = rnd(TAU), r = rnd(90, 260), x = b.x + std::cos(a) * r, y = b.y + 60 + std::sin(a) * r * 0.6, d = toCat(x, y) + rnd(-0.9, 0.9); shot(x, y, d, 250, {.hue = Hue::white, .r = 6.5, .life = 6, .delay = wait}); plans.push_back({x, y, d, wait}); } sfx("charge"); };
    auto& l = move("loophole"); l.start = [this] { armTo = 760; }; l.end = [this] { armTo = 0; }; l.fire = [this](double k) { pair(k * 1.1); }; // the detectors move apart, so that no signal could get from one to the other in time
    l.tick = [this](double dt, double) { for (int k : {0, 1}) if ((det[k].flip -= dt * 1.5) <= 0) flip(k); };
  }
  double hit(double x, double y) override { if (within(x, y, 58)) return 1; int k = over(x, y, 34); if (k < 0) return 0; probe(k); return 0.35; }
  bool touches(double x, double y, double r) override { return within(x, y, 50 + r) || over(x, y, 26 + r) >= 0; }
  const char* window() override { return broken > 0 ? "VIOLATED" : nullptr; }
  bool camTop(double& y) override { y = b.y - 85; return true; }
  Vec aimPoint(double x, double y) override { Vec best{b.x, b.y}; for (int k : {0, 1}) { Vec p = place(k); if (sq(p.x - x) + sq(p.y - y) < sq(best.x - x) + sq(best.y - y)) best = p; } return best; }
  // Auto-aim takes turns: the detector that has gone longest without a hit, or the core while the armour is down. The nearest part
  // alone would never hit both within a second. A little ahead, because the arms keep moving
  Vec autoAim(double x, double y) override { if (broken > 0) return {b.x, b.y}; int k = det[1].hitT < det[0].hitT; Vec p = place(k); return {p.x + armV[k] * len(p.x - x, p.y - y) / cfg.player.bulletSpeed, p.y}; }
  void onDeath() override { fx::text(b.x, b.y - 110, "LOCAL REALISM FALSIFIED", Hue::pink, {.size = 26, .life = 2.4, .vy = -20}); }

  void hud(Canvas& c, double x, double y) override { // which of the four pairs are tested
    bool v = broken > 0; pen::word(c, v ? "S = 2√2 > 2 · VIOLATED" : "BELL TEST · HIT BOTH DETECTORS TOGETHER", x, y, Font{Type::HudBold, 10}, v ? PAL[Hue::green] : hex(0x9a93c4)); const double s = 13;
    for (int i = 0; i < 4; i++) { double cx = x - s - 2 + (i & 1) * (s + 4), cy = y + 6 + (i >> 1) * (s + 4); c.fillStyle = ink(0xece7ff, tested[i] ? 1 : 0.12); c.fillRect(cx, cy, s, s); pen::word(c, string(SETTING[0][i >> 1]) + SETTING[1][i & 1], cx + s / 2, cy + s / 2 + 3, Font{Type::HudBold, 7.5}, hex(tested[i] ? 0x0c0a18 : 0x9a93c4)); }
  }
  void draw(Canvas& c) override {
    for (auto& p : plans) pen::line(c, p.x, p.y, p.x + std::cos(p.a) * 34, p.y + std::sin(p.a) * 34, ink(WHITE, 0.25 + 0.55 * clamp(1 - p.t / 1.4, 0, 1)), 1.5); drawMove(c);
    for (int k : {0, 1}) { Vec p = place(k); warn::line(c, b.x, b.y, p.x, p.y, broken > 0 ? WHITE : PAL[Hue::pink], broken > 0 ? 0.35 : 0.14, 3, {10, 8}); detector(c, k, p.x, p.y, b.t); } core(c, b.x, b.y, 1, b.t);
  }
  void icon(Canvas& c, double t) override { det[0].set = int(t / 1.3) % 2; det[1].set = int(t / 1.7) % 2; warn::line(c, -70, 30, 70, 30, PAL[Hue::pink], 0.35, 3, {8, 6}); for (int k : {0, 1}) detector(c, k, k ? 95 : -95, 30, t); core(c, 0, -10, 0.8, t); }
  void detector(Canvas& c, int k, double x, double y, double t) const {
    const auto& D = det[k]; halo(c, hue(k), x, y, 70, 0.35 + 1.2 * D.glow + (t - D.hitT < 0.25 ? 0.4 : 0)); pen::spot(c, x, y, 26, hex(0x160f2a)); pen::circle(c, x, y, 26, ink(PAL[hue(k)], 0.95), 3);
    for (int j : {0, 1}) pen::arc(c, x, y, 18, PI + j * PI / 2, PI + (j + 1) * PI / 2, ink(PAL[COLOUR[k][j]], j == D.set ? 0.95 : 0.25), 5); double a = PI + (D.set + 0.5) * PI / 2; pen::line(c, x, y, x + std::cos(a) * 16, y + std::sin(a) * 16, WHITE, 2.5); // the dial and its needle
    pen::word(c, SETTING[k][D.set], x, y + 10, Font{Type::TextBoldItalic, 12}, WHITE, Base::Middle);
  }
  void core(Canvas& c, double x, double y, double k, double t) const { // a padlock: everything is local, real and locked in advance
    bool v = broken > 0; halo(c, v ? Hue::white : Hue::pink, x, y, 150 * k, v ? 0.4 + 0.3 * std::sin(t * 12) : 0.2); c.save(); c.translate(x, y); c.scale(k); Ink edge = v ? WHITE : PAL[Hue::pink];
    c.fillStyle = hex(0x1d1233); c.strokeStyle = edge; c.lineWidth = 3; c.beginPath(); c.roundRect(-52, -40, 104, 84, 14); c.fill(); c.stroke(); pen::arc(c, 0, -40, 26, PI, TAU, edge, 3); pen::word(c, v ? "S > 2" : "S ≤ 2", 0, 0, Font{Type::TextBoldItalic, 24}, v ? WHITE : hex(0xffb0e6), Base::Middle);
    for (int i = 0; i < 4; i++) { c.fillStyle = ink(WHITE, tested[i] ? 1 : 0.14); c.fillRect(-30 + i * 16, 24, 12, 8); } c.restore();
  }
};
}
std::shared_ptr<Boss> bosses::bell(Enemy& e) { return std::make_shared<Bell>(e); }

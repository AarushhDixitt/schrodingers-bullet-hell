#include "game/tutorial.h"
#include "game/hud/hud.h"
#include "game/waves.h"
#include "meta/settings.h"
#include "platform/input.h"
#include "sound/sound.h"
#include "space/bullets.h"
#include "space/particles.h"

namespace tutorial {
double top = 0;
namespace {
struct Now { // what has happened in this step
  double t = 0, focus = 0, sprint = 0, wait = 0, sad = 0, at = 1e9; // wait: until the next thing comes. sad: until when it says that you would be dead. at: how close the wall was when you pressed fold
  vector<Vec> dots; int n = 0, folds = 0, lived = 0, dashes = 0, apart = 0, dir = 0, cats = 0; bool done = false, hurt = false, full = false, sent = false, near = false, missed = false; string bad; // n: how often you have done it. lived: hits so far. dir: where to steer
  struct { bool on = false; double t = 0, y = 0; int lived = 0; } wall;
} s; int k = -1;

// ----- what the steps are made of -----
string cap(Act a) { return input::touch ? hud::capOf(input::idOf(a)) : input::cap(a); }
bool holds(const string& mode) { return mode != "toggle"; }
bool one() { return player.n() < 2; }
void ready() { player.splitCd = player.foldCd = 0; player.coh = cfg.coh.max; } // you need cats first: make that easy
void refill(double share) { player.coh = most(player.coh, cfg.coh.max * share); }
int lived() { return game.stats.survived; }
bool folded() { if (game.stats.folds <= s.folds) return false; s.folds = game.stats.folds; return true; }
bool wasHit() { if (lived() <= s.lived) return false; s.lived = lived(); return true; }
void good() { s.n++; fx::text(player.x, player.y - 40, "✓", Hue::green, {.size = 24, .life = 0.8, .always = true}); }
void rain(double from, double gap, int n, double up, double speed, double r, double life, double hole = 1e9, double half = 0) { // a row of bullets that comes down from above, perhaps with a hole in it
  for (int i = 0; i < n; i++) if (double x = player.x + from + i * gap; std::fabs(x - hole) >= half) volley::fire(x, player.y - up, 0, speed, {.hue = Hue::red, .r = r, .life = life});
}
void clear() { volley::clear(); for (Enemy* e : game.enemies.list()) e->dead = true; game.spawns.clear(); }
bool empty() { return game.enemies.list().empty() && game.spawns.empty(); }

// ----- the steps -----
void getHit(double dt) { // one bullet, and it finds a cat even if you walk away
  refill(0.8); if (one()) player.splitCd = 0; if (wasHit() && player.meas && player.meas->n >= 2) { s.hurt = true; s.cats = player.meas->n; } if (s.hurt || one()) return;
  for (auto& b : bullets) { const Cat* c = nullptr; double d = 1e9; for (auto& q : player.cats) if (double e = len(q.x - b.x, q.y - b.y); e < d) { d = e; c = &q; } if (c && d > 0) { b.vx = float((c->x - b.x) / d * 120); b.vy = float((c->y - b.y) / d * 120); } }
  if (!bullets.n && (s.wait -= dt) <= 0) { const Cat& c = player.cats[0]; double a = std::atan2(c.y - player.y, c.x - player.x), x = std::cos(a), y = std::sin(a); volley::fire(c.x + x * 300, c.y + y * 300, -x * 110, -y * 110, {.hue = Hue::red, .r = 11, .life = 8}); }
}
void runOut(double dt) { // coherence, a little faster than in a run, so that you don't wait
  if (game.stats.decohered > s.apart) return; if (!s.full) { if (one()) player.splitCd = 0; player.coh = cfg.coh.max; s.full = player.n() >= 4; } else if (one()) s.full = false; else player.coh -= 7 * dt;
}
void foldTwice(double) { // once in peace, once among electrons
  if (folded()) s.n++; if (one()) ready(); else player.coh = clamp(player.coh, cfg.coh.max * 0.08, cfg.coh.max * 0.3); // low and draining, but never quite empty
  if (s.n == 1 && !s.sent && !one()) { s.sent = true; for (int i = 0; i < 8; i++) game.queue("electron", player.x + std::cos(i * TAU / 8) * 190, player.y + std::sin(i * TAU / 8) * 190, i * 0.04); }
}
void land(double) { if (player.n() < 4) ready(); else refill(0.6); if (!folded()) return; if (player.foldTo.x * s.dir > 8) { good(); s.dir = -s.dir; s.missed = false; } else s.missed = true; }
void dodge(double dt) {
  if (one()) ready(); refill(0.6); double speed = s.n ? 170 : 130, gap = 1e9; for (auto& b : bullets) for (auto& c : player.cats) if (double d = c.y - b.y; d > -10 && std::fabs(b.x - c.x) < 60) gap = least(gap, d);
  s.near = gap < speed * 0.55; if (s.near && !s.n && !one() && player.folding <= 0) game.slowmo(0.06, 0.4); // the first one comes in slow motion
  if (folded()) { if (s.at < 110) { good(); s.bad.clear(); s.wait = least(s.wait, 2.5); } else s.bad = "Too early. Let it come closer."; } if (player.folding <= 0) s.at = gap; if (wasHit()) s.bad = "Too late. Fold a bit sooner.";
  if (one()) s.wait = most(s.wait, 1.2); else if ((s.wait -= dt) <= 0) { s.wait = 5; rain(-750, 52, 30, 430, speed, 8, 9); }
}
void gaps(double dt) {
  refill(0.6); if (s.focus < 1) return; auto& w = s.wall;
  if (w.on && player.y < w.y + 190 * (s.t - w.t) - 60) { if (lived() == w.lived) { s.n++; s.bad.clear(); } else s.bad = "It hit you. Line the dot up with the gap first."; w.on = false; s.wait = 0.8; }
  if (!w.on && (s.wait -= dt) <= 0) { w = {true, s.t, player.y - 480, lived()}; rain(-800, 40, 40, 480, 190, 7, 8, player.x + (chance(0.5) ? -1 : 1) * rnd(40, 110), one() ? 40 : 70); }
}
void outrun(double dt) {
  if (player.sprinting) s.sprint += dt; refill(0.3); if ((s.wait -= dt) > 0) return;
  s.wait = 6; int d = player.x > W / 2 ? -1 : 1; for (int i = 0; i < 30; i++) volley::fire(player.x - (520 + i % 2 * 30) * d, player.y - 700 + i * 48, 120 * d, 0, {.hue = Hue::violet, .r = 9, .life = 14});
}
void everything(double dt) {
  if (wasHit() && player.meas && player.meas->n < 2) s.sad = s.t + 5; if (s.wait > 0 && (s.wait -= dt) <= 0) for (const char* who : {"electrons", "protons"}) { Vec p = game.farPoint(380, 200); waves::spawnGroup(who, &p); }
}

using Words = string (*)();
struct Step {
  const char* name; Words key; const char* (*move)(); Words say, why; void (*setup)(); void (*tick)(double dt); bool (*done)(); Words after, more; // key: what to press, where it isn't the key of a move
  bool look = false, hold = false; int mark = 0;                 // look: a ring around the wavefunction panel. mark: see marks()
};
const char* splitFirst() { return one() ? "split" : "fold"; }
const vector<Step> STEPS = {
  {"Move", [] { return input::touch ? string() : input::pad ? "L stick" : cap(Act::Up) + " " + cap(Act::Left) + " " + cap(Act::Down) + " " + cap(Act::Right); }, nullptr,
    [] { return string(input::touch ? "Drag on the left side to move." : "Move."); }, [] { size_t n = s.dots.size(); return n == 1 ? string("Collect the one gold dot that is left.") : string("Collect the ") + (n == 2 ? "two" : "three") + " gold dots."; },
    [] { for (int i = 0; i < 3; i++) { double a = i * TAU / 3 + rnd(-0.4, 0.4); s.dots.push_back({clamp(player.x + std::cos(a) * 300, 80, W - 80), clamp(player.y + std::sin(a) * 240, 80, H - 80)}); } },
    [](double) { std::erase_if(s.dots, [](Vec& d) { if (world::dist2(d.x, d.y, player.x, player.y) >= 44 * 44) return false; fx::ring(d.x, d.y, 6, 50, 0.4, Hue::gold, 3); sfx("pickup"); return true; }); },
    [] { return s.dots.empty(); }, [] { return string("That’s you."); }, [] { return string("Not being where the bullets are is most of the game."); }},
  {"Shoot", [] { return string(input::touch ? "" : input::pad ? "R stick" : "Mouse"); }, nullptr, [] { return string(input::touch ? "You aim and fire on your own." : "Aim. You fire on your own."); }, [] { return string("Clear the electrons."); },
    [] { Vec p = game.farPoint(380, 200); waves::spawnGroup("electrons", &p); }, nullptr, [] { return s.t > 1 && empty(); },
    [] { return string("Gone."); }, [] { return string(input::touch ? "You never have to press anything to shoot. To aim yourself, drag on the right side." : "You never have to press anything to shoot, so you can think about moving."); }},
  {"Split", nullptr, [] { return "split"; }, [] { return string(one() ? "Split into two cats." : "And again: four cats."); }, [] { return string(one() ? "You are a quantum cat. You can be in more than one place." : "Every split doubles you."); },
    nullptr, [](double) { refill(0.8); }, [] { return player.n() >= 4; }, [] { return string("All four are you."); }, [] { return string("They move together, and every one of them shoots."); }},
  {"Get hit", nullptr, [] { return one() && !s.hurt ? "split" : ""; }, [] { return string(s.hurt ? "Wait and see…" : one() ? "Split first." : "Let the red bullet touch a cat."); },
    [] { return string(s.hurt ? "The dice decide if it was you." : one() ? "You need more than one cat for this." : "On purpose, just this once. Stand still."); }, [] { s.wait = 3; }, getHit, [] { return s.hurt && !player.meas; },
    [] { return str("With %d cats, the chance to die was 1 in %d.", s.cats, s.cats); }, [] { return string("You lived, and lost only that cat. The panel in the corner always shows your odds. Alone, every hit kills."); }, true},
  {"Coherence", nullptr, [] { return s.full ? "" : "split"; }, [] { return string(s.full ? "Now watch the bar in the corner." : "Split into four again."); }, [] { return string(s.full ? "Being many cats uses up coherence. Let it run out this time." : "More cats, better odds. So why not stay split forever?"); },
    nullptr, runOut, [] { return game.stats.decohered > s.apart && !player.meas; }, [] { return string("Empty: you are pushed back to one cat, picked at random."); }, [] { return string("It comes back by itself while you are one cat."); }, true},
  {"Fold", nullptr, splitFirst, [] { return string(one() ? s.n ? "Split once more." : "Split." : s.n ? "Fold with enemies close." : "Fold before the bar is empty."); },
    [] { return string(one() ? s.n ? "This time you get company." : "Now you will do it better than the empty bar does." : s.n ? "Let them come to you." : "All your cats come back together into one, when you want it."); }, nullptr, foldTwice, [] { return s.n >= 2; },
    [] { return string("A fold blasts what is close and gives some coherence back."); }, [] { return string("Split, shoot, fold, split again. The more cats you fold, the bigger the blast."); }, true},
  {"Choose where you land", nullptr, [] { return player.n() < 4 ? "split" : "fold"; }, [] { return player.n() < 4 ? string("Split into four.") : string("Steer ") + (s.dir > 0 ? "right" : "left") + " and fold."; },
    [] { return string(player.n() < 4 ? "There are four places you could end up." : s.missed ? "That was the middle. Keep steering while you press fold." : "You become the cat you steer toward. Four small corners mark it."); }, [] { s.dir = 1; }, land, [] { return s.n >= 2; },
    [] { return string("You always land on the cat in the corners."); }, [] { return string("If you don’t steer, you land in the middle. So a fold is also a small jump."); }, false, false, 2},
  {"Fold to dodge", nullptr, splitFirst, [] { return string(one() ? "Split first." : s.near ? "Fold now!" : "Wait for the wall to come close…"); },
    [] { return one() ? string("You can only fold when you are more than one.") : !s.bad.empty() ? s.bad : string(s.n ? "Once more, at full speed." : "Nothing can touch you while you fold."); }, [] { s.wait = 3; }, dodge, [] { return s.n >= 2; },
    [] { return string("Right through it."); }, [] { return string("Fold at the very last moment and it is a perfect fold. The later you dare, the harder it hits."); }, false, false, 2},
  {"Focus", nullptr, [] { return "focus"; }, [] { return string(s.focus < 1 ? "Move slowly." : "Slip through the gap."); },
    [] { return !s.bad.empty() ? s.bad : string(s.focus < 1 ? "Your cats pull together, and a dot shows the only part of you that can be hit." : "Only the dot has to fit, not the whole cat."); }, [] { s.wait = 1; }, gaps, [] { return s.n >= 2; },
    [] { return string("Bullets may brush your ears. Only the dot counts."); }, [] { return string("Focus when it gets tight, let go when you need to get away."); }, false, true},
  {"Sprint", nullptr, [] { return "dash"; }, [] { return string("Outrun the wave."); }, [] { return string("You run faster, but it uses coherence."); }, [] { s.wait = 2.5; }, outrun, [] { return s.sprint > 0.9 || game.stats.dashes > s.dashes + 2; },
    [] { return string(holds(settings.sprintMode) ? "Hold to sprint. A quick tap is a dash." : "Press again to stop sprinting."); }, [] { return string("It does not protect you. Only a fold does."); }, false, true},
  {"All together", nullptr, nullptr, [] { return string("Clear them any way you like."); }, [] { return string(s.t < s.sad ? "That hit you while you were alone. In a real run you would be dead." : "Split to shoot more, fold when the bar is low or something is about to hit."); }, [] { s.wait = 2; }, everything, [] { return s.wait <= 0 && empty(); },
    [] { return string("That’s all you need."); }, [] { return (input::touch ? string("The pause button") : input::cap(Act::Pause)) + " pauses, and tells you what is going on at any moment."; }},
};
const Step* step() { return k >= 0 && k < int(STEPS.size()) ? &STEPS[size_t(k)] : nullptr; }

void begin() {
  if (k) clear(); s = {}; s.folds = game.stats.folds; s.lived = lived(); s.dashes = game.stats.dashes; s.apart = game.stats.decohered; const Step* S = step(); if (S) { if (S->setup) S->setup(); sfx("choose"); return; }
  announce::banner("ORIENTATION COMPLETE", "Open the box when you are ready.", 3); sfx("clear"); feat("tutorial"); game.later(3.6, [] { events::send(TutorialDone{}); });
}
bool slow() { return s.t > 45; }
bool listening() { return step() && game.mode == Mode::Tutorial && game.playing(); }

// ----- its pictures: the gold dots, the arrow, the ring around the panel -----
void inArena(GpuCanvas& c) {
  if (game.mode != Mode::Tutorial || !step()) return; double r = 9 + 2 * std::sin(game.now * 6);
  for (Vec& d : s.dots) { double x = cam.nearX(d.x), y = cam.nearY(d.y); c.fillStyle = hud::tint::gold; c.dot(x, y, r); c.strokeStyle = ink(hud::tint::gold, 0.5); c.lineWidth = 1.5; c.setLineDash({3, 4}); c.ring(x, y, r + 8); c.setLineDash({}); }
  if (!s.dir || s.done || player.n() < 4) return; double x = cam.nearX(player.x) + s.dir * (135 + 8 * std::sin(game.now * 5)), y = cam.nearY(player.y), h = s.dir * 13; // which way to steer
  c.save(); c.strokeStyle = hud::tint::gold; c.lineWidth = 3; c.cap = Cap::Round; c.join = Join::Round; c.beginPath(); c.moveTo(x - h * 2.2, y); c.lineTo(x, y); c.moveTo(x - h, y - 12); c.lineTo(x, y); c.lineTo(x - h, y + 12); c.stroke(); c.restore();
}
void around(Canvas& c, const hud::Frame& F) { // a slow ring around the part of the HUD this step is about
  const Step* S = step(); const hud::Box& b = hud::boxes[0]; if (game.mode != Mode::Tutorial || !S || !S->look || !b.any()) return; double p = 5 + 2 * std::sin(game.now * 4);
  hud::faded(c, 0.65 + 0.25 * std::sin(game.now * 4), [&] { c.strokeStyle = hud::tint::gold; c.lineWidth = 2; c.beginPath(); c.roundRect(b.x / F.size - p, b.y / F.size - p, b.w / F.size + 2 * p, b.h / F.size + 2 * p, 10); c.stroke(); });
}
}
const char* move() { const Step* S = step(); return !S || s.done || !S->move ? "" : S->move(); }
int marks() { const Step* S = step(); if (!S) return 1; if (S->mark) return S->mark; for (int i = 0; i < k; i++) if (STEPS[size_t(i)].mark) return 1; return 0; }
Lesson lesson() {
  const Step* S = step(); if (!listening()) return {}; Lesson l{true, s.done, !s.done && slow(), k + 1 == int(STEPS.size()), k, int(STEPS.size()), S->name, s.done ? S->after() : S->say(), s.done ? S->more() : S->why(), "", ""}; if (s.done) return l;
  string m = move(); for (Act a : {Act::Split, Act::Fold, Act::Focus, Act::Dash}) if (m == input::idOf(a)) l.cap = cap(a); if (m.empty() && S->key) l.cap = S->key(); if (S->hold && !l.cap.empty()) l.how = holds(m == "focus" ? settings.focusMode : settings.sprintMode) ? "hold" : "press"; return l;
}
void next() { if (listening() && (s.done || slow())) { k++; begin(); } }
void again() { if (listening() && s.done) begin(); }
void start(int from) { static bool hung = false; if (!hung) { hung = true; hud::extras.push_back(around); overArena.push_back(inArena); } k = from - 1; begin(); }
void update(double dt) {
  const Step* S = step(); if (!S) return; game.lives = 99; s.t += dt; if (s.done) return; // nothing happens until you press Next
  if (player.focusing && len(player.vx, player.vy) > 30) s.focus += dt; if (S->tick) S->tick(dt); if (!S->done()) return;
  s.done = true; clear(); sfx("pickup"); fx::text(player.x, player.y - 60, "✓", Hue::green, {.size = 30, .life = 1, .always = true});
}
}

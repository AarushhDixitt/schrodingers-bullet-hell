#include "game/tutorial.h"
#include "game/hud/hud.h"
#include "game/waves.h"
#include "meta/settings.h"
#include "platform/input.h"
#include "sound/sound.h"
#include "space/bullets.h"
#include "space/particles.h"

namespace tutorial {
namespace {
struct Now { double t = 0, focus = 0, sprint = 0, done = 0, wall = 0; vector<Vec> dots; int walls = 0, folds = 0, perfect = 0, dashes = 0, survived = 0, cats = 1; bool ok = false; } s; int k = -1; // what has happened in this step. wall: when the next one comes. done: the tick is up for this long

// ----- what the steps are made of -----
string hold(const string& mode) { return mode == "toggle" ? "press once" : "hold"; }
string cap(Act a) { return input::touch ? hud::capOf(input::idOf(a)) : input::cap(a); }
void wall(double from, double gap, int n, double up, double speed, int hue, double r, double life, double hole = 1e9) { // a row of bullets that comes down from above, perhaps with a hole in it
  for (int i = 0; i < n; i++) if (double x = player.x + from + i * gap; std::fabs(x - hole) >= 34) volley::fire(x, player.y - up, 0, speed, {.hue = hue, .r = r, .life = life});
}
bool again(double dt, double every) { if ((s.wall -= dt) > 0) return false; s.wall = every; return true; }
void refill(double share) { player.coh = most(player.coh, cfg.coh.max * share); }

struct Step { const char *name, *move; string (*key)(); string (*say)(); void (*setup)(); void (*tick)(double dt); bool (*done)(); string (*after)() = nullptr; const char* small = ""; bool held = false; }; // small: a line below, once it matters
const vector<Step> STEPS = {
  {"Move", "", [] { return input::touch ? string() : input::pad ? "L stick" : cap(Act::Up) + " " + cap(Act::Left) + " " + cap(Act::Down) + " " + cap(Act::Right); }, [] { return string(input::touch ? "drag the left side · collect the dots" : "move · collect the dots"); },
    [] { for (int i = 0; i < 3; i++) { double a = i * TAU / 3 + rnd(-0.4, 0.4); s.dots.push_back({clamp(player.x + std::cos(a) * 300, 80, W - 80), clamp(player.y + std::sin(a) * 240, 80, H - 80)}); } },
    [](double) { std::erase_if(s.dots, [](Vec& d) { if (world::dist2(d.x, d.y, player.x, player.y) >= 44 * 44) return false; fx::ring(d.x, d.y, 6, 50, 0.4, Hue::gold, 3); sfx("pickup"); return true; }); },
    [] { return s.dots.empty(); }},
  {"Shoot", "", [] { return string(input::touch ? "" : input::pad ? "R stick" : "Mouse"); }, [] { return string(input::touch ? "you fire on your own · clear the electrons" : "aim · clear the electrons"); },
    [] { Vec p = game.farPoint(380, 200); waves::spawnGroup("electrons", &p); }, nullptr, [] { return game.enemies.list().empty() && game.spawns.empty(); }},
  {"Split", "split", [] { return cap(Act::Split); }, [] { return string(player.n() < 4 ? "split · then split again" : "let the wall touch one cat"); },
    [] { s.wall = 1.5; s.survived = game.stats.survived; },
    [](double dt) {
      if (game.stats.survived > s.survived) { s.survived = game.stats.survived; s.ok |= s.cats >= 2; } s.cats = player.n(); if (s.cats < 4) refill(0.8);
      if (again(dt, 6)) wall(-650, 52, 26, 460, 115, Hue::coral, 8, 12);
    }, [] { return s.ok; }, [] { return string("one cat gone · you lived"); }},
  {"Fold", "fold", [] { return cap(player.n() < 2 ? Act::Split : Act::Fold); }, [] { return string(player.n() < 2 ? "split first" : "coherence is running out · fold"); },
    [] { s.folds = game.stats.folds; s.wall = 0.8; },
    [](double dt) {
      if (player.n() < 2) { player.splitCd = 0; player.coh = cfg.coh.max; } else player.coh = clamp(player.coh, cfg.coh.max * 0.06, cfg.coh.max * 0.22); // low and draining, but never quite empty
      if (again(dt, 1e9)) for (int i = 0; i < 8; i++) game.queue("electron", player.x + std::cos(i * TAU / 8) * 170, player.y + std::sin(i * TAU / 8) * 170, i * 0.04);
    }, [] { return game.stats.folds > s.folds; }, [] { return string("folding refills coherence"); }},
  {"Fold to dodge", "fold", [] { return cap(player.n() < 2 ? Act::Split : Act::Fold); }, [] { return string(player.n() < 2 ? "split first" : "fold just as the wall hits"); },
    [] { s.wall = 1; s.perfect = game.stats.perfect; s.folds = game.stats.folds; },
    [](double dt) {
      if (player.n() < 2) player.splitCd = player.foldCd = 0; refill(0.6);
      if (game.stats.folds > s.folds) { s.folds = game.stats.folds; for (auto& b : bullets) s.ok |= world::dist2(b.x, b.y, player.x, player.y) < 120 * 120; } // with bullets this close it was a dodge, perfect or not
      if (again(dt, 4.2)) wall(-750, 52, 30, 430, 150, Hue::red, 8, 9);
    }, [] { return s.ok || game.stats.perfect > s.perfect; }, [] { return string("nothing can touch you mid-fold"); }, "you land on the cat you steer toward, the one in the corners"},
  {"Focus", "focus", [] { return cap(Act::Focus); }, [] { return hold(settings.focusMode) + " · slip through the gap"; }, [] { s.wall = 0.8; },
    [](double dt) { if (again(dt, 2.6)) { s.walls++; wall(-800, 40, 40, 480, 190, Hue::red, 7, 8, player.x + rnd(-120, 120)); } }, [] { return s.focus > 1.5 && s.walls >= 2; }, nullptr, "", true},
  {"Sprint", "dash", [] { return cap(Act::Dash); }, [] { return hold(settings.sprintMode) + " · outrun the wave"; }, [] { s.wall = 0.6; s.dashes = game.stats.dashes; },
    [](double dt) { if (player.sprinting) s.sprint += dt; if (again(dt, 5)) for (int i = 0; i < 30; i++) volley::fire(player.x - 520 - i % 2 * 30, player.y - 700 + i * 48, 120, 0, {.hue = Hue::violet, .r = 9, .life = 14}); },
    [] { return s.sprint > 0.7 || game.stats.dashes > s.dashes + 1; }, [] { return string(settings.sprintMode == "toggle" ? "press again to stop" : "a tap is a dash · hold to sprint"); }, "", true},
  {"Pause", "", [] { return input::touch ? string("Ⅱ") : input::cap(Act::Pause); }, [] { return string("pause · it shows what is happening"); }, nullptr, nullptr, [] { return s.t > 4; }},
};
const Step* step() { return k >= 0 && k < int(STEPS.size()) ? &STEPS[size_t(k)] : nullptr; }

void next() {
  k++; if (k) { volley::clear(); for (Enemy* e : game.enemies.list()) e->dead = true; game.spawns.clear(); } s = {}; const Step* S = step(); if (S) { if (S->setup) S->setup(); sfx("choose"); return; }
  announce::banner("ORIENTATION COMPLETE", "Open the box when you are ready.", 3); sfx("clear"); feat("tutorial"); game.later(3.6, [] { events::send(TutorialDone{}); });
}

// ----- its picture -----
void dots(GpuCanvas& c) {
  if (game.mode != Mode::Tutorial) return; double r = 9 + 2 * std::sin(game.now * 6);
  for (Vec& d : s.dots) { double x = cam.nearX(d.x), y = cam.nearY(d.y); c.fillStyle = hud::tint::gold; c.dot(x, y, r); c.strokeStyle = ink(hud::tint::gold, 0.5); c.lineWidth = 1.5; c.setLineDash({3, 4}); c.ring(x, y, r + 8); c.setLineDash({}); }
}
void prompt(Canvas& c, const hud::Frame& F) { // the key and a few words, at the lower middle of the screen
  using namespace hud; const Step* S = step(); if (game.mode != Mode::Tutorial || !S || announce::now) return; bool ok = s.done > 0; double cx = F.w / 2, y = input::touch && F.narrow ? F.h * 0.6 : least(F.h * 0.74, F.b - 120), alpha = least(1, s.t / 0.25); Rgb main = ok ? tint::green : tint::cyan;
  faded(c, alpha, [&] {
    int n = int(STEPS.size()); for (int i = 0; i < n; i++) { c.fillStyle = i < k || (i == k && ok) ? ink(tint::green) : i == k ? ink(tint::cyan) : ink(tint::chalk, 0.22); c.dot(cx + (i - (n - 1) / 2.0) * 14, y - 36, i == k ? 4 : 3); }
    text(c, upper(S->name), cx, y - 48, label(10, true), main, Align::Center, 1.8);
    string words = !ok ? S->say() : S->after ? S->after() : "done", key = ok ? "✓" : S->key(); Font f = serif(19); c.font = f; double ww = c.measureText(words), cw = key.empty() ? 0 : keycapWidth(c, key, 34) + 12, w = cw + ww + 36, h = 50, x = cx - w / 2;
    c.fillStyle = ink(tint::plate, 0.84); c.strokeStyle = ink(main, ok ? 1 : 0.5); c.lineWidth = 1.5; c.beginPath(); c.roundRect(x, y - h / 2, w, h, 12); c.fill(); c.stroke();
    if (!key.empty()) { double beat = ok ? 1 : 1 + 0.06 * std::sin(game.now * 8); c.save(); c.translate(x + 18 + (cw - 12) / 2, y); c.scale(beat); keycap(c, key, -(cw - 12) / 2, 0, 34, ok ? tint::green : tint::gold); c.restore(); }
    text(c, words, x + 18 + cw, y + 7, f, ok ? tint::green : tint::chalk); if (ok) return;
    double below = y + h / 2 + 17; auto small = [&](const string& t) { text(c, t, cx, below, label(9.5, true), tint::dim, Align::Center, 1.4); below += 15; };
    if (S->held && !input::touch) small(hold(S->move == string("focus") ? settings.focusMode : settings.sprintMode) == "hold" ? "hold it down" : "press it once"); if (*S->small && player.n() >= 2) small(S->small); if (s.t > 40) small(str("moving on in %ds", int(std::ceil(60 - s.t))));
  });
}
}
const char* move() { const Step* S = step(); return !S || s.done > 0 ? "" : S->move == string("fold") && player.n() < 2 ? "split" : S->move; }
void start(int from) { static bool hung = false; if (!hung) { hung = true; hud::extras.push_back(prompt); overArena.push_back(dots); } k = from - 2; next(); }
void update(double dt) {
  const Step* S = step(); if (!S) return; game.lives = 99; s.t += dt; if (player.focusing && len(player.vx, player.vy) > 30) s.focus += dt; if (S->tick) S->tick(dt);
  if (s.done > 0) { if ((s.done -= dt) <= 0) next(); return; }
  if (S->done() || s.t > 60) { s.done = S->after ? 1.8 : 1; sfx("pickup"); fx::text(player.x, player.y - 90, "✓", Hue::green, {.size = 30, .life = 1, .always = true}); } // nobody gets stuck: after a minute it goes on by itself
}
}

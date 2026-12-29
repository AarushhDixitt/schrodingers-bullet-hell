// Power-ups and the score.
#include "game/game.h"
#include "meta/mods.h"
#include "meta/settings.h"
#include "sound/sound.h"
#include "space/bullets.h"
#include "space/fields.h"
#include "space/grid.h"
#include "space/particles.h"

double Game::addScore(double base) { // without words
  double pts = std::round(base * mult * scoreMul * mods.score); if (mode == Mode::Attract) return pts; score += pts;
  if (mode == Mode::Arcade && score >= nextLife) { nextLife = nextLife < 250000 ? 250000 : nextLife < 500000 ? 500000 : nextLife * 2; lives = std::min(99, lives + 1); banner("EXTRA TIMELINE", "Another life, from a branch where things went better."); sfx("life"); sound::meow("happy"); }
  return pts;
}
double Game::addScore(double base, double x, double y, const string& label, bool quiet) {
  double pts = addScore(base); bool named = !label.empty(); if (quiet || mode == Mode::Attract || !(settings.popups || named)) return pts;
  fx::text(x, y - 8, (named ? label + "  +" : "+") + fmtInt(pts), named ? Hue::gold : Hue::chalk, {.size = named ? 14.0 : 11, .life = named ? 1.3 : 0.7, .vy = -50}); return pts;
}
void Game::spawnPickup(Pickup::What k, double x, double y) { static const char* IDS[] = {"cool", "H", "T", "F", "E", "S", "C"}; pickups.push_back({k, x, y, rnd(-60, 60), rnd(-60, 60), 0, k == Pickup::Cool ? 14.0 : 24.0}); events::send(FirstTime{string("pickup:") + IDS[k]}); }
void Game::drop(Enemy& e) {
  if (e.noDrop) return; Rng& r = seeded::g("drop"); dropPity += mods.drops * (1 + 0.1 * player.has("lucky"));
  if (r() < (0.06 + e.r / 260) * (0.8 + 0.2 * mods.drops) && !mods.noCool) spawnPickup(Pickup::Cool, e.x, e.y);
  if (dropPity >= 34 && r() < 0.5) { dropPity = 0; spawnPickup(rollPower(), e.x, e.y); }
}
Pickup::What Game::rollPower() { // the daily run has one fixed table, so that the n-th power-up is the same for everyone
  static const vector<Pickup::What> ALL = {Pickup::Boost, Pickup::Pierce, Pickup::Fridge, Pickup::Eraser, Pickup::Echo, Pickup::Life}; int q = player.boost > 0 ? player.boostQ : 0; bool fixed = !daily.empty();
  return weightedPick(ALL, [&](Pickup::What k) { return k == Pickup::Life ? (fixed || (mode == Mode::Arcade && lives < 9) ? 0.3 : 0) : k == Pickup::Eraser || k == Pickup::Echo ? 0.8 : k == Pickup::Boost ? (fixed ? 0.6 : q >= 4 ? 0 : 1.0 / (1 << q)) : 1; }, seeded::g("power"));
}
void Game::updatePickups(double dt) {
  double pull = mods.magnet * (1 + 0.5 * player.has("magnet")), close = 270 * pull, far = 520 * pull, drag = std::exp(-2 * dt);
  for (size_t i = pickups.size(); i-- > 0;) {
    Pickup& p = pickups[i]; if ((p.t += dt) > p.life) { pickups.erase(pickups.begin() + long(i)); continue; }
    p.vx *= drag; p.vy *= drag; if (fields::anyAcc) { Vec o = fields::accel(p.x, p.y, Kind::Pickup); p.vx += o.x * dt; p.vy += o.y * dt; }
    const Cat* best = nullptr; double bd = 1e9; if (!player.dead) for (auto& c : player.cats) { double d = world::dist2(c.x, c.y, p.x, p.y); if (d < bd) { bd = d; best = &c; } }
    if (best && bd < far * far) { double d = std::sqrt(bd); if (!d) d = 1; double a = d < close ? 2000 : 380 * (1 - (d - close) / (far - close)); p.vx += world::dx(best->x - p.x) / d * a * dt; p.vy += world::dy(best->y - p.y) / d * a * dt; } // a gentle drift from far away, a hard pull up close
    p.x += p.vx * dt; p.y += p.vy * dt; if (world::wrap) { p.x = world::inX(p.x); p.y = world::inY(p.y); } else { p.x = clamp(p.x, 10, W - 10); p.y = clamp(p.y, 10, H - 10); }
    if (best && bd < 676) { Pickup got = p; pickups.erase(pickups.begin() + long(i)); collect(got); }
  }
}
void Game::collect(Pickup p) { // a few words beside the cat, then an icon in the tray at the bottom
  Player& P = player; double k = mods.powerDur; const char* noise = "power"; stats.pickups++; auto start = [](const char* what) { events::send(Power{what}); };
  switch (p.what) {
    case Pickup::Cool: P.coh = least(cfg.coh.max, P.coh + 14); whisper("+14 coherence", Hue::ice, 0.8); noise = "pickup"; break;
    case Pickup::Boost: { int was = P.boost > 0 ? P.boostQ : 0; if (P.boost < 1e6) P.boostQ = std::min(4, was + 1); P.boost = most(P.boost, 14 * k); start("boost"); whisper(str("Ĥ⁺ · up to %d cats", 1 << P.maxSplits()), Hue::gold); sound::say(was ? str("%d cats.", 1 << P.maxSplits()) : "Boost.", 1); break; } // each one adds a doubling, up to 256 cats
    case Pickup::Pierce: P.pierce = most(P.pierce, 12 * k); start("pierce"); whisper("T gate · piercing shots", Hue::cyan); break;
    case Pickup::Fridge: P.fridge = most(P.fridge, 9 * k); P.coh = cfg.coh.max; start("fridge"); whisper("Fridge · no drain, split freely", Hue::ice); break;
    case Pickup::Eraser: { int n = volley::clear(P.x, P.y, 1e5); post.flashOf(0.85, 1, 1, 0.45); grid::impulse(P.x, P.y, 900, 900); whisper(str("Eraser · %d bullets gone", n), Hue::cyan); break; }
    case Pickup::Echo: P.echo = most(P.echo, 7 * k); start("echo"); whisper("Spin echo · the world slows", Hue::violet); break;
    case Pickup::Life: lives = std::min(99, lives + 1); whisper("+1 life", Hue::gold); noise = "life"; break;
  }
  sfx(noise); fx::burst(p.x, p.y, 16, 200, p.what == Pickup::Cool ? Hue::ice : Hue::power, {.life = 0.5});
}

// The cat, part three: what it looks like.
#include "game/tutorial.h"
#include "game/game.h"
#include "look/cats.h"
#include "look/pen.h"
#include "meta/lineage.h"
#include "meta/settings.h"
#include "space/mass.h"
#include "space/particles.h"

// Four thin corners around the cat a fold will land on, while a fold is ready. They slide from cat to cat, so the eye can follow. They
// stay faint until it matters: something is about to hit, or the coherence runs out
void Player::drawLanding(GpuCanvas& c, double size) {
  const int lesson = game.mode == Mode::Tutorial ? tutorial::marks() : 1; if (!splits || folding > 0 || foldCd > 0 || meas || game.mode == Mode::Attract || !lesson) { mark.on = false; return; }
  const Cat* on; Vec to = landing(&on); double r = on ? most(7, size * on->scale * 0.5) : 6, a = (lesson > 1 || coh < 30 || threatened() ? 0.9 : 0.5) * (on ? 1 : 0.6); if (!mark.on) mark = {true, to.x, to.y, r, 0};
  double k = damp(26, game.real); mark.x += (to.x - mark.x) * k; mark.y += (to.y - mark.y) * k; mark.r += (r - mark.r) * k; mark.a += (a - mark.a) * damp(a > mark.a ? 16 : 5, game.real);
  double px = cam.nearX(x + mark.x), py = cam.nearY(y + mark.y), h = mark.r, l = most(2.5, h * 0.3); c.cap = Cap::Round; c.join = Join::Round; c.strokeStyle = PAL[on ? hue(*on) : int(Hue::fx)]; c.lineWidth = 1.5; c.alpha = mark.a; c.beginPath();
  for (int sx : {-1, 1}) for (int sy : {-1, 1}) { c.moveTo(px + sx * (h - l), py + sy * h); c.lineTo(px + sx * h, py + sy * h); c.lineTo(px + sx * h, py + sy * (h - l)); } c.stroke(); c.alpha = 1; c.cap = Cap::Butt; c.join = Join::Miter;
}
void Player::draw(GpuCanvas& c) {
  if (dead) return;
  bool many = n() > 64; double total = norm();
  if (n() > 1) { // the edges of the cube: these cats belong together
    c.blend = Blend::Light; c.lineWidth = many ? 0.8 : 1.4; c.alpha = many ? 0.12 : 0.22;
    for (size_t i = 0; i < cats.size(); i++) for (size_t j = i + 1; j < cats.size(); j++) {
      int d = cats[i].bits ^ cats[j].bits; if (d & (d - 1)) continue; // neighbours differ in one direction only
      double px = cam.nearX(cats[i].x), py = cam.nearY(cats[i].y); Vec line[2] = {{px, py}, {px + world::dx(cats[j].x - cats[i].x), py + world::dy(cats[j].y - cats[i].y)}}; c.wire(line, 2, c.lineWidth, addLight(PAL[hue(cats[i])], c.alpha));
    }
    c.alpha = 1; c.blend = Blend::Over;
  }
  double s0 = cfg.player.drawSize;
  // each cat blinks and breathes in its own time; a big crowd stands still, to save work
  if (game.state != State::Paused) liveT += game.real;
  double T = many || cats::calm || (n() > 32 && cats::live(cats::skin)) ? -1 : liveT; Vec look{std::cos(aim), std::sin(aim)};
  double base = s0 * cfg.catScale[splits], flick = safeT > 0 && !meas && folding <= 0 ? (std::sin(game.now * 40) > 0 ? 0.45 : 1) : 1, noise = splits ? clamp(1 - coh / 35, 0, 1) : 0; int face = happyT > 0 ? cats::Happy : T < 0 && blinkT < 0 ? cats::Blink : cats::Open;
  for (auto& g : ghosts) { // the cats you lost, as they were: their colour, their eyes, a veteran's halo. A thin bubble tells them from the ones that can still be hit
    double k = least(1, g.life / 1.2), s = base * 0.92, px = cam.nearX(x + g.ox), py = cam.nearY(y + g.oy);
    c.alpha = 0.3 * k; pen::circle(c, px, py, s * 0.66, PAL[g.hue], 1.2); c.alpha = (g.drone ? 0.55 : 0.4) * k; cats::draw(c, g.hue, cats::Open, px, py, s, cats::calm ? -1 : liveT, g.id, &look);
    if (g.vet) { c.strokeStyle = PAL[Hue::mark]; c.lineWidth = 1.4; c.beginPath(); c.ellipse(px, py - s * 0.62, s * 0.24, s * 0.07); c.stroke(); }
    if (g.nameT > 0 && !g.name.empty() && !many) { c.alpha = 0.8 * k * least(1, g.nameT); pen::word(c, g.name, px, py + s * 0.66 + 13, Font{Type::Text, 13}, PAL[g.hue]); }
  }
  c.alpha = 1;
  static vector<const Cat*> row; row.clear(); for (auto& k : cats) row.push_back(&k); if (!many) std::stable_sort(row.begin(), row.end(), [](const Cat* a, const Cat* b) { return a->depth < b->depth; }); // far ones first
  for (const Cat* b : row) {
    double s = base * b->scale * (1 + b->flash * 0.6), px = cam.nearX(b->x), py = cam.nearY(b->y); if (noise > 0) { px += (rnd() - 0.5) * 6 * noise; py += (rnd() - 0.5) * 6 * noise; } // coherence runs out: they shiver
    double w = std::sqrt(b->weight() / total * n()) * (0.7 + 0.3 * b->scale);
    c.alpha = flick * (b->grace > 0 ? 0.45 : 1) * (n() == 1 ? 1 : settings.highVis ? clamp(0.62 + 0.38 * w, 0.5, 1) : clamp(0.42 + 0.58 * w, 0.25, 1)) * (noise > 0 && rnd() < noise * 0.25 ? 0.4 : 1);
    mass::stretched(c, px, py, b->x, b->y, [&] { cats::draw(c, hue(*b), face, px, py, s, T, b->bits, &look); });
    if (!many && lineage::isVet(b->name)) { c.strokeStyle = PAL[Hue::mark]; c.lineWidth = 1.6; c.beginPath(); c.ellipse(px, py - s * 0.62, s * 0.24, s * 0.07); c.stroke(); } // a small halo for a veteran
  }
  c.alpha = 1; drawLanding(c, base);
  // the dot that can be hit, at its real size: only while you focus (always there, it looks like a third eye), or always if a setting says so
  if (double r = game.hitR(), k = settings.bigDots ? 1 : clamp(focusK * 1.5 - 0.1, 0, 1); k > 0) {
    c.alpha = k; c.strokeStyle = BLACK; c.lineWidth = 2.5; for (auto& b : cats) c.ring(cam.nearX(b.x), cam.nearY(b.y), r + 1);
    c.fillStyle = PAL[Hue::dot]; for (auto& b : cats) if (b.grace <= 0) c.dot(cam.nearX(b.x), cam.nearY(b.y), r); c.alpha = 1;
  }
  if (focusK > 0.05) { c.alpha = 0.5 * focusK; warn::ring(c, cam.nearX(x), cam.nearY(y), cfg.spread[splits] * cfg.player.focusSpread + 22, PAL[Hue::focus], 0.5, {3, 5}, 1.2); c.alpha = 1; }
  if (shield) { halo(c, Hue::fx, cam.nearX(x), cam.nearY(y), 46, 0.35); warn::ring(c, cam.nearX(x), cam.nearY(y), 30, PAL[Hue::fx], 0.7, {}, 2); }
}

// The cat, part two: the quantum rules. Splitting spreads the amplitude over twice as many cats, folding brings it back
// together, and a hit asks the dice whether the cat that was hit is the real one.
#include "core/text.h"
#include "core/files.h"
#include "game/boss.h"
#include "game/game.h"
#include "game/laws.h"
#include "meta/lineage.h"
#include "meta/mods.h"
#include "sound/sound.h"
#include "space/bullets.h"
#include "space/holes.h"
#include "space/particles.h"
#include <set>

namespace {
constexpr int ANY = 1 << 20; double lastMeas = -99; int foldRow = 0; std::set<int> shapesSeen; int shapesOf = -1;
// Superdeterminism: what a decided hit asks for. About as often few cats as many, so more isn't always better, and never an
// odd number, because splitting can't get you there. Every one of them can be survived.
const Player::Fate FATES[] = {{0.17, 2, 2}, {0.15, 2, 4}, {0.13, 4, 4}, {0.09, 8, 8}, {0.13, 2, ANY}, {0.18, 4, ANY}, {0.11, 8, ANY}, {0.04, 16, ANY}};
struct Shape { int n; const char *name, *line, *feat; };
const Shape SHAPES[] = {{4, "A SQUARE OF CATS", "", ""}, {8, "A CUBE OF CATS", "", ""}, {16, "TESSERACT", "You are now a four-dimensional hypercube of cats.", "tesseract"}, {32, "PENTERACT", "Five dimensions of cat. This was a mistake.", "penteract"},
  {64, "HEXERACT", "Six dimensions. The box is getting crowded.", "hexeract"}, {128, "HEPTERACT", "Seven dimensions of cat. Physics has filed a complaint.", "hepteract"}, {256, "OCTERACT", "Two hundred and fifty-six cats. You are a crowd.", "octeract"}};
string causeShort(const string& c) { static const Json w = files::json("text/words.json")["causeShort"]; return w.has(c) ? w[c].text() : c.empty() ? "bullet" : c; }
}
bool Player::hit(const vector<int>& set, const string& cause) { if (set.empty() || safe()) return false; measureHit(set, cause); return true; }

// ----- splitting -----
bool Player::split() {
  why = ""; if (dead || folding > 0) return false;
  if (splits >= maxSplits()) { why = "max"; sfx("deny"); return false; }
  if (splitCd > 0) { why = "cool"; return false; }
  if (coh < cfg.coh.minToSplit * mods.splitCost && fridge <= 0) { why = "coh"; game.cohFlash = 0.6; sfx("deny"); return false; }
  int q = splits; double ph = PI / std::pow(2, q), c = std::cos(ph), s = std::sin(ph), grace = cfg.player.splitGrace * mods.grace; // each split turns the phase half as far as the one before, which spreads the colours
  vector<Cat> out; out.reserve(cats.size() * 2); lineage::splitting(true);
  for (Cat& b : cats) {
    double re = (b.re * c - b.im * s) * SQRT1_2, im = (b.re * s + b.im * c) * SQRT1_2;
    for (Cat a : {makeCat(b.bits, b.re * SQRT1_2, b.im * SQRT1_2, b.name), makeCat(b.bits | 1 << q, re, im, "")}) { a.ox = b.ox; a.oy = b.oy; a.x = b.x; a.y = b.y; a.flash = 0.35; a.grace = grace; out.push_back(std::move(a)); }
    if (n() < 64) fx::ring(b.x, b.y, 4, 46, 0.4, phaseIndex(std::atan2(im, re)), 2.5);
    if (mods.dense) volley::shootRing(b.x, b.y, 8, hue(out.back()));
  }
  cats = std::move(out); splits = q + 1; lineage::splitting(false); int vets = 0; for (auto& k : cats) vets += !k.trait.empty(); if (vets >= 3) feat("vets3");
  if (fridge <= 0) coh = most(0, coh - cfg.coh.splitCost * mods.splitCost);
  splitCd = 0.22 * mods.splitCd; auto& st = game.stats; st.splits++; game.waveSplits++; st.maxCats = std::max(st.maxCats, n());
  if (game.mode == Mode::Arcade && !run::is("sd")) game.once("meas", "A hit removes one cat. With N cats, 1 in N it was you.");
  grid::impulse(x, y, 260, 180); sfx("split", std::min(5, splits));
  if (shapesOf != game.runId) { shapesOf = game.runId; shapesSeen.clear(); }
  for (auto& sh : SHAPES) if (sh.n == n()) {
    if (*sh.feat) feat(sh.feat);
    if (game.mode == Mode::Attract || !shapesSeen.insert(n()).second) break;
    if (n() >= 16) { banner(sh.name, sh.line); string t = lower(sh.name); t[0] = sh.name[0]; sound::say(t + ".", 1); } else feed(str("%d cats", n()), "gold", lower(sh.name));
  }
  cam.shake(0.08); rumble(0.15, 60); return true;
}

// ----- folding -----
// All cats rush onto the one furthest in the direction you steer (or the middle) and become one, with a blast. While it happens
// nothing can touch them. Folding just before something would have hit is a perfect fold.
Vec Player::landing(const Cat** on) const { // where a fold would land right now, seen from the middle of the cats. on: that cat, or none
  double mx = steer.x, my = steer.y, m = len(mx, my), best = -1e9; Vec to; if (on) *on = nullptr; if (m <= 0.3) return to;
  for (auto& c : cats) { double d = c.ox * mx + c.oy * my; if (d > best) { best = d; to = {c.ox, c.oy}; if (on) *on = &c; } } return mods.teleport ? to + Vec{mx / m, my / m} * mods.teleport : to;
}
bool Player::fold() {
  why = !splits ? "one" : foldCd > 0 ? "cool" : ""; if (dead || !splits || folding > 0 || foldCd > 0) return false;
  foldTo = landing(); folding = cfg.fold.dur; foldN = n(); timing = late(); perfect = timing >= 0; foldFromX = x; foldFromY = y; sfx("foldStart"); return true;
}
double Player::late() const { // over everything that is about to hit one of the cats. A body, a beam or a hole can't tell how soon, so it counts as half
  double best = -1;  double T = cfg.fold.perfectLook * mods.perfectW, pad = cfg.fold.perfectPad * mods.perfectW, hr = game.hitR();
  for (auto& b : bullets) {
    if (b.delay > 0 || b.faint() || std::abs(world::dx(b.x - x)) > 400 || std::abs(world::dy(b.y - y)) > 400) continue;
    double bx = b.vx - vx, by = b.vy - vy, v2 = bx * bx + by * by + 1e-6, R = b.r + hr + pad;
    for (auto& c : cats) { double dx = world::dx(b.x - c.x), dy = world::dy(b.y - c.y), t = clamp(-(dx * bx + dy * by) / v2, 0, T); if (sq(dx + bx * t) + sq(dy + by * t) < R * R) best = most(best, t > 0 ? 1 - most(0, t - (b.r * 0.78 + hr) / std::sqrt(v2)) / T : 0.5); }
  }
  for (Enemy* e : game.enemies.list()) if (!e->dead && !e->boss && !e->ghost) for (auto& c : cats) if (world::dist2(c.x, c.y, e->x, e->y) < sq(e->r + pad + 10)) return most(best, 0.5);
  return best < 0.5 && (holes::threat(pad) || (game.boss && game.boss->boss->threat(pad))) ? 0.5 : best;
}
void Player::finishFold() {
  int N = foldN; auto& F = cfg.fold; x += foldTo.x; y += foldTo.y; world::contain(*this, 18);
  bool few = run::is("sd") && !fate.empty() && fateOf(fate[0]).most < 4, four = mods.foldMin > 1 && !held && coh > 0 && !few; // Tetraquark: four cats stay, unless a hole holds you, coherence is gone or the next hit asks for fewer
  if (four) foldToFour(); else { cats.clear(); cats.push_back(makeCat(0, 1, 0, name)); splits = 0; }
  auto refund = [&](double v) { if (!four) coh = least(cfg.coh.max, coh + v); };
  refund(cfg.coh.foldRefund * N); foldCd = F.cd * mods.foldCd; safeT = most(safeT, F.invulnAfter); double k = 1, hits = 1; // hits: how much harder the blast hits, k: how much of that also makes it bigger
  if (perfect) {
    if (game.now - lastPerfect > F.perfectCd) hits = F.perfectBlast + (F.perfectHit - F.perfectBlast) * timing;
    game.stats.perfect++; feed("Perfect fold", "cyan", hits > 1 ? str("hits ×%.1f", hits) : str("%d cats", N)); fx::ring(x, y, 20, 140, 0.4, Hue::fx, 5); sfx("perfect"); rumble(0.45, 140); game.slowmo(0.32, 0.35); safeT = most(safeT, 0.35);
    if (game.now - lastPerfect > F.perfectCd) { k = F.perfectBlast; refund(F.perfectRefund); if (mods.kickback) { splitCd = 0; kick = 3; } }
    lastPerfect = game.now; learn(cfg.evid.perfect); feat("perfect1"); if (game.stats.perfect >= 25) feat("perfect25"); if (game.stats.perfect >= 50) feat("perfect50");
    game.once("perfect", "Perfect fold. The later you dare, the harder it hits.");
  }
  if (mods.echoFold) for (int j = 0; j < std::min(4, N); j++) { double a = j / 4.0 * TAU; Ghost g; g.ox = foldFromX - x + std::cos(a) * 30; g.oy = foldFromY - y + std::sin(a) * 30; g.life = g.whole = 4; g.hue = j * 8 % 32; ghosts.push_back(g); }
  if (mods.purity && !perfect) { fx::ring(x, y, 10, 70, 0.35, Hue::cyan, 2); sfx("fold", N); } else game.foldBlast(x, y, N, k * (mods.merge ? 1 + 0.15 * drones() : 1), (mods.purity ? 2 : 1) * hits / k, hits);
  game.stats.folds++; foldRow = perfect ? foldRow + 1 : 0; if (foldRow >= 5) feat("phase5");
}
void Player::foldToFour() { // you, any veterans, then whoever comes first
  if (splits > 2) {
    vector<string> names{name}; auto addName = [&](const string& s) { if (names.size() < 4 && std::find(names.begin(), names.end(), s) == names.end()) names.push_back(s); };
    for (auto& c : cats) if (!c.trait.empty()) addName(c.name); for (auto& c : cats) addName(c.name);
    cats.clear(); for (int k = 0; k < int(names.size()); k++) { double a = (k & 1 ? PI : 0) + (k & 2 ? PI / 2 : 0); cats.push_back(makeCat(k, std::cos(a) / 2, std::sin(a) / 2, names[size_t(k)])); } splits = 2;
  } else for (auto& c : cats) c.ox = c.oy = 0;
  for (auto& c : cats) { c.x = x; c.y = y; c.grace = cfg.player.splitGrace * mods.grace; }
}
int Player::drones() const { int k = 0; for (auto& g : ghosts) k += g.drone; return k; }

// ----- Superdeterminism: the numbers for the next hits are drawn early, so that they can be shown -----
void Player::foresee() { if (!run::is("sd") || game.mode == Mode::Tutorial) return; if (fate.empty()) game.once("fate", "Your next hit is decided. The panel shows how many cats survive it."); while (int(fate.size()) < mods.fateN) fate.push_back(seeded::g("meas")()); }
const Player::Fate& Player::fateOf(double u) { for (auto& f : FATES) if ((u -= f.share) < 0) return f; return FATES[7]; }
bool Player::fits(double u) const { const Fate& f = fateOf(u); return n() >= f.least && n() <= f.most; }
string Player::fateShort(double u) { const Fate& f = fateOf(u); return f.most == ANY ? str("%d+", f.least) : f.least == f.most ? str("%d", f.least) : str("%d–%d", f.least, f.most); }
string Player::fateText(double u) { const Fate& f = fateOf(u); return (f.most == ANY ? str("%d or more", f.least) : f.least == f.most ? str("exactly %d", f.least) : str("%d to %d", f.least, f.most)) + " cats"; }

void Player::learn(double evidence) { // enough evidence is a reroll. While you hold as many as you can, nothing is gathered
  if (!run::is("qb") || game.mode != Mode::Arcade || rerolls >= mods.rerolls) return; evid += evidence * mods.evid; if (evid < cfg.evid.need) return;
  evid -= cfg.evid.need; rerolls++; feed("Reroll earned", "cyan", str("%d of %d", rerolls, mods.rerolls)); sfx("power");
}

// ----- measuring: the dice decide -----
void Player::measureHit(vector<int> set, const string& cause) {
  if (safe() || (meas && meas->blocking)) return;
  bool fixed = run::is("sd"); double roll; if (!fate.empty()) { roll = fate.front(); fate.erase(fate.begin()); } else roll = seeded::g("meas")(); // always one number, so that the n-th hit of a daily run rolls the same for everybody
  if (fixed && fits(roll) && int(set.size()) == n()) set.erase(set.begin()); // "safe" is a promise: when every cat is hit, one still gets away
  double total = norm(), p = 0; for (int i : set) p += cats[size_t(i)].weight() / total; p = clamp(p, 0, 1);
  auto& st = game.stats; bool arcade = game.mode == Mode::Arcade, sure = p >= 0.999999, die_ = game.mode != Mode::Tutorial && (sure || (fixed ? !fits(roll) : roll < p));
  st.measurements++; game.bossHits++;
  int again = 0; if (die_ && !fixed && rerolls > 0 && arcade) { // QBism: change your beliefs and roll again, until you live or have no rerolls left. A hit that is sure to kill takes one and always spares you
    while (die_ && rerolls > 0) { rerolls--; st.rerolls++; again++; die_ = !sure && seeded::g("meas")() < p; }
    if (!die_) banner("BELIEFS UPDATED", string(again > 2 ? "You decline three outcomes in a row. " : again > 1 ? "You decline two outcomes in a row. " : "You decline that outcome. ") + (rerolls ? str("%d reroll%s left.", rerolls, rerolls > 1 ? "s" : "") : string("The next wave brings one, or good flying does.")), 1.6);
    if (sure) { safeT = 1; volley::clear(x, y, 200, 0); return; }
  }
  if (die_ && !fixed && run::immortal > 0 && arcade) { // quantum immortality: you only experience the branch where you live
    run::immortal--; safeT = 1.4; volley::clear(x, y, 360, 0); banner("QUANTUM IMMORTALITY", "You only experience the branch where you survived." + (run::immortal ? str(" %d left.", run::immortal) : string()), 2);
    game.post.flashOf(0.6, 0.9, 1, 0.6); game.slowmo(0.8, 0.15); sfx("life"); feat("insured"); fx::ring(x, y, 10, 260, 0.8, Hue::mark, 5); return;
  }
  game.outcome(die_ ? p : 1 - p); const Cat b0 = cats[size_t(set.empty() ? 0 : set[0])]; auto& M = cfg.meas; bool recent = game.now - lastMeas < 2.5; lastMeas = game.now;
  meas = std::make_unique<Measurement>(); auto& m = *meas; m.p = p; m.out = die_; m.x = b0.x; m.y = b0.y; m.who = b0.name; m.yes = "DEAD"; m.no = "ALIVE"; m.cause = cause; m.n = n(); m.again = again;
  if (fixed) { m.decided = fateText(roll); m.needle = die_ ? 1 - p / 2 : (1 - p) / 2; } // the needle goes straight to where it was always going
  if (die_) {
    m.length = p >= 0.999 ? 0.6 : M.badDur; m.blocking = true; if (p < 0.999) game.slowmo(M.badDur, M.slow);
    lineage::lost(b0); lineage::died(b0.name, cause); die(cause, b0.x, b0.y); return;
  }
  // survived: the world nearly stops while the universe decides, then the cats that were hit are gone
  m.length = recent ? M.recentDur : M.dur; game.slowmo(m.length, recent ? M.recentSlow : M.slow);
  vector<int> keep; for (int i = 0; i < n(); i++) if (std::find(set.begin(), set.end(), i) == set.end()) keep.push_back(i);
  int count = n(); for (int i : set) vanish(Cat(cats[size_t(i)]), true, cause); collapseTo(keep);
  safeT = fixed ? cfg.player.invulnDecided : cfg.player.invulnAfterHit; if (fridge <= 0) coh = most(0, coh - cfg.coh.hitCost);
  st.survived++; happyT = 0.9; lineage::survived(cats, p); feed("Survived", "cyan", fixed ? "it needed " + m.decided : p >= 0.999 ? string("nobody dies in the tutorial") : "P(dead) was " + fmtFrac(p)); if (p > st.lucky.p) { st.lucky.p = p; st.lucky.cause = cause; st.lucky.wave = game.wave; st.lucky.n = count; }
  sfx("meas", p); sfx("survive", p); sound::meow("happy"); rumble(0.35, 90);
  if (run::is("cph")) game.collapseWave(b0.x, b0.y);
  if (mods.dutch) game.mult = least(cfg.multMax + 4, game.mult + 0.5);
  game.onSurvive(p);
}
bool Player::measureRegion(const std::function<bool(const Cat&)>& inside, double atX, double atY, const string& label) { // "are you in here?" No harm either way, but only one answer stays
  if (dead || n() <= 1 || (meas && meas->blocking)) return false;
  vector<int> in, out; double p = 0, total = norm(); for (int i = 0; i < n(); i++) if (inside(cats[size_t(i)])) { in.push_back(i); p += cats[size_t(i)].weight() / total; } else out.push_back(i);
  if (in.empty() || out.empty()) return false; // all on one side: nothing to learn
  bool yes = seeded::g("meas")() < p; game.outcome(yes ? p : 1 - p); for (int i : yes ? out : in) vanish(Cat(cats[size_t(i)]), false);
  meas = std::make_unique<Measurement>(); meas->what = Measurement::Region; meas->length = 0.6; meas->p = p; meas->out = yes; meas->x = atX; meas->y = atY; meas->yes = label.empty() ? "HERE" : label; meas->no = "NOT HERE";
  collapseTo(yes ? in : out); bool recent = game.now - lastMeas < 3; lastMeas = game.now; game.slowmo(recent ? 0.2 : 0.4, recent ? 0.5 : 0.25); sfx("shutter"); game.stats.observed++; return true;
}
void Player::measureAll(const string& reason) { // decoherence: exactly one cat stays
  if (dead || n() <= 1) return;
  double total = norm(), r = seeded::g("meas")(); int who = n() - 1; for (int i = 0; i < n(); i++) if ((r -= cats[size_t(i)].weight() / total) <= 0) { who = i; break; }
  const Cat c = cats[size_t(who)]; double p = c.weight() / total; game.outcome(p); int count = n();
  for (int i = 0; i < count; i++) if (i != who) vanish(Cat(cats[size_t(i)]), false);
  meas = std::make_unique<Measurement>(); meas->what = Measurement::Full; meas->length = 0.75; meas->p = p; meas->out = true; meas->x = c.x; meas->y = c.y; meas->n = count; meas->cause = reason; meas->hue = hue(c);
  collapseTo({who}); game.slowmo(0.5, 0.2); sfx("decohere"); if (!reason.empty()) feed(reason, "chalk", "collapsed to one cat");
}
void Player::vanish(const Cat& c, bool red, const string& cause) { // a cat stops being real. Those that were hit are mourned by name; Many-Worlds keeps them as drones
  int h = red ? int(Hue::red) : hue(c); bool many = n() > 32;
  if (!many || red) { fx::burst(c.x, c.y, red ? 26 : 12, red ? 260 : 150, red ? Hues{Hue::red, Hue::white, h} : Hues(h), {.life = 0.6, .size = 4}); fx::ring(c.x, c.y, 6, red ? 60 : 34, 0.45, h, 2); }
  Ghost g; g.ox = world::dx(c.x - x); g.oy = world::dy(c.y - y); g.hue = hue(c); g.name = c.name; g.id = c.bits; g.vet = lineage::isVet(c.name); g.nameT = 2.5; if (run::is("mw") && game.mode == Mode::Arcade && drones() < mods.ghostMax) { g.life = g.whole = 1e9; g.drone = true; g.a = rnd() * TAU; }
  if (g.drone || laws::on(LawId::manyworlds)) ghosts.push_back(g);
  if (!red) return;
  auto& st = game.stats; st.catsLost++; if (st.lost.size() < 300) st.lost.push_back({c.name, cause, game.wave}); if (st.catsLost >= 50) feat("names");
  if (!lineage::lost(c)) feed(c.name + " collapsed", "red", causeShort(cause));
  lineage::died(c.name, cause);
}
void Player::collapseTo(const vector<int>& keep) { // these stay. Dimensions in which they no longer differ disappear, and the middle moves to theirs
  if (keep.empty()) return;
  vector<Cat> k; k.reserve(keep.size()); double cx = 0, cy = 0; for (int i : keep) { k.push_back(cats[size_t(i)]); cx += world::dx(k.back().x - x); cy += world::dy(k.back().y - y); }
  cx /= double(k.size()); cy /= double(k.size()); x += cx; y += cy; if (world::wrap) { x = world::inX(x); y = world::inY(y); } for (auto& c : k) { c.ox -= cx; c.oy -= cy; }
  for (int q = splits - 1; q >= 0; q--) {
    int v = k[0].bits >> q & 1; bool same = true; for (auto& c : k) same &= (c.bits >> q & 1) == v;
    if (same) { for (auto& c : k) c.bits = (c.bits & ((1 << q) - 1)) | c.bits >> (q + 1) << q; splits--; }
  }
  if (k.size() == 1) { splits = 0; k[0].bits = 0; }
  double s = 0; for (auto& c : k) s += c.weight(); s = std::sqrt(s); if (!s) s = 1; for (auto& c : k) { c.re /= s; c.im /= s; }
  cats = std::move(k);
}
void Player::die(const string& cause, double atX, double atY) { dead = true; respawnT = game.mode == Mode::Arcade ? 1.6 : 1; rumble(1, 380); game.onDeath(cause, atX, atY); }

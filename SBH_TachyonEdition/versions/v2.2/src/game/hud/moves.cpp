// Show, don't tell: what teaches by pointing at the cat instead of writing a paragraph.
//   words    a few of them beside the cat for a moment (a power-up, why a split didn't happen)
//   tips     a pulsing key and one word, the first few times a move would help, until you have used it often enough
//   strip    the four moves with their keys, lit when they are ready, and above it the power-ups with a draining bar
//   chips    one icon for every suspended law, at the left edge
#include "game/enemies/kinds.h"
#include "game/hud/hud.h"
#include "game/laws.h"
#include "game/tutorial.h"
#include "game/waves.h"
#include "meta/mods.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "platform/input.h"
#include "space/bullets.h"

namespace hud {
void addNews(const FeedLine&); void clearNews(); // log.cpp
struct Move { const char *id, *verb, *glyph; Act act; }; static const Move MOVES[4] = {{"split", "split", "Ĥ", Act::Split}, {"fold", "fold", "Ĥ†", Act::Fold}, {"focus", "focus", "◎", Act::Focus}, {"dash", "sprint", "»", Act::Dash}};
struct PowerIcon { const char *id, *glyph; Rgb col; double Player::* left; }; static const PowerIcon POWERS[4] = {{"boost", "Ĥ⁺", tint::gold, &Player::boost}, {"pierce", "T", tint::cyan, &Player::pierce}, {"fridge", "mK", hex(0xbfe9ff), &Player::fridge}, {"echo", "π", hex(0xc9a2ff), &Player::echo}};
static struct { string text; Rgb col; double t = 0, length = 0; } words; static struct { int move = -1; double t = 0, pause = 1.5; } tip_; static double red[4], whole[4], focusT = 0, farT = 0; static std::map<string, int> shown; static string chipsKey; static double chipsT = 0;

static int indexOf(const char* id) { for (int i = 0; i < 4; i++) if (!std::strcmp(MOVES[i].id, id)) return i; return -1; }
static int used(int move) { return std::as_const(save::d)["used"][MOVES[move].id].whole(); }
static void use(int move) { save::d["used"][MOVES[move].id] = used(move) + 1; if (tip_.move == move) tip_.move = -1; }
static bool tipsOn() { return settings.hints && game.mode == Mode::Arcade && game.playing() && !(announce::now && announce::now->card); }
void say(string s, Rgb col, double seconds) { if (game.mode != Mode::Attract) words = {std::move(s), col, 0, seconds}; }
static void offer(const char* id, const char* why) { // each reason at most twice a run, and never again once the move has been used a few times
  if (fateOn() && (!std::strcmp(id, "split") || (!std::strcmp(id, "fold") && std::strcmp(why, "coh")))) return; // what the next hit needs decides that
  int m = indexOf(id); if (m < 0 || tip_.move >= 0 || tip_.pause > 0 || !tipsOn() || used(m) >= (m == 2 ? 4 : 6)) return; if (int& n = shown[string(id) + why]; n >= 2) return; else n++; tip_ = {m, 0, 9};
}
const char* tipFor() { return game.mode == Mode::Tutorial ? tutorial::move() : tip_.move < 0 ? "" : MOVES[tip_.move].id; }

void load() {
  events::on<FeedLine>(addNews); events::on<Whisper>([](const Whisper& w) { say(w.text, w.hue == Hue::red ? tint::red : w.hue == Hue::gold ? tint::gold : w.hue == Hue::cyan ? tint::cyan : PAL[w.hue], w.seconds); }); events::on<Offer>([](const Offer& o) { offer(o.move, o.why); });
  events::on<Power>([](const Power& p) { for (int i = 0; i < 4; i++) if (!std::strcmp(POWERS[i].id, p.what)) whole[i] = player.*POWERS[i].left; });
  events::on<MoveDone>([](const MoveDone& d) {
    int m = indexOf(d.move); if (m < 0 || game.mode == Mode::Attract) return; if (!*d.why) { use(m); return; } red[m] = 0.5; if (m == 0 && !std::strcmp(d.why, "cool")) return;
    static const std::pair<const char*, const char*> WHY[] = {{"max", "max cats · fold first"}, {"coh", "not enough coherence"}, {"one", "one cat · split first"}, {"cool", "recharging"}}; for (auto& [id, s] : WHY) if (!std::strcmp(id, d.why)) say(s, tint::red, 1);
  });
  events::on<RunStarted>([](const RunStarted&) { reset(); });
}
void reset() { words = {}; tip_ = {}; shown.clear(); focusT = farT = 0; for (double& r : red) r = 0; clearNews(); chipsKey.clear(); }
Ready ready() { Player& P = player; return {!P.dead && P.splits < P.maxSplits() && (P.fridge > 0 || P.coh >= cfg.coh.minToSplit * mods.splitCost), !P.dead && P.splits > 0 && P.foldCd <= 0 && P.folding <= 0, !P.dead, !P.dead && P.dashCd <= 0 && (P.fridge > 0 || P.coh >= P.dashCost(0.4))}; }

void tickMoves(double dt) {
  if ((words.t += dt) > words.length) words.text.clear(); if (tip_.move >= 0 && (tip_.t += dt) > 3.2) tip_.move = -1; for (double& r : red) r = most(0, r - dt); if (!game.playing() || player.dead) return; Player& P = player;
  if (P.focusing && len(P.vx, P.vy) > 30 && (focusT += dt) > 1.5) { focusT = -1e9; use(2); } tip_.pause -= dt; if (!tipsOn()) return;
  if (!P.splits && director.phase == Director::Fight && director.t > 1.2 && !game.stats.splits) { offer("split", "start"); return; } if (P.splits && P.coh < 30 && P.fridge <= 0) { offer("fold", "coh"); return; }
  if (!P.splits) for (Enemy* e : game.enemies.list()) if (!e->dead && kinds::repairing(*e)) { offer("split", "logical"); return; }
  int near = 0; for (auto& b : bullets) if (b.delay <= 0 && !b.faint() && world::dist2(b.x, b.y, P.x, P.y) < 230 * 230 && ++near >= 7) break; if (near >= 7) { offer(!P.splits && used(0) < 6 ? "split" : "focus", "crowd"); return; }
  double close = 1e9; for (Enemy* e : game.enemies.list()) if (!e->dead && !e->harmless) close = least(close, world::dist2(e->x, e->y, P.x, P.y)); farT = !game.enemies.list().empty() && !game.boss && close > 760 * 760 ? farT + dt : 0; if (farT > 3) { farT = 0; offer("dash", "far"); }
}

double keycapWidth(Canvas& c, const string& s, double h) { c.font = label(h * 0.5, true); return most(h, c.measureText(s) + h * 0.7); }
double keycap(Canvas& c, const string& s, double x, double y, double h, Ink col, bool toLeft) { // a key drawn as a key; how wide it is
  double w = keycapWidth(c, s, h), x0 = toLeft ? x - w : x; c.fillStyle = ink(tint::glass, 0.9); c.strokeStyle = col; c.lineWidth = 1.5; c.beginPath(); c.roundRect(x0, y - h / 2, w, h, 5); c.fill(); c.stroke();
  c.fillStyle = col; c.align = Align::Center; c.base = Base::Middle; c.fillText(s, x0 + w / 2, y + 1); c.base = Base::Line; return w;
}
static string capOf(int i) { return input::touch ? MOVES[i].glyph : input::cap(MOVES[i].act); } string capOf(const char* move) { int i = indexOf(move); return i < 0 ? "" : capOf(i); }
void besideCat(Canvas& c) {
  if (player.dead || game.mode == Mode::Attract || game.countdown > 0) return; Vec p = cam.toPoint(cam.nearX(player.x), cam.nearY(player.y)) * (1 / at.size);
  if (!words.text.empty()) { double a = words.t < 0.12 ? words.t / 0.12 : clamp((words.length - words.t) / 0.3, 0, 1); c.alpha = a; Font f = label(11.5, true); c.font = f; double w = c.measureText(words.text) + 16; c.fillStyle = ink(tint::plate, 0.85); c.fillRect(p.x - w / 2, p.y - 66, w, 20); c.fillStyle = words.col; c.fillRect(p.x - w / 2, p.y - 66, 2, 20); text(c, words.text, p.x, p.y - 52, f, words.col, Align::Center); c.alpha = 1; }
  else if (tip_.move >= 0) { c.save(); c.alpha = clamp(least(tip_.t / 0.2, (3.2 - tip_.t) / 0.3), 0, 1); c.translate(p.x, p.y + 62); c.scale(1 + 0.08 * std::sin(game.now * 9)); keycap(c, capOf(tip_.move), 0, 0, 24, tint::gold, true); text(c, MOVES[tip_.move].verb, 10, 5, label(13, true), tint::gold); c.restore(); }
}
Box strip(Canvas& c, double b, const Vec* where) {
  if (game.mode == Mode::Attract && !arranging) return {}; Box box; double top = b;
  if (!input::touch && settings.strip) {
    Ready r = ready(); bool on[4] = {r.split, r.fold, true, r.dash}, act[4] = {false, false, player.focusing, player.sprinting}; double h = 22, gap = 14, w[4], total = -gap; for (int i = 0; i < 4; i++) { c.font = label(11, true); double k = most(h, c.measureText(capOf(i)) + h * 0.7); c.font = label(10.5, true); c.spacing = 1.2; w[i] = k + 6 + c.measureText(upper(MOVES[i].verb)); c.spacing = 0; total += w[i] + gap; }
    double x = at.w / 2 - total / 2, y = b - h / 2; box = {x, b - h, total, h};
    for (int i = 0; i < 4; i++) { bool bad = red[i] > 0; Ink col = bad ? ink(tint::red) : act[i] ? ink(tint::cyan) : on[i] ? ink(tint::chalk) : ink(tint::dim, 0.45); c.alpha = on[i] || bad ? 1 : 0.7; double k = keycap(c, capOf(i), x, y, h, col, false); text(c, upper(MOVES[i].verb), x + k + 6, y + 4, label(10.5, true), col, Align::Left, 1.2); x += w[i] + gap; } c.alpha = 1; top = b - h - 10;
  }
  int show[4], n = 0; for (int i = 0; i < 4; i++) { double v = player.*POWERS[i].left; if (v > 0 && v < 1e6) show[n++] = i; } bool demo = !n && arranging; if (demo) for (n = 0; n < 3; n++) show[n] = n; if (!n) return box;
  double s = 34, g = 10, total = n * s + (n - 1) * g, x = where ? where->x : at.w / 2 - total / 2; if (where) top = where->y; box = box.with({x, top - s, total, s + 6});
  for (int j = 0; j < n; j++) {
    int i = show[j]; auto& T = POWERS[i]; double left = player.*T.left, f = demo ? 0.65 : clamp(left / (whole[i] ? whole[i] : left), 0, 1); c.alpha = !demo && left < 2.5 && std::sin(game.now * 14) < 0 ? 0.45 : 1; c.fillStyle = ink(tint::glass, 0.85); c.fillRect(x, top - s, s, s); c.strokeStyle = T.col; c.lineWidth = 1.5; c.strokeRect(x + 0.5, top - s + 0.5, s - 1, s - 1);
    text(c, T.glyph, x + s / 2, top - s / 2 + 6, serif(T.glyph[0] == 'm' ? 14 : 17, true), T.col, Align::Center); c.fillStyle = ink(tint::chalk, 0.15); c.fillRect(x, top + 3, s, 3); c.fillStyle = T.col; c.fillRect(x, top + 3, s * f, 3); x += s + g;
  }
  c.alpha = 1; return box;
}
void lawChips(Canvas& c, double alpha) { // on a phone the names would cover too much of the play area, so there they leave after a few seconds
  if (laws::active.empty() || game.mode == Mode::Attract || alpha < 0.01) { if (alpha < 0.01) chipsKey.clear(); return; } string key; for (Law* l : laws::active) key += l->id + ","; if (key != chipsKey) { chipsKey = key; chipsT = game.now; }
  double y = at.low ? at.t + 80 : at.h * (at.narrow ? 0.3 : 0.36), q = at.low ? 11 : 13, names = at.narrow ? 0 : at.low ? clamp((5.5 + chipsT - game.now) / 0.6, 0, 1) : 1, L = at.l;
  faded(c, alpha, [&] { for (Law* l : laws::active) {
    c.fillStyle = ink(tint::glass, 0.72); c.dot(L + q, y, q); c.strokeStyle = tint::gold; c.lineWidth = 1.4; c.ring(L + q, y, q); text(c, l->glyph, L + q, y + (at.low ? 4 : 5), serif(countChars(l->glyph) > 2 ? 10 : 13, true), tint::gold, Align::Center);
    faded(c, names, [&] { string s = upper(l->name); c.font = label(9.5, true); c.spacing = 1.2; double w = c.measureText(s); c.spacing = 0; c.fillStyle = ink(tint::plate, 0.72); c.fillRect(L + 2 * q + 1, y - 9, w + 12, 18); text(c, s, L + 2 * q + 6, y + 4, label(9.5, true), tint::gold, Align::Left, 1.2); }); y += at.low ? 28 : 32;
  } });
}
}

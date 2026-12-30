#include "game/hud/hud.h"
#include "game/boss.h"
#include "game/laws.h"
#include "game/programme.h"
#include "game/waves.h"
#include "look/cats.h"
#include "meta/mods.h"
#include "meta/settings.h"
#include "platform/input.h"
#include "space/holes.h"
#include "space/particles.h"

namespace hud {
Frame at; Box boxes[3], bases[3], safe; bool arranging = false, hidden = false; double corner = 1e9; vector<std::function<void(Canvas&, const Frame&)>> extras; static bool vivid = false; // vivid: the setting for better readability
namespace tint { Rgb dim = hex(0x9a93c4); }
Box Box::with(const Box& o) const { if (!o.any()) return *this; if (!any()) return o; double x0 = least(x, o.x), y0 = least(y, o.y); return {x0, y0, most(x + w, o.x + o.w) - x0, most(y + h, o.y + o.h) - y0}; }

// ----- lettering -----
// The three letterings of the HUD: technical labels, serif text, and names written by hand. Nothing gets too small to read.
Font label(double s, bool bold) { return {bold ? Type::HudBold : Type::Hud, (vivid ? most(s, 11) : s) * 1.14}; }
Font serif(double s, bool bold, bool italic) { return {bold ? italic ? Type::TextBoldItalic : Type::TextBold : italic ? Type::TextItalic : Type::Text, vivid ? most(s, 13) : s}; }
Font hand(double s) { return {Type::HandBold, s * 1.26}; }
static void outlined(Canvas& c, std::string_view s, double x, double y) { if (vivid) { c.join = Join::Round; c.lineWidth = 3.2; c.strokeStyle = ink(Rgb{8, 6, 18}, 0.82); c.strokeText(s, x, y); } c.fillText(s, x, y); }
void text(Canvas& c, std::string_view s, double x, double y, Font f, Ink col, Align a, double spacing) { c.font = f; c.fillStyle = col; c.align = a; c.spacing = spacing; outlined(c, s, x, y); c.spacing = 0; }
vector<string> wrap(Canvas& c, const string& s, double width, Font f, double spacing) {
  c.font = f; c.spacing = spacing; vector<string> out; string line;
  for (auto& w : split(s, ' ')) { string t = line.empty() ? w : line + " " + w; if (!line.empty() && c.measureText(t) > width) { out.push_back(line); line = w; } else line = t; }
  if (!line.empty()) out.push_back(line); c.spacing = 0; return out;
}
vector<string> wrapTag(Canvas& c, const string& s, double width, Font f, double spacing) {
  vector<string> out; string line, rest = s; const string DOT = " · ";
  while (!rest.empty()) {
    size_t p = rest.find(DOT); string part = rest.substr(0, p); rest = p == string::npos ? "" : rest.substr(p + DOT.size()); string t = line.empty() ? part : line + DOT + part;
    c.font = f; c.spacing = spacing; double w = c.measureText(t); c.spacing = 0; if (w <= width) { line = t; continue; }
    if (!line.empty()) out.push_back(line); auto many = wrap(c, part, width, f, spacing); line = many.empty() ? "" : many.back(); for (size_t i = 0; i + 1 < many.size(); i++) out.push_back(many[i]);
  }
  if (!line.empty()) out.push_back(line); return out;
}
int paragraph(Canvas& c, const string& s, double x, double y, double width, double line, Font f, Ink col, Align a) { auto L = wrap(c, s, width, f); c.fillStyle = col; c.align = a; for (size_t i = 0; i < L.size(); i++) outlined(c, L[i], x, y + double(i) * line); return int(L.size()); }
void faded(Canvas& c, double alpha, const std::function<void()>& draw) { if (alpha <= 0.01) return; double was = c.fade; c.fade *= alpha; draw(); c.fade = was; }

// ----- the layout -----
double sizeNow() { double room = most(1, least(screen.w / 380, screen.h / 375)), text = clamp(settings.textSize, 0.8, 1.4); return clamp(settings.hudScale * least((1 + (text - 1) * 0.5) * (input::touch ? 1.06 : 1), room), 0.6, 1.6); }
static void measure() {
  double S = at.size = sizeNow(); at.w = screen.w / S; at.h = screen.h / S; at.narrow = at.w < 640; at.low = !at.narrow && at.h < 520; at.small = at.narrow || at.low;
  at.l = most(16, safe.x + 8) / S; at.r = at.w - most(16, safe.w + 8) / S; at.t = most(14, safe.y + 8) / S; at.b = at.h - most(14, safe.h + 8) / S; vivid = settings.highVis;
  tint::dim = mix(hex(vivid ? 0xc4bde8 : 0x9a93c4), PAL[Hue::hud], 0.3 * (paletteAge > 0 && PAL[Hue::hud] != tint::cyan)); // labels lean toward the palette
}
// One of the parts that the player can move, resize and fade in the settings
static void part(Canvas& c, int i, double x, double y, const std::function<Box(double)>& draw, double base = 1) {
  static const char* NAMES[] = {"hudPsi", "hudStrip", "hudFeed"}; double S = at.size, k = clamp(i == 0 ? settings.hudPsi : i == 1 ? settings.hudStrip : settings.hudFeed, 0.6, 1.8) * base, ox = 0, oy = 0; const Json& p = std::as_const(settings.hudPos)[NAMES[i]];
  if (p.size() == 2) { ox = p[0].num() * at.w; oy = p[1].num() * at.h; Box& b = bases[i]; if (b.any()) { ox = clamp(ox, (8 - b.x) / S, most(8 - b.x, screen.w - 8 - b.x - b.w) / S); oy = clamp(oy, (8 - b.y) / S, most(8 - b.y, screen.h - 8 - b.y - b.h) / S); } }
  c.save(); c.translate(x + ox, y + oy); c.scale(k); c.translate(-x, -y); c.fade *= clamp(std::as_const(settings.alpha)[NAMES[i]].num(1), 0.15, 1); Box r = draw(k); c.restore(); if (!r.any()) { boxes[i] = {}; return; }
  bases[i] = {(x + (r.x - x) * k) * S, (y + (r.y - y) * k) * S, r.w * k * S, r.h * k * S}; boxes[i] = bases[i]; boxes[i].x += ox * S; boxes[i].y += oy * S;
}
static double psiBase() { return !input::touch && !at.narrow ? 0.85 : 1; } // a little smaller on a computer
static void movable(Canvas& c, double psiAlpha, bool stripToo, double logAlpha) {
  auto& F = at; faded(c, psiAlpha, [&] { part(c, 0, F.l, F.b, [&](double) { return psi(c, F.l, F.b); }, psiBase()); });
  if (stripToo) { Vec top{F.l, F.t + 104}; bool up = F.narrow && input::touch; faded(c, psiAlpha, [&] { part(c, 1, up ? top.x : F.w / 2, up ? top.y : F.b, [&](double) { return strip(c, F.b, up ? &top : nullptr); }); }); }
  double b = logEmpty() && !splitsShown() && !arranging ? F.b : least(F.b, (corner - 14) / F.size); part(c, 2, F.r, b, [&](double k) { Box s = splits(c, F.r, b); return logAlpha < 1 || (F.narrow && game.mode == Mode::Tutorial) ? s : s.with(log(c, F.r, b, b - (b - F.t - (F.small ? 96 : 116)) / k)); });
}

string waveLabel() {
  auto& d = director.def; int bosses = std::max(1, int(bosses::ids().size()));
  switch (game.variant) {
    case Variant::Endless: return (game.daily.empty() ? "ENDLESS" : "DAILY · " + upper(game.daily)) + " · WAVE " + std::to_string(d.n);
    case Variant::Rush: return str("BOSS RUSH · %d OF %d", (d.n - 1) % bosses + 1, bosses) + (d.cycle ? str(" · CYCLE %d", d.cycle + 1) : "");
    case Variant::Programme: return programme::where();
    default: return str("CH. %s · WAVE %d OF %d", roman(d.chapter), d.n, int(config::campaign.size()));
  }
}
static string runLine(Canvas& c) { // "POSTDOC · ENDLESS · MANY-WORLDS"
  string s = upper(game.D.name) + (!game.daily.empty() ? " · DAILY" : game.variant == Variant::Endless ? " · ENDLESS" : game.variant == Variant::Rush ? " · BOSS RUSH" : ""); const School* S = run::schoolOf(run::school); if (!S) return s;
  string full = s + " · " + upper(S->name); c.font = label(9.5); c.spacing = 1.4; double end = at.l + c.measureText(full); c.spacing = 0; return at.low || end > at.w / 2 - (at.w >= 1100 ? 294 : 194) ? s + " · " + S->icon : full;
}
static void bossBar(Canvas& c, Enemy& b, double y, double& below) {
  auto& F = at; double w = least(560, F.w - 2 * F.l - (F.narrow ? 0 : 260)), x = F.w / 2 - w / 2; const char* weak = game.bossWindow(b); Boss& B = *b.boss;
  text(c, B.name, F.w / 2, y - 8, hand(F.narrow ? 14.5 : 20), tint::chalk, Align::Center);
  c.fillStyle = ink(tint::chalk, 0.12); c.fillRect(x, y, w, 7); c.fillStyle = c.linear(x, 0, x + w, 0, {{0, ink(PAL[PHASE_N / 2])}, {0.5, ink(tint::gold)}, {1, ink(tint::cyan)}}); c.fillRect(x, y, w * clamp(b.hp / b.maxHp, 0, 1), 7);
  c.fillStyle = hex(0x0c0a18); for (double p : B.phases) c.fillRect(x + w * p - 1, y - 2, 2, 11);
  if (weak) { c.strokeStyle = ink(tint::green, 0.6 + 0.4 * std::sin(game.now * 12)); c.lineWidth = 2; c.strokeRect(x - 3, y - 3, w + 6, 13); }
  text(c, weak ? string("◆ WEAK · ") + weak : string("ARMOURED"), x, y + 21, label(10, true), weak ? tint::green : tint::dim, Align::Left, 1.4);
  if (!B.moveName.empty()) { B.nameT += game.real; bool fresh = B.nameT < 2.5; c.alpha = fresh ? 1 : 0.55; text(c, upper(B.moveName), x + w, y + 21, label(10, true), fresh ? tint::gold : tint::dim, Align::Right, 1.4); c.alpha = 1; }
  int lines = 0; if (!game.bossSays.text.empty() && !settings.hudMinimal) if (double a = clamp(3 - game.bossSays.t, 0, 1); a > 0) { c.alpha = a; lines = paragraph(c, game.bossSays.text, F.w / 2, y + 40, F.w - 2 * F.l, F.narrow ? 15 : 17, serif(F.narrow ? 12 : 15), tint::dim); c.alpha = 1; }
  below = y + (lines ? 45 + 17 * lines : 42);
}

void draw(GpuCanvas& c) {
  measure(); if (hidden) return; for (Box& b : boxes) b = {}; auto& F = at; Game& g = game; bool playing = g.state == State::Playing, arcade = g.mode == Mode::Arcade, mini = settings.hudMinimal; auto scale = [&](double S) { c.m = Mat(); c.scale(screen.rs * S); };
  scale(1); if (g.mode != Mode::Attract) { fx::drawWords(c); speech(c); scale(1); } if (g.state == State::Title || g.state == State::Boot) { sticks(c); return; }
  markers(c); if (playing && settings.odds) danger(c); if (player.meas && !(player.dead && announce::now)) measurement(c); sticks(c); if (playing && input::mouse.here && !input::touch && !settings.autoAim) reticle(c);
  scale(F.size); tickMoves(g.real); const double L = F.l, T = F.t, mid = F.w / 2;
  if (vivid && (playing || g.state == State::Paused)) { // dark edges, so that the HUD never lies on something bright
    double top = F.narrow ? 150 : 104; auto s = [](double a) { return ink(Rgb{8, 6, 18}, a); }; c.fillStyle = c.linear(0, 0, 0, top, {{0, s(0.78)}, {0.6, s(0.42)}, {1, s(0)}}); c.fillRect(0, 0, F.w, top); c.fillStyle = c.linear(0, F.h - 86, 0, F.h, {{0, s(0)}, {1, s(0.7)}}); c.fillRect(0, F.h - 86, F.w, 86);
  }
  double right = F.narrow && !input::touch ? F.r : F.r - 50 / F.size; // the pause button has the corner
  if (g.countdown > 0) countdown(c); Announcement* card = announce::now && announce::now->card && !arranging ? announce::now.get() : nullptr;

  // score
  text(c, "SCORE", L, T + 10, label(10), tint::dim, Align::Left, 1.8); string score = fmtInt(g.score), mult = str("×%.2f", g.mult); double sy = T + (F.small ? 34 : 40);
  Font big = label(F.small ? 20 : 26, true); big.evenDigits = true; text(c, score, L, sy, big, tint::chalk); double mx = L + c.measureText(score) + 10; text(c, mult, mx, sy, label(F.small ? 12 : 15), tint::gold); double scoreR = mx + c.measureText(mult), lineR = L;
  Enemy* boss = g.boss && !g.boss->dead ? g.boss : nullptr;
  if (g.mode == Mode::Lab || g.mode == Mode::Tutorial) text(c, g.mode == Mode::Lab ? "Laboratory · infinite lives" : "Orientation", L, T + (F.small ? 54 : 62), serif(14), tint::dim);
  else if (arcade && !F.narrow && !mini && g.variant != Variant::Programme && !(F.low && (boss || card))) { string s = runLine(c); text(c, s, L, T + (F.low ? 52 : 60), label(9.5), PAL[std::max(0, hueByName(g.D.col))], Align::Left, 1.4); c.spacing = 1.4; lineR = L + c.measureText(s); c.spacing = 0; }

  // lives
  if (arcade) {
    int n = g.lives; double s = F.narrow ? 13 : F.low ? 15 : 19; for (int k = 0; k < 9; k++) { c.alpha = k < n ? 1 : 0.28; cats::draw(c, k < n ? 0 : int(Hue::dim), k < n ? cats::Open : cats::Dead, (F.narrow ? L + k * (s + 2) : right - (k + 1) * (s + 3) + 3) + s / 2, (F.narrow ? T + 44 : T) + s / 2, s); } c.alpha = 1;
    if (n > 9) { if (F.narrow) text(c, str("+%d", n - 9), L + 9 * (s + 2) + 4, T + 44 + s - 2, label(11), tint::chalk); else text(c, str("+%d", n - 9), right - 9 * (s + 3) - 6, T + s - 3, label(11), tint::chalk, Align::Right); }
    if (!F.small && !mini) text(c, str("%d MEASUREMENTS SURVIVED", g.stats.survived), right, T + s + 16, label(9.5), tint::dim, Align::Right, 1.2);
  }

  // which wave it is
  auto& d = director.def; double nameB = 0;
  if (director.has && arcade && !card) {
    if (F.narrow) { text(c, waveLabel(), F.r, T + 66, label(10), tint::gold, Align::Right, 1.6); if (d.boss.empty()) nameB = T + 82 + 15 * paragraph(c, d.name, F.r, T + 82, F.w * 0.5, 15, serif(12.5), tint::chalk, Align::Right); }
    else { // several laws make a long name. If it would touch the score or the lives it is left out: the icons on the left name each law anyway
      text(c, waveLabel(), mid, T + 10, label(10.5), tint::gold, Align::Center, 2);
      if (d.boss.empty()) { Font f = serif(F.low ? 15 : 17); c.font = f; double half = c.measureText(d.name) / 2 + 16; if (mid - half > most(scoreR, F.small ? 0 : lineR) && mid + half < (F.small ? right : right - 238)) text(c, d.name, mid, T + (F.low ? 29 : 32), f, tint::chalk, Align::Center); }
    }
    if (g.variant == Variant::Rush && !F.narrow) { int N = std::max(1, int(bosses::ids().size())), k = (d.n - 1) % N; for (int i = 0; i < N; i++) { c.fillStyle = i < k ? ink(tint::gold) : i == k ? ink(std::sin(g.now * 6) > 0 ? tint::pink : tint::chalk) : ink(tint::chalk, 0.2); c.fillRect(mid + (i - (N - 1) / 2.0) * 15 - 5, T + 18, 10, 4); } } // one mark for each boss
  }
  if (g.mode == Mode::Lab && !boss) { string s; for (Law* l : laws::active) s += (s.empty() ? "" : " + ") + l->name; if (s.empty()) s = "All laws in force"; if (F.narrow) paragraph(c, s, L, T + 78, F.w - 2 * L - 60, 16, serif(13), tint::chalk, Align::Left); else text(c, s, mid - 120, T + 22, serif(15), tint::chalk, Align::Center); }

  // the boss, and what the suspended law does, in plain words
  double y = F.narrow ? T + 140 : F.low ? T + 52 : T + 58; bool bar = boss && director.phase != Director::BossIntro; if (bar) bossBar(c, *boss, F.narrow ? T + 122 : g.variant == Variant::Rush ? T + 56 : T + 48, y);
  if (arcade && director.has && !card && !director.how.empty() && !mini) {
    double fade = clamp(13 - director.howT, 0, 1), a = !F.small && !boss ? 0.5 + 0.5 * fade : fade;
    if (a > 0.01) {
      double w = boss ? least(560, F.w - 2 * L) : F.narrow ? F.w - 2 * L : F.low ? least(520, most(260, F.w - 2 * (most(L + 190, lineR) + 22))) : F.w >= 1100 ? 560 : least(620, most(360, F.w - 2 * (lineR + 22))), y0 = boss ? y : F.narrow ? most(T + 132, nameB + 8) : F.low ? T + (mid - w / 2 - 14 < lineR ? 74 : 48) : F.w >= 1100 ? T + 54 : T + 72;
      auto lines = wrap(c, director.how, w, serif(F.narrow ? 12 : F.small ? 13 : 14)); double n = double(lines.size()); c.alpha = a * 0.85; c.fillStyle = ink(tint::glass, 0.55); c.fillRect(mid - w / 2 - 8, y0 - 14, w + 16, n * 17 + 8); c.alpha = a; c.fillStyle = hex(0xd4ccf2); c.align = Align::Center; for (size_t i = 0; i < lines.size(); i++) c.fillText(lines[i], mid, y0 + double(i) * 17); c.alpha = 1; y = y0 + n * 17 + 18;
    }
  }
  laws::hud(c, mid, y); if (bar && !F.low) boss->boss->hud(c, mid, y + laws::hudLines() * 24 + (F.narrow ? 4 : 0));

  // a card lies over the play area: what it would cover fades out while it is up
  double free = card ? 1 - cardAlpha() : 1, under = card && card->t < card->length / 2 ? 0 : free, low = card && card->experiment && F.h < 640 ? free : 1;
  bool strips = playing || g.state == State::Paused || arranging; movable(c, low, strips, under); if (strips) { lawChips(c, under); besideCat(c); }
  if (playing) offscreen(c); for (auto& f : extras) f(c, F);
  if (announce::now && !announce::now->card && !arranging) banner(c); if (card) hud::card(c);
  if (player.dead && playing && g.dyingT <= 0 && g.mode != Mode::Attract) text(c, "RE-ENTERING SUPERPOSITION…", mid, F.h * 0.62, label(12), tint::chalk, Align::Center, 2.5);
}
void setup(GpuCanvas& c) { measure(); c.m = Mat(); c.scale(screen.rs * at.size); movable(c, 1, true, 1); }
}

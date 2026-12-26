#include "platform/buzz.h"
#include "game/game.h"
#include "game/say.h"
#include "meta/settings.h"
#include "platform/app.h"
#include "platform/input.h"
#include "platform/phone.h"

namespace buzz {
namespace {
double lastRun = -1, lastPress = -1, lastGraze = -1, lastClick = -1;
const vector<int> NOPE = {14, 45, 14};
double amount() { return clamp(settings.vibAmt, 0, 1); }
int length(double strength) { return int(std::lround(10 + 45 * strength)); } // a phone can't buzz softly, only shortly
bool live() { return phone::is && settings.vibrate && input::touch && game.mode != Mode::Attract; }
bool soon(double& last, double gap) { double now = app::seconds(); if (last >= 0 && now - last < gap) return true; last = now; return false; }
bool justPressed() { return lastPress >= 0 && app::seconds() - lastPress < 0.14; } // the button has only just buzzed
void pattern(vector<int> p) { for (size_t i = 0; i < p.size(); i += 2) p[i] = int(std::lround(p[i] * (0.4 + 0.6 * amount()))); phone::buzz(p); }
void rumble(const Rumble& r) {
  if (!settings.vibrate || game.mode == Mode::Attract) return; // not for the title's demo
  input::rumble(r.strength, r.ms); if (!live() || justPressed() || soon(lastRun, 0.05)) return; double a = clamp(r.strength * amount(), 0, 1); if (a > 0.01) phone::buzz({int(std::lround(r.ms * least(1, a + 0.25)))});
}
// what a sound feels like: a strength, or a pattern
struct Feel { double strength; vector<int> pattern; };
const std::unordered_map<string, Feel>& feels() {
  static const std::unordered_map<string, Feel> F = {
    {"deny", {0, NOPE}}, {"split", {0.35, {}}}, {"foldStart", {0.3, {}}}, {"fold", {0.45, {}}}, {"pickup", {0.35, {}}}, {"power", {0.35, {}}}, {"life", {0, {30, 60, 50}}}, {"medal", {0, {20, 50, 30}}}, {"ach", {0, {20, 50, 30}}},
    {"decohere", {0.55, {}}}, {"respawn", {0.35, {}}}, {"glass", {0.6, {}}}, {"glassBig", {0.6, {}}}, {"graze", {0.14, {}}}, {"shutter", {0.25, {}}}, {"bossIntro", {0, {70, 90, 150}}}, {"bossPhase", {0.7, {}}}, {"clear", {0, {22, 60, 35}}}, {"event", {0.5, {}}},
    {"boom", {0.6, {}}}, {"thud", {0.45, {}}}, {"pop", {0.5, {}}}, {"rewind", {0.6, {}}}, {"roll", {0.4, {}}}, {"gate", {0.4, {}}}, {"erase", {0.4, {}}}};
  return F;
}
}
void start() { events::on<Rumble>(rumble); }
void sfx(const char* name, double value) {
  if (!live()) return; auto it = feels().find(name); if (it == feels().end()) return; const string n = name; if (n == "graze" && soon(lastGraze, 0.14)) return;
  if (!it->second.pattern.empty()) { if (n == "deny" && justPressed()) return; lastRun = app::seconds(); if (n == "deny") phone::buzz(NOPE); else pattern(it->second.pattern); return; }
  if (justPressed() || soon(lastRun, 0.05)) return; double k = it->second.strength + (n == "fold" ? least(0.4, most(1, value) * 0.04) : 0), a = clamp(k, 0, 1) * amount(); if (a > 0.01) phone::buzz({length(a)});
}
void press(const char* what, bool can) {
  if (!phone::is || !settings.vibrate) return; lastPress = lastRun = app::seconds(); if (!can) { phone::buzz({16, 50, 16}); return; }
  const string w = what; double a = (w == "split" ? 0.5 : w == "fold" ? 0.62 : w == "dash" ? 0.36 : w == "focus" ? 0.26 : 0.4) * amount(); if (a > 0.01) phone::buzz({length(a)});
}
void click(const char* kind) {
  if (!phone::is || !settings.uiHaptics || !input::touch || soon(lastClick, 0.04)) return; const string k = kind; if (k == "nope") { phone::buzz(NOPE); return; }
  double a = (k == "tick" ? 0.14 : k == "back" ? 0.24 : k == "select" ? 0.38 : k == "on" || k == "off" ? 0.42 : k == "confirm" ? 0.62 : 0.3) * amount(); if (a > 0.01) phone::buzz({length(a)});
}
}

// The sound effects. Most of them are rows of numbers in data/sound/sfx.json; those that depend on something ("how many
// cats?") are put together here.  A row is ["o", wave, tone, at, length, loudness, attack, {to, glide, lp, lpTo, q, rev, del, detune}]
//                                   or ["n", at, length, loudness, filter, from Hz, to Hz, q], filtered noise.
#include "core/files.h"
#include "core/text.h"
#include "game/game.h"
#include "meta/settings.h"
#include "platform/buzz.h"
#include "sound/mixer.h"
#include "sound/orchestra.h"
#include "sound/score.h"
#include "sound/sound.h"

namespace {
struct Part { bool noise = false; tones::Wave wave = tones::Sine; Filter::Kind filter = Filter::Low; double hz = 440, at = 0, length = 0.1, loud = 0.1, attack = 0.003, to = 0, glide = 0, lp = 0, lpTo = 0, q = 1, room = 0, echo = 0, cents = 0; };
struct Effect { int gap = 0; vector<Part> parts; double last = -1e9; }; // gap: not again within so many thousandths of a second
std::unordered_map<string, Effect> effects; struct Takes { vector<std::unique_ptr<Recording>> all; const Recording* last = nullptr; }; std::unordered_map<string, Takes> takes; std::unordered_map<string, std::pair<string, double>> recorded; std::unordered_map<string, double> lastTime;

tones::Wave waveOf(const string& s) { return s == "sine" ? tones::Sine : s == "triangle" ? tones::Triangle : s == "square" ? tones::Square : tones::Saw; }
double toneOf(const Json& j) { return j.isText() ? hertz(atof(j.text().c_str() + 1)) : j.num(); } // "m69" is a note, 440 is Hertz
Part partOf(const Json& p) {
  Part a; if (p[0].text() == "n") { a.noise = true; a.at = p[1].num(); a.length = p[2].num(); a.loud = p[3].num(); string f = p[4].text(); a.filter = f == "highpass" ? Filter::High : f == "bandpass" ? Filter::Band : Filter::Low; a.hz = p[5].num(); a.to = p[6].num(); a.q = p[7].num(0.8); return a; }
  const Json& o = p[7]; a.wave = waveOf(p[1].text()); a.hz = toneOf(p[2]); a.at = p[3].num(); a.length = p[4].num(); a.loud = p[5].num(); a.attack = p[6].num(0.003); a.to = toneOf(o["to"]); a.glide = o["glide"].num(); a.lp = o["lp"].num(); a.lpTo = o["lpTo"].num(); a.q = o["q"].num(1); a.room = o["rev"].num(); a.echo = o["del"].num(); a.cents = o["detune"].num(); return a;
}
Part note(tones::Wave w, double midi, double at, double length, double loud, double attack = 0.003, double room = 0, double echo = 0) { Part p; p.wave = w; p.hz = hertz(midi); p.at = at; p.length = length; p.loud = loud; p.attack = attack; p.room = room; p.echo = echo; return p; }
Part tone(tones::Wave w, double hz, double at, double length, double loud, double attack = 0.003, double to = 0) { Part p; p.wave = w; p.hz = hz; p.at = at; p.length = length; p.loud = loud; p.attack = attack; p.to = to; return p; }
Part hiss(double at, double length, double loud, Filter::Kind f, double hz, double to = 0, double q = 0.8) { Part p; p.noise = true; p.at = at; p.length = length; p.loud = loud; p.filter = f; p.hz = hz; p.to = to; p.q = q; return p; }
Part low(Part p, double lp, double lpTo = 0) { p.lp = lp; p.lpTo = lpTo; return p; }

bool quiet() { return !settings.sound; }
bool can(const string& name, double gap) { double t = game.now * 1000, &last = lastTime.try_emplace(name, -1e9).first->second; if (t - last < gap && t >= last) return false; last = t; return true; }
void play(const Part& p, double in = 0.005, bool menu = false) {
  const bool demo = game.mode == Mode::Attract && !menu; Voice v; double t = p.at, L = p.length; v.start = t; v.to(demo ? Bus::Demo : Bus::Effects).to(demo ? Bus::DemoRoom : Bus::Room, p.room).to(demo ? Bus::DemoEcho : Bus::Echo, p.echo); double a = p.noise ? 0.003 : p.attack; v.loud.set(t, 1e-4).line(t + a, p.loud).slide(t + a + L, 1e-4);
  if (p.noise) { v.source = Voice::Noise; v.pos = rnd(1.5) * RATE; v.filter.kind = p.filter; v.filter.q = float(p.q); v.cutoff.set(t, p.hz); if (p.to > 0) v.cutoff.slide(t + L, p.to); v.stop = t + L + 0.05; }
  else { v.wave = p.wave; double k = p.cents ? std::exp2(p.cents / 1200) : 1; v.pitch.set(t, p.hz * k); if (p.to > 0) v.pitch.slide(t + (p.glide > 0 ? p.glide : L), most(1, p.to) * k); if (p.lp > 0) { v.filter.kind = Filter::Low; v.filter.q = float(p.q); v.cutoff.set(t, p.lp); if (p.lpTo > 0) v.cutoff.slide(t + L, p.lpTo); } v.stop = t + a + L + 0.05; }
  mixer::send(v, in);
}
bool playTake(const string& name, double room, double in = 0.005) { // a recording, never the same one twice in a row, and always a little higher or lower
  auto it = takes.find(name); if (it == takes.end()) return false; auto& T = it->second; vector<const Recording*> can; for (auto& r : T.all) if (r->state == 2 && (r.get() != T.last || T.all.size() == 1)) can.push_back(r.get()); if (can.empty()) return false; const Recording* r = T.last = looks().pick(can);
  const bool demo = game.mode == Mode::Attract; Voice v; v.source = Voice::Record; v.rec = r->number ? reinterpret_cast<const Recording*>(intptr_t(r->number)) : r; v.rate = rnd(0.95, 1.05); v.loud = Curve(1); v.to(demo ? Bus::Demo : Bus::Effects).to(demo ? Bus::DemoRoom : Bus::Room, room); mixer::send(v, in); return true;
}

// the effects that depend on something
vector<Part> madeUp(const string& name, double n) {
  using namespace tones; vector<Part> p; auto run = [&](Wave w, std::initializer_list<double> notes, double step, double length, double loud, double room, double echo = 0, double lp = 0) { int k = 0; for (double m : notes) { Part q = note(w, m, k++ * step, length, loud, 0.003, room, echo); q.lp = lp; p.push_back(q); } };
  if (name == "split") { static const double ROOT[] = {69, 73, 76, 81, 85}; double r = ROOT[std::clamp(int(n) - 1, 0, 4)] + 12; run(Square, {r, r + 4, r + 7}, 0.035, 0.12, 0.07, 0.4, 0.25, 4200); p.push_back(hiss(0, 0.25, 0.05, Filter::High, 2000, 9000)); }
  else if (name == "fold") { p = {tone(Sine, 140, 0, 0.7, 0.5, 0.002, 32), hiss(0, 0.5, 0.22 + least(0.2, (n ? n : 2) * 0.01), Filter::Low, 1800, 90)}; for (double m : {69, 73, 76, 81}) p.push_back(low(note(Saw, m, 0, 0.6, 0.05, 0.004, 0.6), 3000, 400)); }
  else if (name == "survive") { double l = n < 0.2 ? 12 : 0; run(Triangle, {69 + l, 73 + l, 76 + l, 81 + l}, 0.04, 0.9, 0.09, 0.7); p.push_back(note(Sine, 93 + l, 0.12, 1.1, 0.05, 0.004, 0.8, 0.4)); } // the less likely, the higher
  else if (name == "graze") p = {tone(Sine, 2600 + rnd(400), 0, 0.03, 0.03, 0.001)};
  else if (name == "gate") { for (int k = 0; k < 6; k++) p.push_back(low(tone(Square, 200 + rnd(1600), k * 0.035, 0.04, 0.06, 0.001), 5000)); p.push_back(hiss(0, 0.2, 0.1, Filter::High, 1500)); }
  else if (name == "roll") { static const double M[] = {57, 64, 69, 71, 74, 76}; double m = M[(std::max(1, int(n)) - 1) % 6]; static const double BELL[][3] = {{0, 1.8, 0.1}, {12, 1.4, 0.06}, {19, 0.9, 0.035}, {24, 0.7, 0.025}}; for (auto& b : BELL) p.push_back(note(Sine, m + b[0], 0.03, b[1], b[2], 0.004, 0.7)); if (n == 20) run(Triangle, {69, 76, 81, 88, 93}, 0.08, 1.4, 0.07, 0.8); } // the number it rolled, as a bell
  else if (name == "glass" || name == "glassBig") { for (int k = 0; k < 7; k++) { Part q = tone(Sine, 2400 + rnd(3200), rnd(0.15), 0.25, 0.05, 0.001); q.room = 0.6; p.push_back(q); } p.push_back(hiss(0, 0.3, 0.2, Filter::High, 3000)); }
  else if (name == "meas") p = {note(Sine, n > 0.5 ? 57 : n > 0.2 ? 64 : 76, 0, 0.9, 0.12, 0.004, 0.8), note(Sine, n > 0.5 ? 60 : n > 0.2 ? 69 : 81, 0.02, 0.9, 0.08, 0.004, 0.8)};
  return p;
}
}

namespace sound {
void loadEffects() {
  const Json j = files::json("sound/sfx.json"); for (auto& name : j["effects"].keys()) { Effect e; for (auto& p : j["effects"][name]) if (p.isNum()) e.gap = p.whole(); else e.parts.push_back(partOf(p)); effects[name] = std::move(e); } effects["graze"].gap = 60; for (auto& name : j["recordings"].keys()) recorded[name] = {j["recordings"][name][0].text(), j["recordings"][name][1].num()};
  static const std::pair<const char*, int> TAKES[] = {{"meow-happy", 3}, {"meow-big", 2}, {"meow-sad", 2}, {"shutter", 2}, {"glass-small", 2}, {"glass-big", 1}, {"dice", 3}, {"dice-swell", 1}, {"dice-land", 2}, {"box-thud", 1}, {"box-open", 1}};
  for (auto& [name, n] : TAKES) for (int i = 1; i <= n; i++) { auto r = std::make_unique<Recording>(); r->file = str("%s-%d", name, i); orchestra::read(*r, "clips"); takes[name].all.push_back(std::move(r)); }
}
void hit(bool boss) { if (quiet() || !can("hit", 28)) return; play(hiss(0, 0.035, boss ? 0.09 : 0.06, Filter::High, 3000), 0); if (boss) play(low(tone(tones::Square, 180 + rnd(40), 0, 0.04, 0.03, 0.002), 900), 0); }
void explode(double r) { if (quiet() || !can("explode", 22)) return; double big = clamp(r / 40, 0.2, 1.5); play(hiss(0, 0.18 + big * 0.35, 0.16 + big * 0.12, Filter::Low, 2600 + big * 600, 120), 0); play(tone(tones::Sine, 110 + rnd(30), 0, 0.2 + big * 0.3, 0.25 * big + 0.08, 0.002, 38), 0); }
void shot(int n) { if (quiet() || !can("shot", n > 8 ? 38 : 55)) return; play(tone(tones::Triangle, 1500 + rnd(300) - std::min(n, 64) * 18, 0, 0.035, 0.045, 0.002, 600), 0); } // the more cats, the deeper, down to 64 cats. Beyond that it would fall below zero
void meow(const char* mood) { if (!quiet() && can("meow", 350)) playTake(string("meow-") + mood, 0.35, 0.01); }
void clip(const char* name, double room) { if (!quiet()) playTake(name, room); }
void drone(bool on) { // two deep tones that swell and sink
  static bool humming = false; if (on == humming) return; humming = on; if (!on) { mixer::release(77, 0.4); return; }
  for (int i = 0; i < 2; i++) { Voice v; v.tag = 77; v.wave = i ? tones::Triangle : tones::Sine; v.pitch = Curve(i ? 61.7 : 41); v.loud.set(0, 1e-4).slide(2, 0.16); v.sway.what = Sway::Loud; v.sway.hz = 0.21f; v.sway.depth = Curve(0.06); v.to(game.mode == Mode::Attract ? Bus::Demo : Bus::Effects); mixer::send(v); }
}
// The menus: a short click for every control, a different one for each broad kind.
//   tick: a slider's notch, light: a button, press: a held button on the glass, select: a tab or a choice, on and off: a switch, confirm: a main button, back, nope: something locked
void click(const char* kind) {
  buzz::click(kind);
  if (!settings.uiSounds || quiet()) return; string k = kind; double t = 0.004; static double last = -1; double now = mixer::seconds(); if (now - last < (k == "tick" ? 0.03 : 0.045) && now >= last) return; last = now; using namespace tones; auto P = [&](Part p) { play(p, t, true); };
  if (k == "tick") P(low(tone(Square, 3300, 0, 0.012, 0.018, 0.0006), 7000)); else if (k == "light") { P(hiss(0, 0.016, 0.05, Filter::Band, 3200, 0, 1.4)); P(tone(Sine, 1150, 0, 0.045, 0.06, 0.001, 760)); } else if (k == "press") { P(hiss(0, 0.012, 0.035, Filter::Band, 2400, 0, 1.2)); P(tone(Sine, 720, 0, 0.04, 0.045, 0.001, 520)); }
  else if (k == "select") { P(hiss(0, 0.01, 0.03, Filter::High, 6000)); P(note(Triangle, 86, 0, 0.05, 0.055, 0.002)); P(note(Sine, 98, 0.02, 0.07, 0.028, 0.002)); } else if (k == "on") { P(hiss(0, 0.01, 0.03, Filter::High, 5000)); P(note(Sine, 81, 0, 0.05, 0.06, 0.002)); P(note(Sine, 88, 0.045, 0.09, 0.065, 0.002)); }
  else if (k == "off") { P(hiss(0, 0.01, 0.025, Filter::High, 4000)); P(note(Sine, 86, 0, 0.05, 0.05, 0.002)); P(note(Sine, 79, 0.045, 0.09, 0.05, 0.002)); } else if (k == "confirm") { P(hiss(0, 0.014, 0.04, Filter::Band, 3000, 0, 1.2)); int i = 0; for (double m : {76, 83, 88}) P(note(Triangle, m, i++ * 0.026, 0.22, 0.05, 0.003, 0.3)); P(note(Sine, 100, 0.07, 0.25, 0.018, 0.004, 0.5)); }
  else if (k == "back") { P(hiss(0, 0.012, 0.035, Filter::Band, 2200, 0, 1.2)); P(note(Sine, 83, 0, 0.05, 0.05, 0.002)); P(note(Sine, 76, 0.04, 0.09, 0.045, 0.002)); } else if (k == "nope") { P(low(tone(Square, 150, 0, 0.06, 0.05, 0.002), 700)); P(low(tone(Square, 140, 0.085, 0.07, 0.05, 0.002), 650)); } else P(tone(Sine, 1000, 0, 0.04, 0.05, 0.001, 700));
}
}
void sfx(const char* name, double value) {
  buzz::sfx(name, value); if (quiet()) return; auto it = effects.find(name); if (it != effects.end() && it->second.gap && !can(name, it->second.gap)) return; if (auto r = recorded.find(name); r != recorded.end() && playTake(r->second.first, r->second.second)) return;
  if (it != effects.end() && !it->second.parts.empty()) for (auto& p : it->second.parts) play(p); else for (auto& p : madeUp(name, value)) play(p);
  if (!std::strcmp(name, "death") && game.mode != Mode::Attract) mixer::duck(1.6); // the demo behind the title dies often, and its music goes on
}

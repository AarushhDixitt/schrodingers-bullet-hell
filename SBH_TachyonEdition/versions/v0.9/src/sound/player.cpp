#include "sound/player.h"
#include "sound/orchestra.h"

double Song::stepLength() const { return 60 / (score->bpm * mood.tempo * (boss && mood.bossPhase >= 3 ? 1.08 : 1)) / score->div; }
void Song::begin(double t, double seconds) {
  next = from = t; gain.set(t, 0).line(t + seconds, 1); delayFor = least(0.9, 180 / score->bpm / score->div); for (auto& d : delay) d.assign(RATE, 0); dull.kind = Filter::Low; dull.q = 1; dull.tune(2200); level = wanted(); rng = Rng(u32(band) * 7919 + 17); started = true; // the echo comes three steps later
}
void Song::leave(double t, double tau) { gain.hold(least(t, from)); double v = clamp((t - from) / 0.6, 0, 1); gain = Curve(v); gain.toward(t, 0, tau); }
int Song::wanted() const { // how much of the orchestra plays. 1 calm, 2 a fight, 3 a crowded one; for a boss its phase
  if (boss && mood.bossPhase > 0) return std::clamp(int(mood.bossPhase), 1, 3); if (!mood.live) return score->id == "menu" ? 2 : 1 + round % 3; return boss ? 1 : std::clamp(int(mood.level), 1, 3);
}
void Song::note(const Strike& n, double t, double spb) {
  double pitch = n.dice ? n.six[rng.index(size_t(6))] : n.note; bool tuned = n.dice || n.note != 0; Played p; p.note = tuned ? pitch + lift : 0; p.t = t; p.v = clamp(n.v * rng.range(0.92, 1.06), 0.02, 1); p.band = band; p.what = &n.what; p.beat = score->bpm * mood.tempo / 60; p.from = n.from ? n.from + lift : 0;
  p.length = spb * n.len * (orchestra::at(n.who).kind == Instrument::Recorded ? 0.98 : 1); if (n.attack >= 0) p.attack = least(0.9, spb * n.attack); p.swell = n.swell; orchestra::play(n.who, p, rng);
}
void Song::play() { // the player's own file: a piece of it, at its own speed
  if (!tape->ready) return; const auto& v = tape->v; size_t n = v.size() / 2; double by = double(tape->rate) / RATE * mood.tempo; for (int i = 0; i < BLOCK; i++) { size_t a = size_t(tapeAt), b = (a + 1) % n; float f = float(tapeAt - double(a)) , k = 0.75f / 32768; out.l[i] += k * (float(v[a * 2]) * (1 - f) + float(v[b * 2]) * f); out.r[i] += k * (float(v[a * 2 + 1]) * (1 - f) + float(v[b * 2 + 1]) * f); tapeAt += by; if (tapeAt >= double(n)) tapeAt -= double(n); }
}
void Song::step() {
  if (tape) { next += stepLength(); return; }
  const Score& S = *score; double t = next, spb = stepLength(); int hot = boss ? int(mood.bossPhase) : 0; bool angrier = hot > phase && hot < 4 && S.jump[hot] >= 0; auto hit = [&](const char* who, const char* what, double note, double length, double v, double swell) { int i = orchestra::find(who); if (i < 0) return; string kind = what; Played p; p.note = note; p.t = t; p.length = length; p.v = v; p.swell = swell; p.what = &kind; p.band = band; orchestra::play(i, p, rng); };
  if (angrier && !roll && k % S.bar) { // the boss just got angrier: a drum roll up to the bar line, where the harder part starts
    double left = (S.bar - k % S.bar) * spb; roll = true; if (left > 0.3) { hit("snareRoll", "roll", 0, left, 0.42, 0.15); hit("timpaniRoll", "", 41 + ((S.root - 41) % 12 + 12) % 12, left, 0.6, 0.2); }
  } else if (roll && k % S.bar == 0) { roll = false; hit("cymbal", "crash", 0, 2, 0.5, -1); }
  if (k % S.bar == 0 && !mood.paused) {
    int lv = wanted(); bool first = k == 0; if (lv >= level) { level = lv; low = 0; } else if (++low >= 2) { level = lv; low = 0; }   // it grows at once, and thins out after two bars
    if (hot > 0) { int ph = std::min(hot, 3); if (ph > phase) { phase = ph; if (S.jump[ph] >= 0) { section = S.jump[ph]; k = 0; } } if (first || !k) lift = S.lift[ph]; }
  }
  const Section& sec = S.sections[size_t(S.form[size_t(section)])]; double late = S.swing && k % 2 ? spb * S.swing : 0; int cats = mood.live ? int(mood.cats) : 3;
  for (const Strike& n : sec.at[size_t(k)]) if (level >= n.at && level <= n.to && cats >= n.cats) note(n, t + late, spb);
  next += spb; if (++k >= sec.len) { k = 0; if (++section >= int(S.form.size())) { section = S.loop; round++; } }
}

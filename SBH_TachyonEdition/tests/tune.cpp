// Listening without loudspeakers: plays songs and effects into .wav files, as fast as it can.
//   test-tune --song ch1 --seconds 60 --out a.wav [--level 3 --phase 2 --cats 3 --live 1]     test-tune --sfx split --value 2 --out b.wav     test-tune --notes all > notes.txt
#include "core/files.h"
#include "core/jobs.h"
#include "core/log.h"
#include "core/text.h"
#include "game/game.h"
#include "sound/orchestra.h"
#include "sound/player.h"
#include "sound/sound.h"
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_timer.h>
#include <cstdio>
#include <map>

static void wav(const string& name, const vector<float>& v) {
  string s; auto put = [&](u32 x, int n) { for (int i = 0; i < n; i++) s += char(x >> (8 * i)); }; u32 bytes = u32(v.size() * 2); s += "RIFF"; put(36 + bytes, 4); s += "WAVEfmt "; put(16, 4); put(1, 2); put(2, 2); put(RATE, 4); put(RATE * 4, 4); put(4, 2); put(16, 2); s += "data"; put(bytes, 4); for (float x : v) put(u16(i16(clamp(x, -1, 1) * 32767)), 2); files::write(name, s);
}
int main(int n, char** arg) {
  std::map<string, string> o; for (int i = 1; i + 1 < n; i += 2) o[arg[i] + 2] = arg[i + 1]; auto num = [&](const char* k, double d) { return o.count(k) ? atof(o[k].c_str()) : d; }; files::init(); jobs::start(); orchestra::load();
  if (o.count("notes")) { for (auto& info : sound::songs()) { auto S = scores::read(info.id); if (!S) continue; for (auto& sec : S->sections) { std::printf("# %s %s %d\n", S->id.c_str(), sec.name.c_str(), sec.len); for (int k = 0; k < sec.len; k++) for (auto& e : sec.at[size_t(k)]) { std::printf("%d %s%s%s ", k, orchestra::at(e.who).name.c_str(), e.what.empty() ? "" : ".", e.what.c_str()); if (e.dice) for (int i = 0; i < 6; i++) std::printf("%s%g", i ? "/" : "", double(e.six[i])); else std::printf("%g", double(e.note)); std::printf(" %.3f %.4f %d %d %d %s %s %d %g\n", double(e.len), double(e.v), e.at, e.to, e.cats, e.attack < 0 ? "-" : fmtNum(e.attack).c_str(), e.swell < 0 ? "-" : fmtNum(e.swell).c_str(), int(e.big), double(e.from)); } } } jobs::stop(); return 0; }
  mixer::prepare(); sound::loadEffects(); mood.vol = 0.85f; mood.music = 0.54f; mood.effects = 0.9f; mood.live = num("live", 0) != 0; mood.level = int(num("level", 2)); mood.bossPhase = int(num("phase", 0)); mood.cats = int(num("cats", 3)); if (o.count("mix")) { mood.musicMix = 0.5f; mood.effectsMix = 1.15f; }
  double t0 = SDL_GetTicksNS() * 1e-9; if (o.count("song")) { auto S = scores::read(o["song"]); if (!S) return 1; orchestra::fetch(S->players); jobs::finish(); std::printf("reading %.2f s\n", SDL_GetTicksNS() * 1e-9 - t0); auto s = std::make_shared<Song>(); s->score = S; s->boss = startsWith(S->id, "boss:"); mixer::play(s, 1); } jobs::finish(); game.mode = Mode::Arcade; game.now = 100;
  if (o.count("sfx")) { string w = o["sfx"]; if (w == "hit") sound::hit(num("value", 0) != 0); else if (w == "shot") sound::shot(int(num("value", 1))); else if (w == "explode") sound::explode(num("value", 20)); else if (startsWith(w, "meow")) sound::meow(w.c_str() + 5); else sfx(w.c_str(), num("value", 0)); }
  vector<float> v(size_t(num("seconds", 4) * RATE) * 2); t0 = SDL_GetTicksNS() * 1e-9; mixer::render(v.data(), int(v.size() / 2)); double took = SDL_GetTicksNS() * 1e-9 - t0, sum = 0, top = 0; for (float x : v) { sum += x * x; top = most(top, std::fabs(x)); }
  std::printf("%.1f s of sound in %.2f s (%.1f%% of a core), loudness %.1f dB, peak %.2f\n", num("seconds", 4), took, 100 * took / num("seconds", 4), 10 * std::log10(sum / double(v.size()) + 1e-20), top); if (o.count("out")) wav(o["out"], v); jobs::stop(); return 0;
}

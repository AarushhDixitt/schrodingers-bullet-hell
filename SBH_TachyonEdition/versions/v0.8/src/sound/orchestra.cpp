#include "sound/orchestra.h"
#include "core/files.h"
#include "core/jobs.h"
#include "core/log.h"
#include "sound/score.h"
#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_STDIO
#include "dr_mp3.h"

namespace orchestra {
static vector<std::unique_ptr<Instrument>> all; static std::unordered_map<string, int> numbers;
static const char* const MACHINES[] = {"blip", "reply", "pulse", "tick", "theremin", "relay", "sonar", "acid", "wobble", "hum"}; // two readouts that answer each other, a soft sequencer, a Geiger counter, a theremin, the relays of an old computer, a sonar, two synth basses, the hum of a machine

void load() {
  if (!all.empty()) return; const Json j = files::json("sound/orchestra.json"); auto add = [&](const string& name, Instrument::Kind kind) -> Instrument& {
    auto I = std::make_unique<Instrument>(); I->name = name; I->kind = kind; const Json& s = j["seats"][name]; I->pan = float(s[0].num()); I->hall = float(s[1].num(0.5)); for (const char* e : {"blip", "reply", "sonar", "celesta"}) I->echoes |= name == e; numbers[name] = int(all.size()); all.push_back(std::move(I)); return *all.back(); };
  for (const char* d : {"k", "s", "h"}) add(d, Instrument::Drum); for (const char* m : MACHINES) add(m, Instrument::Machine);
  for (auto& name : j["instruments"].keys()) {
    const Json& J = j["instruments"][name]; Instrument& I = add(name, Instrument::Recorded); I.loud = J["g"].num(1); I.attack = J["a"].num(); I.release = J["r"].num(0.3); I.rings = J["k"].num(0.45); I.unpitched = J["u"].yes();
    for (auto& s : J["s"]) { auto r = std::make_unique<Recording>(); if (s[0].isText()) r->kind = s[0].text(); else r->note = s[0].num(); r->file = s[1].text(); r->start = s[2].num(); r->length = s[3].num(); r->loop0 = s[4].num(); r->loop1 = s[5].num(); r->cents = s[6].num(); I.takes.push_back(std::move(r)); }
  }
}
int find(const string& name) { auto it = numbers.find(name); return it == numbers.end() ? -1 : it->second; }
Instrument& at(int i) { return *all[size_t(i)]; }
int count() { return int(all.size()); }

void read(Recording& r, const string& folder) {
  int none = 0; if (!r.state.compare_exchange_strong(none, 1)) return;
  jobs::run([&r, folder] {
    string bytes = files::data("sound/" + folder + "/" + r.file + ".mp3"); drmp3_config c{}; drmp3_uint64 n = 0; drmp3_int16* pcm = bytes.empty() ? nullptr : drmp3_open_memory_and_read_pcm_frames_s16(bytes.data(), bytes.size(), &c, &n, nullptr); if (!pcm || !n) { logLine("can't read %s", r.file.c_str()); r.state = 3; return; }
    r.v.resize(size_t(n)); for (size_t i = 0; i < size_t(n); i++) { int sum = 0; for (u32 ch = 0; ch < c.channels; ch++) sum += pcm[i * c.channels + ch]; r.v[i] = i16(sum / int(c.channels)); } r.rate = int(c.sampleRate); drmp3_free(pcm, nullptr);
    double k = r.length > 0 && double(n) / r.rate - r.length > 0.015 ? 1105.0 / r.rate : 0; r.start += k; if (r.loop1 > 0) { r.loop0 += k; r.loop1 += k; } r.state = 2; // an mp3 can start with a little silence that its maker's program left there
  });
}
void fetch(const vector<int>& who) { for (int i : who) for (auto& r : at(i).takes) if (!r->state) read(*r, "orchestra"); }
bool loaded(const vector<int>& who) { for (int i : who) for (auto& r : at(i).takes) if (r->state < 2) return false; return true; }

// ----- playing -----
static Voice& seat(Voice& v, const Instrument& I, u8 band) { v.band = band; v.panned = true; v.pan = I.pan; v.to(Bus::Band).to(Bus::Hall, I.hall); if (I.echoes) v.to(Bus::BandEcho); return v; } // left or right, and how much of the hall you hear
static Voice hiss(double t, double length, double peak, Filter::Kind kind, double hz, double to, double q, Rng& r) {
  Voice v; v.source = Voice::Noise; v.pos = r() * RATE * 1.5; v.start = t; v.stop = t + length + 0.05; v.loud.set(t, 1e-4).line(t + 0.003, peak).slide(t + 0.003 + length, 1e-4); v.filter.kind = kind; v.filter.q = float(q); v.cutoff.set(t, hz); if (to > 0) v.cutoff.slide(t + length, to); return v;
}
static void drum(char what, const Played& p, Rng& r) { // the kit goes past the hall
  auto out = [&](Voice v) { v.band = p.band; v.to(Bus::Kit); mixer::add(v); }; double t = p.t, v = p.v;
  if (what == 'k') { Voice o; o.start = t; o.stop = t + 0.4; o.pitch.set(t, 150).slide(t + 0.11, 42); o.loud.set(t, 0.9 * v).slide(t + 0.36, 1e-4); out(o); out(hiss(t, 0.012, 0.1 * v, Filter::High, 3000, 0, 0.8, r)); }
  else if (what == 's') { out(hiss(t, 0.17, 0.3 * v, Filter::Band, 1900, 0, 0.7, r)); Voice o; o.wave = tones::Triangle; o.start = t; o.stop = t + 0.141; o.pitch.set(t, 190).slide(t + 0.09, 140); o.loud.set(t, 1e-4).line(t + 0.001, 0.18 * v).slide(t + 0.091, 1e-4); out(o); }
  else out(hiss(t, 0.035, 0.12 * v * 1.8, Filter::High, 7600, 0, 0.8, r));
}
static void machine(const Instrument& I, const Played& p, Rng& r) {
  const string& n = I.name; double t = p.t, v = p.v, loud = std::pow(v, 1.5), hz = p.note ? hertz(p.note) : 0, L = p.length; auto out = [&](Voice o) { seat(o, I, p.band); mixer::add(o); }; auto rand = [&](double a, double b) { return r.range(a, b); };
  if (n == "tick") { if (r() < v) out(hiss(t + rand(0, 0.05), 0.012, rand(0.05, 0.14), Filter::Band, rand(2200, 3400), 0, 2.5, r)); return; } // decays come when they come
  if (n == "relay") { out(hiss(t, 0.014, loud * 0.42, Filter::Band, rand(1500, 1700), 900, 2.2, r)); out(hiss(t + 0.03, 0.01, loud * 0.2, Filter::Band, rand(2300, 2600), 0, 3, r)); return; } // it closes, then lets go
  Voice o; o.start = t; o.loud.set(t, 0); auto low = [&](double q) { o.filter.kind = Filter::Low; o.filter.q = float(q); };
  if (n == "blip" || n == "reply") { o.loud.line(t + 0.004, loud * 0.3).toward(t + 0.012, 0, 0.055); o.stop = t + 0.5; o.pitch.set(t, hz * 1.5).slide(t + 0.012, hz); }
  else if (n == "pulse") { low(2); o.wave = tones::Saw; o.cutoff.set(t, 300 + 1500 * v).slide(t + 0.16, 260); o.pitch = Curve(hz); L = least(L, 0.1); o.loud.line(t + 0.006, loud * 0.34).toward(t + most(0.006, L), 0, 0.05); o.stop = t + L + 0.35; }
  else if (n == "sonar") { o.pitch.set(t, hz * 1.015).slide(t + 0.25, hz); o.loud.line(t + 0.012, loud * 0.3).toward(t + 0.03, 0, 0.28); o.stop = t + 1.6; }
  else if (n == "acid") { low(9); o.wave = tones::Saw; o.cutoff.set(t, hz * (2 + 9 * v)).slide(t + 0.2, hz * 1.6); o.pitch = Curve(hz); L = least(L, 0.5); o.loud.line(t + 0.006, loud * 0.26).toward(t + most(0.006, L), 0, 0.04); o.stop = t + L + 0.3; }
  else if (n == "wobble" || n == "hum") { // two waves a little out of tune with each other, behind a filter that opens and closes
    bool w = n == "wobble"; low(w ? 5 : 1); o.wave = tones::Saw; o.twin = true; o.cents = 7; o.pitch = Curve(hz); o.cutoff = Curve(hz * (w ? 5 : 3.2)); o.sway.what = Sway::Tone; o.sway.hz = float(w ? p.beat : 0.23); o.sway.depth = Curve(hz * (w ? 3.6 : 1.2)); double a = w ? 0.02 : least(0.6, L / 3), rel = w ? 0.06 : 0.25; o.loud.line(t + a, loud * (w ? 0.2 : 0.13)).toward(t + most(a, L), 0, rel); o.stop = t + L + rel * 5; }
  else { // the theremin slides from note to note, and its hand trembles
    low(1); o.wave = tones::Triangle; if (p.from) o.pitch.set(t, hertz(p.from)).toward(t + 0.02, hz, 0.045); else o.pitch = Curve(hz); o.cutoff = Curve(hz * 1.6); o.sway.what = Sway::Pitch; o.sway.hz = 5.3f; o.sway.depth.set(t, 0).line(t + least(0.5, L), 22); o.loud.toward(t, loud * 0.34, 0.045).toward(t + L, 0, 0.06); o.stop = t + L + 0.4; }
  out(o);
}
void play(int who, const Played& p, Rng& rng) {
  const Instrument& I = at(who); if (I.kind == Instrument::Drum) { drum(I.name[0], p, rng); return; } if (I.kind == Instrument::Machine) { machine(I, p, rng); return; }
  const Recording* s = nullptr; if (I.unpitched) { const Recording* can[8]; int n = 0; for (auto& r : I.takes) if (n < 8 && (!p.what || p.what->empty() || r->kind == *p.what)) can[n++] = r.get(); if (n) s = can[rng.index(size_t(n))]; } else for (auto& r : I.takes) if (!s || std::abs(r->note - p.note) < std::abs(s->note - p.note)) s = r.get(); // the recording nearest to this note
  if (!s || s->state != 2) return; double L = p.length, v = p.v, peak = I.loud * std::pow(v, 1.5) * (I.unpitched ? 1 : std::exp2(-most(0, p.note - 74) / 14)), t = p.t + rng() * 0.012; bool held = s->loop1 > 0, brief = held && L < 0.3; // high notes cut through by themselves, so they are played softer. Nobody plays exactly on time
  double a = p.attack >= 0 ? p.attack : brief ? 0.006 : I.attack > 0 ? I.attack : 0.012; bool soft = a > 0.05 && p.swell < 0; Voice o; o.source = Voice::Record; o.rec = s; o.start = t; o.pos = (s->start + (brief ? 0.05 : 0)) * s->rate; o.rate = I.unpitched ? rng.range(0.97, 1.03) : std::exp2((p.note - s->note - s->cents / 100) / 12); o.loud.set(t, 0); // a short note skips the slow start of the bow
  if (soft) o.loud.toward(t, peak, a / 3); else { o.loud.line(t + a, p.swell >= 0 ? peak * p.swell : peak); if (p.swell >= 0) o.loud.line(t + L, peak); }
  if (held) { o.loops = true; double r = brief ? 0.09 : soft ? most(I.release, a * 1.05) : I.release; if (soft) L += a * 0.35; o.loud.toward(t + most(L, soft ? 0 : a), 0, r / 3); o.stop = t + L + r * 1.8; } // a slow note fades out while the next one fades in, so the chord never thins
  else if (!I.unpitched) { L = most(L, I.rings); if (L < s->length - 0.3) { o.loud.toward(t + L, 0, 0.13); o.stop = t + L + 0.6; } } // plucked: it rings, then is damped
  if (v < 0.8 && !I.unpitched) { o.filter.kind = Filter::Low; o.filter.q = 0.3f; o.cutoff = Curve(most(p.note ? hertz(p.note) * 3 : 0, 1500 * std::exp2(v * 3.4))); } // played softer, an instrument is also darker
  seat(o, I, p.band); mixer::add(o);
}
}

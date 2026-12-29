#include "sound/mixer.h"
#include "core/log.h"
#include "core/rng.h"
#include "sound/orchestra.h"
#include "sound/player.h"
#include "sound/reverb.h"
#include <SDL3/SDL.h>
#if defined(__SSE__) || defined(_M_X64)
#include <xmmintrin.h>
#endif

Mood mood;
namespace mixer {
namespace {
constexpr int VOICES = 400; Voice voices[VOICES]; int count = 0;                // the first `count` are playing
std::atomic<double> clockNow{0}; std::atomic<float> busy{0}; double now = 0; SDL_AudioStream* stream = nullptr; vector<float> noise;

// ----- notes from the game to the sound thread: a ring that one side only fills and the other only empties -----
struct Order { enum What : u8 { Play, Release, Duck, Music } what = Play; Voice v; double a = 0, b = 0; int tag = 0; std::shared_ptr<Song> song; };
constexpr u32 RING = 256; vector<Order> ring(RING); std::atomic<u32> head{0}, tail{0};
void post(Order o) { u32 h = head.load(std::memory_order_relaxed); if (h - tail.load(std::memory_order_acquire) >= RING) return; ring[h % RING] = std::move(o); head.store(h + 1, std::memory_order_release); }

// ----- songs: the one that plays, and those that are on their way out -----
vector<std::shared_ptr<Song>> songs; std::shared_ptr<Song> current, waiting; double waitingIn = 0.6; u8 bands = 0;
Song* songOf(u8 band) { for (auto& s : songs) if (s->band == band) return s.get(); return nullptr; }
void handOver(std::shared_ptr<Song> s, double comeIn) {                         // the old song goes on for two more seconds while it fades, and the new one comes in on its beat
  double from = now + 0.1; if (current && current->started) {
    Song& old = *current; double t = most(old.next, now); from = t; for (int i = 0; from < now + 0.15 && i < 64; i++) from += old.stepLength(); old.leave(from + (s && s->boss ? 0 : 0.2), s && s->boss ? 0.35 : 0.5); old.end = from + 2.2; }
  current = std::move(s); if (!current) return; current->band = ++bands; current->begin(from, comeIn); songs.push_back(current);
}

// ----- the buses -----
Block effects, demo, room, echo, bandSum, hallSum, kitSum, dry, wet, music; Block* busOf(const Voice& v, Bus b) {
  switch (b) { case Bus::Effects: return &effects; case Bus::Demo: return &demo; case Bus::Room: return &room; case Bus::Echo: return &echo; default: break; } Song* s = songOf(v.band); if (!s) return nullptr;
  return b == Bus::Band ? &s->out : b == Bus::Hall ? &s->hall : b == Bus::Kit ? &s->kit : b == Bus::BandEcho ? &s->echo : nullptr;
}
Reverb hall, chamber; Filter desk, lowpass, echoDull; struct Level { double v = 0; double to(double goal, double tau) { double was = v; v += (goal - v) * (1 - std::exp(-double(BLOCK) / RATE / tau)); return was; } }; // moves softly toward a goal
Level volume, musicVol, effectsVol, musicMix, effectsMix, damp, pan; Curve tone(18000); bool wasPaused = false; float ringL[128]{}, ringR[128]{}; int ringAt = 0;

// One voice, for one block. False when it is over.
bool speak(Voice& v) {
  double t0 = now, end = now + double(BLOCK) / RATE; if (v.start >= end) return true; if (v.stop <= t0) return false; alignas(32) float x[BLOCK]; int a = v.start > t0 ? std::clamp(int((v.start - t0) * RATE + 0.5), 0, BLOCK) : 0, b = v.stop < end ? std::clamp(int((v.stop - t0) * RATE), a, BLOCK) : BLOCK; std::fill(x, x + a, 0.0f); std::fill(x + b, x + BLOCK, 0.0f);
  auto time = [&](int i) { return t0 + double(i) / RATE; }; double g = v.loud.at(time(a)); auto sway = [&](double t) { return v.sway.depth.at(t) * std::sin(TAU * v.sway.hz * (t - v.start)); };
  for (int i = a; i < b;) {
    int n = std::min(STEP_N, b - i); double t = time(i); float* y = x + i;
    if (v.source == Voice::Tone) {
      double hz = v.pitch.at(t); if (!(hz > 1)) hz = 1; /* also if it isn't a number: a wave can't be read backwards */ double cents = v.sway.what == Sway::Pitch ? sway(t) : 0; auto wave = [&](double& ph, double c, bool add) { double f = c ? hz * std::exp2(c / 1200) : hz, d = f / RATE * tones::SIZE; const float* w = tones::table(v.wave, f); double p = ph; for (int j = 0; j < n; j++) { int k = int(p); float u = float(p - k), s = w[k] + (w[k + 1] - w[k]) * u; y[j] = add ? y[j] + s : s; p += d; if (p >= tones::SIZE) p -= tones::SIZE * std::floor(p / tones::SIZE); } ph = p; };
      wave(v.phase, cents + v.cents, false); if (v.twin) wave(v.phase2, cents - v.cents, true);
    } else if (v.source == Voice::Noise) { size_t k = size_t(v.pos) % noise.size(); for (int j = 0; j < n; j++) { y[j] = noise[k]; if (++k == noise.size()) k = 0; } v.pos = double(k); }
    else { const Recording& R = *v.rec; const i16* s = R.v.data(); int N = int(R.v.size()); double p = v.pos, d = v.rate * R.rate / RATE, l0 = R.loop0 * R.rate, l1 = R.loop1 * R.rate; constexpr float K = 1 / 32768.0f;
      for (int j = 0; j < n; j++) { if (v.loops && p >= l1) p -= l1 - l0; int k = int(p); if (k + 2 >= N) { std::fill(y + j, y + n, 0.0f); v.stop = 0; break; } float u = float(p - k), m = k ? s[k - 1] : s[k], c = s[k], e = s[k + 1], f = s[k + 2]; y[j] = K * (c + 0.5f * u * (e - m + u * (2 * m - 5 * c + 4 * e - f + u * (3 * (c - e) + f - m)))); p += d; } v.pos = p; } // a smooth curve through four neighbours
    if (v.filter.kind) { bool moves = !v.cutoff.still() || v.sway.what == Sway::Tone; if (moves || !v.tuned) { v.filter.tune(v.cutoff.at(t) + (v.sway.what == Sway::Tone ? sway(t) : 0)); v.tuned = true; } v.filter.run(y, n); }
    double g1 = v.loud.at(time(i + n)) + (v.sway.what == Sway::Loud ? sway(time(i + n)) : 0); float h = float(g), dh = float((g1 - g) / n); for (int j = 0; j < n; j++, h += dh) y[j] *= h; g = g1; i += n;
  }
  float L = 1, R = 1; if (v.panned) { double w = (v.pan + 1) * PI / 4; L = float(std::cos(w)); R = float(std::sin(w)); }
  for (int i = 0; i < v.nSends; i++) { auto& s = v.sends[i]; double k = s.k; Bus to = s.to; if (to == Bus::DemoRoom) { to = Bus::Room; k *= 0.07; } else if (to == Bus::DemoEcho) { to = Bus::Echo; k *= 0.07; } Block* B = busOf(v, to); if (!B) continue; float l = float(L * k), r = float(R * k); for (int j = a; j < b; j++) { B->l[j] += x[j] * l; B->r[j] += x[j] * r; } }
  return v.stop > end;
}

// ----- the compressor at the end: when a lot happens at once, everything gets a little quieter, and small things come forward. The same one that browsers have -----
struct Compressor {
  static constexpr double THRESHOLD = -16, KNEE = 10, RATIO = 4; static double lin(double db) { return std::pow(10, db / 20); } static double db(double v) { return v > 0 ? 20 * std::log10(v) : -1000; }
  double k = 5, start = lin(THRESHOLD), kneeEnd = lin(THRESHOLD + KNEE), kneeOut = 0, makeup = 1, average = 0, gain = 1, deepest = -1, poly[5]{}; static constexpr int AHEAD = int(0.006 * RATE); float dl[AHEAD]{}, dr[AHEAD]{}; int at = 0;
  double knee(double x, double k) const { return x < start ? x : start + (1 - std::exp(-k * (x - start))) / k; }
  double shape(double x) const { return x < kneeEnd ? knee(x, k) : lin(kneeOut + (db(x) - (THRESHOLD + KNEE)) / RATIO); }
  Compressor() {
    double lo = 0.1, hi = 10000; for (int i = 0; i < 15; i++) { double x = kneeEnd, s = (db(knee(x * 1.001, k)) - db(knee(x, k))) / (db(x * 1.001) - db(x)); if (s < 1 / RATIO) hi = k; else lo = k; k = std::sqrt(lo * hi); } kneeOut = db(knee(kneeEnd, k)); makeup = std::pow(1 / shape(1), 0.6);
    double r = 0.2 * RATE, y1 = r * 0.09, y2 = r * 0.16, y3 = r * 0.42, y4 = r * 0.98; poly[0] = y1; poly[1] = -1.5788320352845888 * y1 + 2.3305837032074286 * y2 - 0.9141194204840429 * y3 + 0.1623677525612032 * y4; poly[2] = 0.5334142869106424 * y1 - 1.272736789213631 * y2 + 0.9258856042207512 * y3 - 0.18656310191776226 * y4;
    poly[3] = 0.08783463138207234 * y1 - 0.1694162967925622 * y2 + 0.08588057951595272 * y3 - 0.00429891410546283 * y4; poly[4] = -0.042416883008123074 * y1 + 0.1115693827987602 * y2 - 0.09764676325265872 * y3 + 0.028494263462021576 * y4;
  }
  void run(Block& b) {
    for (int i = 0; i < BLOCK; i += 32) {
      double wanted = std::asin(clamp(average, 0, 1)) / (PI / 2), diff = wanted > 0 ? db(gain / wanted) : 0, rate; bool up = wanted > gain; if (!std::isfinite(diff)) diff = up ? -1 : 1;
      if (up) { deepest = -1; double x = 0.25 * (clamp(diff, -12, 0) + 12), frames = poly[0] + x * (poly[1] + x * (poly[2] + x * (poly[3] + x * poly[4]))); rate = lin(5 / frames); } else { if (deepest == -1 || deepest < diff) deepest = diff; rate = 1 - std::pow(0.25 / most(0.5, deepest), 1 / (0.004 * RATE)); }
      for (int j = i; j < i + 32; j++) {
        double in = most(std::fabs(b.l[j]), std::fabs(b.r[j])), less = in <= 0.0001 ? 1 : shape(in) / in; if (less > average) average += (less - average) * (lin(most(2, -db(less)) / (0.0025 * RATE)) - 1); else average = less; average = least(1, average); if (!std::isfinite(average)) average = 1;
        if (rate < 1) gain += (wanted - gain) * rate; else gain = least(1, gain * rate); float g = float(makeup * std::sin(PI / 2 * gain)), l = dl[at], r = dr[at]; dl[at] = b.l[j]; dr[at] = b.r[j]; if (++at == AHEAD) at = 0; b.l[j] = l * g; b.r[j] = r * g;
      }
    }
  }
} squeeze;

float crushed(float x) { // h-bar = 1: loud sound moves in steps of 0.2; below that every step is half the one above, so quiet sounds are just as rough but never rounded down to silence
  float a = std::fabs(x), q = a > 0.3f ? std::round(a * 5) / 5 : a > 0.002f ? 0.2f * std::exp2(std::round(std::log2(a / 0.2f))) : a; return x < 0 ? -q : q;
}

void obey() {
  u32 t = tail.load(std::memory_order_relaxed); while (t != head.load(std::memory_order_acquire)) {
    Order& o = ring[t % RING]; switch (o.what) {
      case Order::Play: o.v.later(now + o.a); add(o.v); break;
      case Order::Release: for (int i = 0; i < count; i++) if (voices[i].tag == o.tag) { voices[i].loud.glide(now, 0, o.a); voices[i].sway.what = voices[i].sway.what == Sway::Loud ? Sway::None : voices[i].sway.what; voices[i].stop = now + o.a * 8; } break;
      case Order::Duck: tone.hold(now); tone.slide(now + 0.08, 500).slide(now + o.a, 18000); break;
      case Order::Music: waiting = nullptr; if (o.song && !orchestra::loaded(o.song->score->players)) { waiting = o.song; waitingIn = o.b; } else handOver(std::move(o.song), o.b); break;
    }
    o.song = nullptr; tail.store(++t, std::memory_order_release);
  }
  if (waiting && orchestra::loaded(waiting->score->players)) { auto s = std::move(waiting); waiting = nullptr; handOver(std::move(s), waitingIn); } // its instruments have been read
}

void block(float* to) { // makes the next 256 values for each ear
  obey(); double end = now + double(BLOCK) / RATE; for (Block* b : {&effects, &demo, &room, &echo, &bandSum, &hallSum, &kitSum, &music}) b->clear(); for (auto& s : songs) for (Block* b : {&s->out, &s->hall, &s->kit, &s->echo}) b->clear();
  for (auto& s : songs) { while (s->next < end + 0.02 && s->next < s->end) s->step(); if (s->tape && now >= s->from) s->play(); }
  for (int i = 0; i < count;) if (speak(voices[i])) i++; else { voices[i] = voices[--count]; }
  // each song: its echo, then its own loudness, which fades it in and out
  for (auto& s : songs) {
    int N = int(s->delay[0].size()), D = std::clamp(int(s->delayFor * RATE), 1, N - 1); float *dl = s->delay[0].data(), *dr = s->delay[1].data(); Block e; for (int i = 0; i < BLOCK; i++) { int k = (s->delayAt + i + N - D) % N; e.l[i] = dl[k]; e.r[i] = dr[k]; }
    s->dull.run(e.l, BLOCK, 0); s->dull.run(e.r, BLOCK, 1); for (int i = 0; i < BLOCK; i++) { int k = (s->delayAt + i) % N; dl[k] = s->echo.l[i] + e.l[i] * 0.4f; dr[k] = s->echo.r[i] + e.r[i] * 0.4f; } s->delayAt = (s->delayAt + BLOCK) % N; s->out.add(e); s->hall.add(e);
    double g0 = s->gain.at(now), g1 = s->gain.at(end); bandSum.add(s->out, g0, g1); hallSum.add(s->hall, g0, g1); kitSum.add(s->kit, g0, g1);
  }
  std::erase_if(songs, [](auto& s) { return s->end + 3 < now; });
  // the music's way: orchestra and hall over the mixing desk, the drum kit past it, then dull while paused, and to the side when the world tilts
  hall.run(hallSum, wet); bandSum.add(wet); desk.run(bandSum.l, BLOCK, 0); desk.run(bandSum.r, BLOCK, 1); double mv = musicVol.to(mood.music, 0.1); music.add(bandSum, 0.8 * mv, 0.8 * musicVol.v); music.add(kitSum, mv, musicVol.v);
  bool paused = mood.paused; if (paused != wasPaused) { wasPaused = paused; tone.glide(now, paused ? 520 : 18000, 0.12); } double hz = tone.at(now); if (hz < 17500) { lowpass.tune(hz); lowpass.run(music.l, BLOCK, 0); lowpass.run(music.r, BLOCK, 1); }
  double d0 = damp.to(paused ? 0.3 : 1, 0.12) * musicMix.to(mood.musicMix, 0.3), d1 = damp.v * musicMix.v; pan.to(clamp(mood.pan, -1, 1) * 0.85, 0.1); double w = (pan.v <= 0 ? pan.v + 1 : pan.v) * PI / 2; float c = float(std::cos(w)), sn = float(std::sin(w));
  if (std::fabs(pan.v) > 1e-3) for (int i = 0; i < BLOCK; i++) { float l = music.l[i], r = music.r[i]; if (pan.v <= 0) { music.l[i] = l + r * c; music.r[i] = r * sn; } else { music.l[i] = l * c; music.r[i] = r + l * sn; } }
  dry.clear(); dry.add(music, d0, d1);
  // the effects' way
  double e0 = effectsVol.to(mood.effects, 0.05), e1 = effectsVol.v, m0 = effectsMix.to(mood.effectsMix, 0.3), m1 = effectsMix.v; effects.add(demo, 0.07); Block fx; fx.clear(); fx.add(effects, e0 * m0, e1 * m1); if (mood.crush) for (int i = 0; i < BLOCK; i++) { fx.l[i] = crushed(fx.l[i]); fx.r[i] = crushed(fx.r[i]); } dry.add(fx);
  Block in; in.clear(); in.add(room, 0.32 * e0, 0.32 * e1); chamber.run(in, wet); dry.add(wet);
  Block back; for (int i = 0; i < BLOCK; i++) { float in = 0, out = 0; double k = 0.3 * e1; in = echo.l[i] * float(k); out = ringL[ringAt]; echoDull.run(&out, 1, 0); ringL[ringAt] = in + out * 0.38f; back.l[i] = out; in = echo.r[i] * float(k); out = ringR[ringAt]; echoDull.run(&out, 1, 1); ringR[ringAt] = in + out * 0.38f; back.r[i] = out; ringAt = (ringAt + 1) % 128; } dry.add(back); // a very short echo: it gives effects a metallic edge
  squeeze.run(dry); double v0 = volume.to(0.95 * mood.vol, 0.05), v1 = volume.v, dv = (v1 - v0) / BLOCK; for (int i = 0; i < BLOCK; i++, v0 += dv) { to[i * 2] = float(clamp(dry.l[i] * v0, -1, 1)); to[i * 2 + 1] = float(clamp(dry.r[i] * v0, -1, 1)); }
  now = end; clockNow = now;
}

// ----- rooms: noise that fades, once like a concert hall and once like a small chamber -----
void rooms() {
  Rng r(20260424); auto white = [&] { return float(r() * 2 - 1); }; noise.resize(RATE * 2); for (float& v : noise) v = white();
  int n = int(RATE * 2.6); vector<float> a[2]; for (auto& c : a) { c.resize(size_t(n)); for (int i = 0; i < n; i++) c[size_t(i)] = white() * float(std::pow(1 - double(i) / n, 2.4)); } chamber.load(a[0], a[1]);
  n = int(RATE * 2.8); for (int ch = 0; ch < 2; ch++) { // a short gap, a few first echoes off the walls, then a tail that darkens as it fades
    auto& c = a[ch]; c.assign(size_t(n), 0); double y = 0; for (int i = 0; i < n; i++) { double t = double(i) / RATE, k = std::exp(-TAU * (900 + 7000 * std::exp(-t * 2.2)) / RATE); y = y * k + white() * (1 - k); c[size_t(i)] = t < 0.016 ? 0 : float(y * std::sqrt((1 + k) / (1 - k)) * std::exp(-t * 2.9) * least(1, (t - 0.016) / 0.03)); }
    static const double WALLS[][2] = {{0.019, 5}, {0.027, -4}, {0.036, 3.5}, {0.049, 3}, {0.063, -2.4}}; for (auto& w : WALLS) c[size_t((w[0] + ch * 0.0037) * RATE)] += float(w[1]);
  }
  hall.load(a[0], a[1]); desk.kind = Filter::Bell; desk.q = 0.6f; desk.boost = -2.5; desk.tune(190); lowpass.kind = Filter::Low; lowpass.q = 0.7f; echoDull.kind = Filter::Low; echoDull.q = 1; echoDull.tune(2600);
  volume.v = 0.95 * mood.vol; musicVol.v = mood.music; effectsVol.v = mood.effects; musicMix.v = mood.musicMix; effectsMix.v = mood.effectsMix; damp.v = 1;
}
float spare[BLOCK * 2]; int left = 0;                                             // what is still there of the last block
void SDLCALL hungry(void*, SDL_AudioStream* s, int more, int) { static float buf[BLOCK * 2]; for (; more > 0; more -= int(sizeof buf)) { render(buf, BLOCK); SDL_PutAudioStreamData(s, buf, sizeof buf); } }
}

Voice* add(Voice v) {
  if (count == VOICES) { int old = 0; for (int i = 1; i < count; i++) if (voices[i].born < voices[old].born) old = i; voices[old] = voices[--count]; } // too many: the oldest one stops
  v.on = true; v.born = now; voices[count] = v; return &voices[count++];
}
void render(float* out, int frames) {
#if defined(__SSE__) || defined(_M_X64)
  _mm_setcsr(_mm_getcsr() | 0x8040);                                              // numbers too small to hear count as 0. Otherwise the processor gets very slow at them
#endif
  u64 t0 = SDL_GetTicksNS(); int total = frames; while (frames > 0) { if (!left) { block(spare); left = BLOCK; } int n = std::min(frames, left); std::memcpy(out, spare + (BLOCK - left) * 2, size_t(n) * 2 * sizeof(float)); out += n * 2; left -= n; frames -= n; }
  float used = float(double(SDL_GetTicksNS() - t0) * 1e-9 * RATE / total); busy = busy * 0.99f + used * 0.01f;
}
void follow() {}
double seconds() { return clockNow; }
double load() { return busy; }
void send(const Voice& v, double in) { Order o; o.what = Order::Play; o.v = v; o.a = in; post(std::move(o)); }
void release(int tag, double tau) { Order o; o.what = Order::Release; o.tag = tag; o.a = tau; post(std::move(o)); }
void duck(double s) { Order o; o.what = Order::Duck; o.a = s; post(std::move(o)); }
void play(std::shared_ptr<Song> s, double comeIn) { Order o; o.what = Order::Music; o.song = std::move(s); o.b = comeIn; post(std::move(o)); }
void prepare() { orchestra::load(); tones::make(); rooms(); }
bool start() {
  prepare(); SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512"); if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) { logLine("no sound: %s", SDL_GetError()); return false; }
  SDL_AudioSpec want{SDL_AUDIO_F32, 2, RATE}; stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &want, hungry, nullptr); if (!stream) { logLine("no loudspeakers: %s", SDL_GetError()); return false; } SDL_ResumeAudioStreamDevice(stream); return true;
}
void stop() { if (stream) SDL_DestroyAudioStream(stream); stream = nullptr; }
}

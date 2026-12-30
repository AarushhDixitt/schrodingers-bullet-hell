// The sound's end (see orders.h): a program without a window that gets orders, and is asked for blocks of sound. It works a
// little ahead of the speakers, and reads its mp3 files in between, one at a time.
#include "core/files.h"
#include "core/jobs.h"
#include "core/log.h"
#include "core/text.h"
#include "sound/orchestra.h"
#include "sound/player.h"
#include "web/orders.h"
#include <SDL3/SDL.h>
#include <emscripten.h>
#include "dr_mp3.h"

namespace {
std::unordered_map<int, std::unique_ptr<Recording>> clips; std::unordered_map<string, std::shared_ptr<Score>> known; vector<float> out;

// ----- the player's own songs: a long file is read in pieces, so that the sound never has to wait for it -----
struct Reader { string bytes; drmp3 mp3; std::shared_ptr<Tape> tape; };
void readOn(std::shared_ptr<Reader> r) {
  constexpr int PIECE = 24000; int ch = int(r->mp3.channels); vector<drmp3_int16> pcm(size_t(PIECE) * size_t(ch)); auto n = drmp3_read_pcm_frames_s16(&r->mp3, PIECE, pcm.data()); auto& v = r->tape->v;
  for (size_t i = 0; i < size_t(n); i++) { v.push_back(pcm[i * size_t(ch)]); v.push_back(pcm[i * size_t(ch) + (ch > 1)]); }
  if (n == PIECE && r->tape.use_count() > 1) { jobs::run([r] { readOn(r); }); return; } drmp3_uninit(&r->mp3); if (v.size() > 1000) r->tape->ready = true; // nobody waits for it any more? then it stops here
}
std::shared_ptr<Tape> tapeOf(string bytes) {
  auto t = std::make_shared<Tape>(); SDL_AudioSpec from{}; Uint8* wav = nullptr; Uint32 n = 0;
  if (bytes.starts_with("RIFF")) {
    if (!SDL_LoadWAV_IO(SDL_IOFromConstMem(bytes.data(), bytes.size()), true, &from, &wav, &n)) return t; SDL_AudioSpec want{SDL_AUDIO_S16, 2, from.freq}; Uint8* o = nullptr; int m = 0;
    if (SDL_ConvertAudioSamples(&from, wav, int(n), &want, &o, &m)) { auto* s = reinterpret_cast<const i16*>(o); t->rate = from.freq; t->v.assign(s, s + m / 2); t->ready = t->v.size() > 1000; SDL_free(o); } SDL_free(wav); return t;
  }
  auto r = std::make_shared<Reader>(); r->bytes = std::move(bytes); r->tape = t; if (!drmp3_init_memory(&r->mp3, r->bytes.data(), r->bytes.size(), nullptr)) { logLine("can't read this song"); return t; }
  t->rate = int(r->mp3.sampleRate); t->v.reserve(r->bytes.size() / 16000 * size_t(t->rate) * 2); jobs::run([r] { readOn(r); }); return t;
}
void music(const string& id, bool boss, double comeIn, string own) {
  if (id.empty()) { mixer::play(nullptr, comeIn); return; } auto& S = known[id]; if (!S) { S = startsWith(id, "file:") ? std::make_shared<Score>() : scores::read(id); if (!S) return; S->id = id; }
  orchestra::fetch(S->players); auto s = std::make_shared<Song>(); s->score = S; s->boss = boss; if (startsWith(id, "file:")) s->tape = tapeOf(std::move(own)); mixer::play(s, comeIn);
}
}

extern "C" {
EMSCRIPTEN_KEEPALIVE void ready() { files::init(); jobs::start(); mixer::prepare(); }
EMSCRIPTEN_KEEPALIVE void order(int what, double a, int n, const char* text, const char* bytes, int size) {
  switch (what) {
    case orders::Play: { Voice v; std::memcpy(static_cast<void*>(&v), bytes, sizeof v); if (v.source == Voice::Record) { auto it = clips.find(int(reinterpret_cast<intptr_t>(v.rec))); if (it == clips.end() || it->second->state != 2) return; v.rec = it->second.get(); } mixer::send(v, a); break; }
    case orders::Release: mixer::release(n, a); break;
    case orders::Duck: mixer::duck(a); break;
    case orders::Music: music(text, n, a, string(bytes, size_t(size))); break;
    case orders::Follow: std::memcpy(static_cast<void*>(&mood), bytes, sizeof mood); break;
    case orders::Clip: { auto& r = clips[n]; r = std::make_unique<Recording>(); r->file = text; orchestra::read(*r, "clips"); break; }
    case orders::Everybody: { vector<int> all; for (int i = 0; i < orchestra::count(); i++) all.push_back(i); orchestra::fetch(all); break; }
    default: break;
  }
}
EMSCRIPTEN_KEEPALIVE float* block(int frames) { out.resize(size_t(frames) * 2); mixer::render(out.data(), frames); return out.data(); }
EMSCRIPTEN_KEEPALIVE int spareTime() { jobs::one(); return jobs::waiting(); } // does one job, and says how many are left
}

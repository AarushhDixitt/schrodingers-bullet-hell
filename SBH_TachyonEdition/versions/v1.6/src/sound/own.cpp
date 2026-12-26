// The player's own music: mp3 and wav files, kept in the folder "music" next to the saves. A song like that has no score;
// it is one long recording that plays again and again.
#include "core/files.h"
#include "core/jobs.h"
#include "core/log.h"
#include "platform/app.h"
#include "platform/phone.h"
#include "sound/player.h"
#include "sound/sound.h"
#include <SDL3/SDL.h>
#include <filesystem>
#include "dr_mp3.h"

namespace fs = std::filesystem;
namespace sound {
static fs::path folder() { return fs::path(reinterpret_cast<const char8_t*>(files::saveFolder().c_str())) / "music"; }
static string nameOf(const fs::path& p) { auto s = p.filename().u8string(); return string(s.begin(), s.end()); }
static string kindOf(const fs::path& p) { string e = nameOf(p.extension()); for (char& c : e) c = char(tolower(u8(c))); return e; }
vector<string> ownSongs() { vector<string> v; std::error_code no; for (auto& f : fs::directory_iterator(folder(), no)) if (kindOf(f.path()) == ".mp3" || kindOf(f.path()) == ".wav") v.push_back(nameOf(f.path())); std::sort(v.begin(), v.end()); return v; }
static bool decode(const fs::path& p, Tape& t) {
  auto u = p.u8string(); string path(u.begin(), u.end());
  if (kindOf(p) == ".wav") { SDL_AudioSpec from{}; Uint8* bytes = nullptr; Uint32 n = 0; if (!SDL_LoadWAV(path.c_str(), &from, &bytes, &n)) return false; SDL_AudioSpec want{SDL_AUDIO_S16, 2, from.freq}; Uint8* out = nullptr; int m = 0; bool ok = SDL_ConvertAudioSamples(&from, bytes, int(n), &want, &out, &m); SDL_free(bytes); if (!ok) return false; t.rate = from.freq; auto* s = reinterpret_cast<const i16*>(out); t.v.assign(s, s + m / 2); SDL_free(out); return t.v.size() > 1000; }
  string bytes; if (!files::read(path, bytes)) return false; drmp3_config c{}; drmp3_uint64 n = 0; drmp3_int16* pcm = drmp3_open_memory_and_read_pcm_frames_s16(bytes.data(), bytes.size(), &c, &n, nullptr); if (!pcm) return false; t.rate = int(c.sampleRate); t.v.resize(size_t(n) * 2); for (size_t i = 0; i < size_t(n); i++) { t.v[i * 2] = pcm[i * c.channels]; t.v[i * 2 + 1] = pcm[i * c.channels + (c.channels > 1)]; } drmp3_free(pcm, nullptr); return t.v.size() > 1000;
}
std::shared_ptr<Tape> tapeOf(const string& name) { // reads it on the side; until it is ready, nothing is heard
  static std::unordered_map<string, std::weak_ptr<Tape>> known; if (auto t = known[name].lock()) return t; auto t = std::make_shared<Tape>(); known[name] = t; fs::path p = folder() / fs::path(reinterpret_cast<const char8_t*>(name.c_str())); jobs::run([t, p] { if (decode(p, *t)) t->ready = true; else logLine("%s", ("can't read this song: " + nameOf(p)).c_str()); }); return t;
}
static std::function<void(int)> added;
static bool keep(const string& address) { // a phone hands out an address instead of a file: copy first, then see whether it is music
  string bytes, name = phone::nameOf(address); for (char& c : name) if (c == '/' || c == '\\') c = '-'; if (name.empty() || !files::read(address, bytes)) return false; fs::path to = folder() / fs::path(reinterpret_cast<const char8_t*>(name.c_str())); auto u = to.u8string(); std::error_code no; Tape t;
  if (!files::write(string(u.begin(), u.end()), bytes)) return false; if (decode(to, t)) return true; fs::remove(to, no); return false;
}
static void picked(void*, const char* const* list, int) { // comes from another thread
  if (!list || !*list) return; auto* all = new vector<string>; for (; *list; list++) all->push_back(*list);
  SDL_RunOnMainThread([](void* p) { std::unique_ptr<vector<string>> all(static_cast<vector<string>*>(p)); int n = 0; std::error_code no; fs::create_directories(folder(), no); for (auto& s : *all) { if (phone::is) { n += keep(s); continue; } fs::path from(reinterpret_cast<const char8_t*>(s.c_str())); Tape t; if (decode(from, t) && fs::copy_file(from, folder() / from.filename(), fs::copy_options::overwrite_existing, no)) n++; } forgetList(); if (added) added(n); }, all, false);
}
void addSongs(std::function<void(int)> done) { added = std::move(done); static const SDL_DialogFileFilter KINDS[] = {{"Music (mp3, wav)", "mp3;wav"}}; SDL_ShowOpenFileDialog(picked, nullptr, app::window, KINDS, 1, nullptr, true); }
void forgetSongs() { std::error_code no; for (auto& s : ownSongs()) fs::remove(folder() / fs::path(reinterpret_cast<const char8_t*>(s.c_str())), no); forgetList(); } // only the copies in the game's own folder
}

#include "core/files.h"
#include "core/log.h"
#include <SDL3/SDL.h>

namespace files {
static string dataDir, saveDir;

void init() {
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__)
  dataDir = "data/"; // inside the app itself, or inside game.wasm; SDL finds it there
#else
  if (const char* base = SDL_GetBasePath()) dataDir = string(base) + "data/";
  // while developing, the program sits in a build folder and the data beside the source
  if (!exists(dataDir + "config.json")) for (const char* up : {"../data/", "../../data/", "data/", "SBH_TachyonEdition/data/"})
    for (string from : {string(SDL_GetBasePath() ? SDL_GetBasePath() : ""), string()}) if (exists(from + up + "config.json")) { dataDir = from + up; goto found; }
found:
#endif
  if (saveDir.empty()) if (char* p = SDL_GetPrefPath("", "SchrodingersBulletHell")) { saveDir = p; SDL_free(p); }
}
const string& dataFolder() { return dataDir; }
const string& saveFolder() { return saveDir; }
void setSaveFolder(string p) { SDL_CreateDirectory(p.c_str()); if (!p.empty() && p.back() != '/' && p.back() != '\\') p += '/'; saveDir = std::move(p); }

void setDataFolder(string p) { dataDir = std::move(p); }

bool read(const string& path, string& out) {
  size_t n = 0; void* p = SDL_LoadFile(path.c_str(), &n); if (!p) return false;
  out.assign(static_cast<char*>(p), n); SDL_free(p); return true;
}
bool exists(const string& path) { return SDL_GetPathInfo(path.c_str(), nullptr); }
bool readOnly = false;
bool write(const string& path, std::string_view content) {
  if (readOnly) return true;
  string second = path + ".new";
  if (!SDL_SaveFile(second.c_str(), content.data(), content.size())) { logLine("could not write %s: %s", path.c_str(), SDL_GetError()); return false; }
  if (!SDL_RenamePath(second.c_str(), path.c_str())) { logLine("could not replace %s: %s", path.c_str(), SDL_GetError()); return false; }
  return true;
}

string data(const string& name) { string s; if (!read(dataDir + name, s)) logLine("missing file: data/%s", name.c_str()); return s; }
Json json(const string& name) {
  string error; Json j = Json::parse(data(name), &error);
  if (!error.empty()) logLine("data/%s: %s", name.c_str(), error.c_str());
  return j;
}
}

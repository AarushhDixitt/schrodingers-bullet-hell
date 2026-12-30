#include "meta/settings.h"
#include "core/files.h"
#include <cstring>

Settings settings;

namespace settings_file {
namespace {
struct Row { const char* name; bool* yes = nullptr; double* number = nullptr; string* words = nullptr; Json* tree = nullptr; };
Settings& S = settings;
const Row rows[] = {
  {"sound", &S.sound}, {"music", &S.music}, {"voice", &S.voice}, {"uiSounds", &S.uiSounds}, {"shake", &S.shake}, {"flashes", &S.flashes}, {"slowmo", &S.slowmo}, {"calmBg", &S.calmBg},
  {"gridWarp", &S.gridWarp}, {"camRotate", &S.camRotate}, {"pixelate", &S.pixelate}, {"bossCam", &S.bossCam}, {"highVis", &S.highVis}, {"bigDots", &S.bigDots}, {"vsync", &S.vsync}, {"fullscreen", &S.fullscreen},
  {"popups", &S.popups}, {"hints", &S.hints}, {"fps", &S.fps}, {"strip", &S.strip}, {"odds", &S.odds}, {"splits", &S.splits}, {"hudMinimal", &S.hudMinimal}, {"countdown", &S.countdown},
  {"autoAim", &S.autoAim}, {"lefty", &S.lefty}, {"vibrate", &S.vibrate}, {"uiHaptics", &S.uiHaptics}, {"btnLabels", &S.btnLabels},
  {"vol", nullptr, &S.vol}, {"musicVol", nullptr, &S.musicVol}, {"sfxVol", nullptr, &S.sfxVol}, {"shakeAmt", nullptr, &S.shakeAmt}, {"fx", nullptr, &S.fx}, {"shots", nullptr, &S.shots}, {"textSize", nullptr, &S.textSize},
  {"hudScale", nullptr, &S.hudScale}, {"hudPsi", nullptr, &S.hudPsi}, {"hudStrip", nullptr, &S.hudStrip}, {"hudFeed", nullptr, &S.hudFeed}, {"aimAssist", nullptr, &S.aimAssist}, {"vibAmt", nullptr, &S.vibAmt}, {"btnSize", nullptr, &S.btnSize},
  {"musicPick", nullptr, nullptr, &S.musicPick}, {"titleSong", nullptr, nullptr, &S.titleSong}, {"announcer", nullptr, nullptr, &S.announcer}, {"voiceName", nullptr, nullptr, &S.voiceName}, {"theme", nullptr, nullptr, &S.theme},
  {"bulletOutline", nullptr, nullptr, &S.bulletOutline}, {"cb", nullptr, nullptr, &S.cb}, {"bend", nullptr, nullptr, &S.bend}, {"quality", nullptr, nullptr, &S.quality}, {"ctext", nullptr, nullptr, &S.ctext},
  {"focusMode", nullptr, nullptr, &S.focusMode}, {"sprintMode", nullptr, nullptr, &S.sprintMode},
  {"keys", nullptr, nullptr, nullptr, &S.keys}, {"pad", nullptr, nullptr, nullptr, &S.pad}, {"btnPos", nullptr, nullptr, nullptr, &S.btnPos}, {"btnSizes", nullptr, nullptr, nullptr, &S.btnSizes}, {"hudPos", nullptr, nullptr, nullptr, &S.hudPos}, {"alpha", nullptr, nullptr, nullptr, &S.alpha}, {"panels", nullptr, nullptr, nullptr, &S.panels}, {"layouts", nullptr, nullptr, nullptr, &S.layouts},
};
const Row* find(const string& name) { for (const Row& r : rows) if (name == r.name) return &r; return nullptr; }
Json valueOf(const Row& r) { return r.yes ? Json(*r.yes) : r.number ? Json(*r.number) : r.words ? Json(*r.words) : *r.tree; }
string path() { return files::saveFolder() + "/settings.json"; }
// Everything that can be arranged on the screen. Each way of holding the phone has a set of its own.
constexpr const char* ARRANGED[] = {"btnPos", "btnSize", "btnSizes", "hudPos", "hudPsi", "hudStrip", "hudFeed", "alpha"}; const char* side = nullptr;
Json inUse() { Json j = Json::object(); for (auto* k : ARRANGED) j[k] = valueOf(*find(k)); j["bePanel"] = std::as_const(S.panels)["layout"]; return j; } // bePanel: where the editor's own panel was put

}

void load() { string text; if (!files::read(path(), text)) return; Json j = Json::parse(text); for (const string& k : j.keys()) set(k, j[k]); }
void save() {
  if (side) S.layouts[side] = inUse();
  Json j = Json::object(); for (const Row& r : rows) j[r.name] = valueOf(r);
  files::write(path(), j.write(true));
}
double get(const string& name) { const Row* r = find(name); return !r ? 0 : r->yes ? *r->yes : r->number ? *r->number : 0; }
string text(const string& name) { const Row* r = find(name); return r && r->words ? *r->words : ""; }
void set(const string& name, const Json& v) {
  const Row* r = find(name); if (!r) return;
  if (r->yes && (v.kind == Json::Bool || v.isNum())) *r->yes = v.yes(); else if (r->number && v.isNum()) *r->number = v.num(); else if (r->words && v.isText()) *r->words = v.text(); else if (r->tree) *r->tree = v;
}
bool turned(bool portrait) {
  const char* now = portrait ? "portrait" : "landscape"; if (side && !std::strcmp(side, now)) return false;
  if (side) S.layouts[side] = inUse(); else for (auto* k : {"portrait", "landscape"}) if (!std::as_const(S.layouts)[k].isObject()) S.layouts[k] = inUse(); // a layout from before there were two counts for both
  bool first = !side; side = now; const Json mine = std::as_const(S.layouts)[now]; for (auto* k : ARRANGED) set(k, mine[k]); S.panels["layout"] = mine["bePanel"]; return !first;
}
}

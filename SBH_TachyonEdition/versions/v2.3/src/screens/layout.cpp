// Arranging the screen: every part of the HUD and every button on the glass can be dragged, pinched or sized with a slider.
// Places are kept as a fraction of the screen, so they still fit after turning a phone.
#include "game/hud/hud.h"
#include "meta/settings.h"
#include "platform/app.h"
#include "platform/input.h"
#include "screens/screens.h"
#include "sound/sound.h"

namespace screens::layout {
bool editing = false; static bool buttons = true; static string sel = "all", from; static constexpr const char *PARTS[] = {"hudPsi", "hudStrip", "hudFeed"}, *GLASS[] = {"t-split", "t-fold", "t-focus", "t-dash"};
static Node* frames[3]; static constexpr u64 MOUSE = ~0ull;                         // the dashed box around each part of the HUD; the mouse counts as a finger
static std::map<u64, Vec> fingers; static struct { bool on = false; string id; u64 finger = 0; Vec grip, was; } drag; static struct { bool on = false; string id; double gap = 1, size = 1; } pinch; static struct { bool on = false; u64 finger = 0; Vec grip; } carry;
static int partOf(const string& id) { for (int i = 0; i < 3; i++) if (id == PARTS[i]) return i; return -1; }
static double& partSize(int i) { return i == 0 ? settings.hudPsi : i == 1 ? settings.hudStrip : settings.hudFeed; }
static double sizeOf(const string& id) { int i = partOf(id); return i < 0 ? glass::sizeOf(id) : clamp(partSize(i), LEAST, MOST); }
static double alphaOf(const string& id) { return partOf(id) < 0 ? glass::alphaOf(id) : clamp(std::as_const(settings.alpha)[id].num(1), FAINTEST, 1); }
static void setSize(const string& id, double v) { v = clamp(v, LEAST, MOST); int i = partOf(id); if (i >= 0) partSize(i) = v; else if (id == "all") { settings.btnSize = v; settings.btnSizes = Json(); } else settings.btnSizes[id] = v; }
static void setAlpha(const string& id, double v) { if (id == "all") for (auto* b : GLASS) settings.alpha.remove(b); settings.alpha[id] = clamp(v, FAINTEST, 1); }
static std::pair<string, string> nameOf(const string& id) {
  if (id == "t-split") return {"fig. 1", "Split · Ĥ"}; if (id == "t-fold") return {"fig. 2", "Fold · Ĥ†"}; if (id == "t-focus") return {"fig. 3", "Focus · ◎"}; if (id == "t-dash") return {"fig. 4", "Run · »"}; if (id == "hudPsi") return {"fig. A", "Wavefunction panel"}; if (id == "hudFeed") return {"fig. C", "Feed"};
  if (id == "hudStrip") return {"fig. B", input::touch ? "Power-up tray" : "Control strip and tray"}; return {"fig. 0", "Every button"};
}
static void readout() { need("be-sv").say(str("×%.2f", sizeOf(sel))); need("be-av").say(str("%d%%", int(std::lround(alphaOf(sel) * 100)))); need("be-size").value = std::round((sizeOf(sel) - LEAST) / (MOST - LEAST) * 100); need("be-alpha").value = std::round((alphaOf(sel) - FAINTEST) / (1 - FAINTEST) * 100); page::touch(false); }
static void pick(const string& id) { // a button, a part of the HUD, or all buttons together
  sel = id; for (auto* b : GLASS) need(b).cls("be-sel", editing && id == b); for (int i = 0; i < 3; i++) frames[i]->cls("be-sel", editing && id == PARTS[i]); auto [fig, name] = nameOf(id); need("be-fig").say(fig); need("be-name").say(name); need("be-reset1").say(id == "all" ? "Reset buttons" : "Reset this"); need("be-kick2").say(fig + " · " + name); readout();
}
static void placePanel() { // at the top, or a third of the way down a tall phone, where nothing of the HUD is; or where the player dragged it
  Node& p = need("be-panel"); const Json& q = std::as_const(settings.panels)["layout"]; bool own = q.size() == 2; p.cls("moved", own).cls("mid", !own && page::view.h > page::view.w * 1.25); if (!own) { p.look("left", ""); p.look("top", ""); return; }
  page::layoutNow(); p.look("left", str("%.0fpx", clamp(q[0].num() * page::view.w, 4, most(4, page::view.w - p.w - 4)))); p.look("top", str("%.0fpx", clamp(q[1].num() * page::view.h, 4, most(4, page::view.h - p.h - 4))));
}
static void collapse(bool on) { need("be-panel").cls("collapsed", on); need("be-min").say(on ? "+" : "–"); settings.panels["layoutFolded"] = on; settings_file::save(); placePanel(); }
static void reset(const string& id) {
  if (id == "everything") { settings.btnPos = settings.btnSizes = settings.hudPos = settings.alpha = Json(); settings.btnSize = 1; for (int i = 0; i < 3; i++) partSize(i) = 1; } else if (id == "all") { settings.btnPos = settings.btnSizes = Json(); settings.btnSize = 1; for (auto* b : GLASS) settings.alpha.remove(b); settings.alpha.remove("all"); }
  else { settings.alpha.remove(id); if (int i = partOf(id); i >= 0) { partSize(i) = 1; settings.hudPos.remove(id); } else { settings.btnSizes.remove(id); settings.btnPos.remove(id); } } settings_file::save(); glass::place(); pick(id == "everything" ? "all" : id);
}
static void told() { bool tall = page::view.h > page::view.w; need("be-kick1").say(!buttons ? "Settings" : tall ? "Settings · upright" : "Settings · sideways"); need("be-tip").say(buttons ? string("Tap a part to select it. Drag to move it, pinch to size it. Tap empty space for every button at once. ") + (tall ? "Sideways has a layout of its own." : "Upright has a layout of its own.") : "Click a part to select it, drag it to move it, and size it with the slider."); }
void open(const string& where) {
  editing = hud::arranging = true; from = where; if (!from.empty()) need(from).hide(); buttons = input::touch; page::root.cls("btnedit"); glass::show(buttons); need("btn-edit").hide(false); fingers.clear(); drag = {}; pinch = {}; carry = {};
  told(); collapse(std::as_const(settings.panels)["layoutFolded"].yes()); glass::place(); pick(buttons ? "all" : "hudPsi"); page::focus(&need("be-done"));
}
void close() { editing = hud::arranging = false; for (auto* b : GLASS) need(b).cls("be-sel", false); page::root.cls("btnedit", false); need("btn-edit").hide(); glass::show(false); settings_file::save(); input::clear(); if (!from.empty()) need(from).hide(false); from.clear(); page::focus(nullptr); }
void tick() { // the boxes lie over the parts where they were drawn last
  if (!editing) return; for (int i = 0; i < 3; i++) { const hud::Box& b = hud::boxes[i]; frames[i]->hide(b.w < 2); if (b.w < 2) continue; frames[i]->look("left", str("%.1fpx", b.x - 6)); frames[i]->look("top", str("%.1fpx", b.y - 6)); frames[i]->look("width", str("%.1fpx", b.w + 12)); frames[i]->look("height", str("%.1fpx", b.h + 12)); frames[i]->cls("top", b.y < 40); auto n = nameOf(PARTS[i]); frames[i]->find("span")->say(n.first + " · " + n.second); }
}
void turned() { if (!editing) return; fingers.clear(); drag = {}; pinch = {}; carry = {}; told(); glass::place(); placePanel(); pick(sel); }                 // the screen has a new size

static void startPinch() { if (fingers.size() != 2) return; Vec a = fingers.begin()->second, b = fingers.rbegin()->second; pinch = {true, drag.on ? drag.id : sel, most(1, len(a.x - b.x, a.y - b.y)), 1}; pinch.size = sizeOf(pinch.id); if (sel != pinch.id) pick(pinch.id); } // two fingers size what the first one holds
static bool press(u64 finger, Vec p) {
  Node& panel = need("be-panel"); Vec c = page::corner(panel); if (!panel.has("moved")) c.x -= panel.w / 2; // it is centred with a transform
  if (p.x >= c.x && p.y >= c.y && p.x <= c.x + panel.w && p.y <= c.y + panel.h) { Node* n = page::at(p.x, p.y); if (!n || !n->closest("#be-head") || n->closest("button")) return false; carry = {true, finger, {p.x - c.x, p.y - c.y}}; return true; }
  fingers[finger] = p; startPinch(); if (fingers.size() > 1) return true; string id = buttons ? glass::at(p.x, p.y) : ""; if (id.empty()) for (int i = 0; i < 3; i++) { auto& b = hud::boxes[i]; if (b.w > 2 && p.x >= b.x - 6 && p.y >= b.y - 6 && p.x <= b.x + b.w + 6 && p.y <= b.y + b.h + 6) id = PARTS[i]; }
  if (id.empty()) { if (buttons && sel != "all") { sound::click("select"); pick("all"); } return true; } if (sel != id) sound::click("select"); pick(id);
  if (partOf(id) >= 0) { const Json& o = std::as_const(settings.hudPos)[id]; drag = {true, id, finger, p, o.size() == 2 ? Vec{o[0].num(), o[1].num()} : Vec{}}; return true; }
  for (auto* b : GLASS) if (std::as_const(settings.btnPos)[b].size() != 2) { Vec q = glass::centre(b); double x = q.x / page::view.w; Json at = Json::list(); at.add(settings.lefty ? 1 - x : x); at.add(q.y / page::view.h); settings.btnPos[b] = at; } // from now on every button has a place of its own
  Vec q = glass::centre(id); drag = {true, id, finger, {p.x - q.x, p.y - q.y}, {}}; glass::place(); return true;
}
static bool move(u64 finger, Vec p) {
  double W = page::view.w, H = page::view.h; auto pair = [](double x, double y) { Json j = Json::list(); j.add(x); j.add(y); return j; }; if (carry.on && carry.finger == finger) { settings.panels["layout"] = pair((p.x - carry.grip.x) / W, (p.y - carry.grip.y) / H); placePanel(); return true; }
  auto f = fingers.find(finger); if (f == fingers.end()) return false; f->second = p; if (pinch.on && fingers.size() > 1) { Vec a = fingers.begin()->second, b = fingers.rbegin()->second; int was = int(sizeOf(pinch.id) * 10 + 0.5); setSize(pinch.id, pinch.size * len(a.x - b.x, a.y - b.y) / pinch.gap); glass::place(); readout(); if (int(sizeOf(pinch.id) * 10 + 0.5) != was) sound::click("tick"); return true; }
  if (!drag.on || drag.finger != finger || pinch.on) return true; int i = partOf(drag.id); if (i < 0) { double x = (p.x - drag.grip.x) / W; settings.btnPos[drag.id] = pair(settings.lefty ? 1 - x : x, (p.y - drag.grip.y) / H); glass::place(); return true; }
  auto& b = hud::bases[i]; settings.hudPos[drag.id] = pair(clamp(drag.was.x * W + p.x - drag.grip.x, -b.x, W - b.x - b.w) / W, clamp(drag.was.y * H + p.y - drag.grip.y, -b.y, H - b.y - b.h) / H); return true;
}
static bool lift(u64 finger) { bool mine = carry.on && carry.finger == finger; if (mine) carry = {}; mine |= fingers.erase(finger) > 0; if (fingers.size() < 2) pinch.on = false; if (drag.on && drag.finger == finger) drag = {}; if (mine) settings_file::save(); return mine; }
bool event(const SDL_Event& e) { // true: used here. The sliders and buttons of the panel are left to the page engine
  if (!editing) return false; double k = SDL_GetWindowPixelDensity(app::window) / screen.rs; Vec finger{e.tfinger.x * page::view.w, e.tfinger.y * page::view.h};
  switch (e.type) {
    case SDL_EVENT_MOUSE_BUTTON_DOWN: return e.button.which != SDL_TOUCH_MOUSEID && press(MOUSE, {e.button.x * k, e.button.y * k}); case SDL_EVENT_MOUSE_MOTION: return e.motion.which != SDL_TOUCH_MOUSEID && move(MOUSE, {e.motion.x * k, e.motion.y * k}); case SDL_EVENT_MOUSE_BUTTON_UP: return lift(MOUSE);
    case SDL_EVENT_FINGER_DOWN: return press(e.tfinger.fingerID, finger); case SDL_EVENT_FINGER_MOTION: return move(e.tfinger.fingerID, finger); case SDL_EVENT_FINGER_UP: case SDL_EVENT_FINGER_CANCELED: return lift(e.tfinger.fingerID); default: return false;
  }
}
void start() {
  for (int i = 0; i < 3; i++) { Made b = el("div", "be-hp", "<span></span>"); frames[i] = b.get(); need("be-hud").add(std::move(b)); } need("btn-edit").set("data-over", "1"); click("be-done", close); click("be-min", [] { collapse(!need("be-panel").has("collapsed")); }); click("be-reset", [] { reset("everything"); }); click("be-reset1", [] { reset(sel); });
  need("be-size").input = [] { setSize(sel, LEAST + (MOST - LEAST) * need("be-size").value / 100); glass::place(); readout(); settings_file::save(); }; need("be-alpha").input = [] { setAlpha(sel, FAINTEST + (1 - FAINTEST) * need("be-alpha").value / 100); glass::place(); readout(); settings_file::save(); };
}
}

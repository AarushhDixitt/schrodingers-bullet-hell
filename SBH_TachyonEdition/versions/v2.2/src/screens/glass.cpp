// The buttons on the glass, for playing with fingers: split, fold, focus and sprint, wherever the player put them.
// Several fingers can be down at once, so the buttons look at the fingers themselves and don't wait for the page engine.
#include "game/hud/hud.h"
#include "meta/settings.h"
#include "platform/buzz.h"
#include "platform/input.h"
#include "screens/screens.h"

namespace screens::glass {
static constexpr struct { const char* id; Act act; const char* move; } BUTTONS[] = {{"t-split", Act::Split, "split"}, {"t-fold", Act::Fold, "fold"}, {"t-focus", Act::Focus, "focus"}, {"t-dash", Act::Dash, "dash"}, {"t-pause", Act::Pause, ""}};
static std::unordered_map<u64, int> held; static bool shown = false; // which finger holds which button
double sizeOf(const string& id) { double own = id == "all" ? 0 : std::as_const(settings.btnSizes)[id].num(); return clamp(own > 0 ? own : settings.btnSize, LEAST, MOST); }
double alphaOf(const string& id) { const Json& A = settings.alpha; return clamp(A[id].num(A["all"].num(1)), FAINTEST, 1); }
Vec centre(const string& id) { Node& b = need(id); const Json& p = std::as_const(settings.btnPos)[id]; if (p.size() != 2 || id == "t-pause") { Vec c = page::corner(b); return {c.x + b.w / 2, c.y + b.h / 2}; }
  double W = page::view.w, H = page::view.h, r = b.w / 2 * sizeOf(id) + 6; return {clamp((settings.lefty ? 1 - p[0].num() : p[0].num()) * W, r, W - r), clamp(p[1].num() * H, r + 50, H - r - 14)}; } // never under the pause button or off the screen, also after turning the phone
void place() {
  page::layoutNow(); for (auto& B : BUTTONS) if (*B.move) {
    Node& b = need(B.id); double s = sizeOf(B.id), a = alphaOf(B.id); b.look("--ba", a < 0.999 ? str("%.2f", a) : ""); string scale = str("scale(%.3f)", s);
    if (std::as_const(settings.btnPos)[B.id].size() != 2) { for (const char* k : {"left", "top", "right", "bottom"}) b.look(k, ""); b.look("transform", std::fabs(s - 1) > 0.001 ? scale : ""); continue; }
    Vec c = centre(B.id); b.look("left", str("%.1fpx", c.x)); b.look("top", str("%.1fpx", c.y)); b.look("right", "auto"); b.look("bottom", "auto"); b.look("transform", "translate(-50%,-50%) " + scale);
  }
}
static int under(double x, double y) { int best = -1; double gap = 8; for (int i = 0; i < 5; i++) { Node& b = need(BUTTONS[i].id); Vec c = centre(BUTTONS[i].id); double d = len(x - c.x, y - c.y) - b.w / 2 * (i < 4 ? sizeOf(BUTTONS[i].id) : 1); if (d < gap) { gap = d; best = i; } } return best; } // thumbs are thick: a few points beside the button still count
string at(double x, double y) { int i = under(x, y); return i >= 0 && i < 4 ? BUTTONS[i].id : ""; }
void letGo() { held.clear(); input::touchFocus = input::touchSprint = false; for (auto& B : BUTTONS) need(B.id).cls("held", false); }
bool event(const SDL_Event& e) {
  if (e.type == SDL_EVENT_FINGER_DOWN && shown && game.playing() && !open()) {
    int i = under(e.tfinger.x * page::view.w, e.tfinger.y * page::view.h); if (i < 0) return false; auto& B = BUTTONS[i]; held[e.tfinger.fingerID] = i; input::touch = true; if (B.act == Act::Pause) buzz::click("light"); else buzz::press(B.move, !need(B.id).has("t-off")); input::press(B.act); need(B.id).cls("held"); if (B.act == Act::Focus) input::touchFocus = true; if (B.act == Act::Dash) input::touchSprint = true; return true;
  }
  if (e.type == SDL_EVENT_FINGER_MOTION) return held.count(e.tfinger.fingerID) > 0;
  if (e.type == SDL_EVENT_FINGER_UP || e.type == SDL_EVENT_FINGER_CANCELED) { auto it = held.find(e.tfinger.fingerID); if (it == held.end()) return false; auto& B = BUTTONS[it->second]; held.erase(it); need(B.id).cls("held", false); if (B.act == Act::Focus) input::touchFocus = false; if (B.act == Act::Dash) input::touchSprint = false; return true; }
  return false;
}
void show(bool on) { if (on == shown) return; shown = on; need("touch").hide(!on); page::root.cls("touchplay", on); letGo(); if (on) place(); }
void tick() {
  bool run = game.mode != Mode::Attract && game.playing() && !open(); if (!layout::editing) show(run && input::touch); hud::corner = 1e9; if (!shown) return;
  double from = screen.w - 16 - 250 * hud::at.size; for (int i = 0; i < 4; i++) { Vec c = centre(BUTTONS[i].id); double r = need(BUTTONS[i].id).w / 2 * sizeOf(BUTTONS[i].id); if (c.x + r > from) hud::corner = least(hud::corner, c.y - r); } // the list of news stays above them
  hud::Ready r = hud::ready(); if (layout::editing) r = {true, true, true, true}; bool can[4] = {r.split, r.fold, r.focus, r.dash}; string tip = layout::editing ? "" : hud::tipFor(); for (int i = 0; i < 4; i++) need(BUTTONS[i].id).cls("t-off", !can[i]).cls("t-pulse", tip == BUTTONS[i].move).cls("t-on", (i == 2 && settings.focusMode == "toggle" && input::focus()) || (i == 3 && settings.sprintMode == "toggle" && input::sprint()));
}
void start() { need("touch").hide(); need("b-pausebtn").hide(false).on([] { pause(); }); }
}

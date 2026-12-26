#include "platform/input.h"
#include "core/text.h"
#include "game/camera.h"
#include "meta/settings.h"
#include "platform/app.h"
#include "platform/phone.h"
#include <SDL3/SDL_gamepad.h>

namespace input {
Stick moveStick, aimStick; bool touch = false, pad = false, padGone = false, playing = false, touchFocus = false, touchSprint = false; Mouse mouse;
vector<string> keys[int(Act::COUNT)]; vector<int> buttons[int(Act::COUNT)]; std::function<void(const string&)> nextKey; std::function<void(int)> nextButton; vector<string> recent; int strokes = 0;
namespace {
constexpr int N = int(Act::COUNT);
struct Info { const char *id, *name; vector<string> keys; vector<int> buttons; };
const Info INFO[N] = {
  {"up", "Move up", {"KeyW", "ArrowUp"}, {}}, {"down", "Move down", {"KeyS", "ArrowDown"}, {}}, {"left", "Move left", {"KeyA", "ArrowLeft"}, {}}, {"right", "Move right", {"KeyD", "ArrowRight"}, {}},
  {"split", "Split Ĥ", {"Space", "KeyE", "KeyJ"}, {0, 7}}, {"fold", "Fold Ĥ†", {"KeyQ", "KeyK"}, {1, 5}}, {"focus", "Focus", {"ShiftLeft", "ShiftRight"}, {4, 6}}, {"dash", "Sprint / dash", {"AltLeft", "AltRight"}, {2}},
  {"pause", "Pause", {"Escape", "KeyP"}, {9}}, {"mute", "Mute", {"KeyM"}, {}},
};
// a controller's buttons, numbered like a browser does it
constexpr int LT = 100, RT = 101;
const int SDL_OF[] = {SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, LT, RT, SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_START,
  SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK, SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT};
const char* BUTTONS[] = {"A", "B", "X", "Y", "LB", "RB", "LT", "RT", "Select", "Start", "L3", "R3", "D-pad up", "D-pad down", "D-pad left", "D-pad right"};
constexpr int PADS = 16;

vector<string> down; /* the keys that are held */ bool pressed[N]{}, any = false, focusOn = false, sprintOn = false, was[PADS]; SDL_Gamepad* gamepad = nullptr; double padT = -1e9; Vec padMove, padAim, lastAim{1, 0};

vector<Act> actsOf(const string& code) { vector<Act> out; for (int a = 0; a < N; a++) for (auto& k : keys[a]) if (k == code) { out.push_back(Act(a)); break; } return out; }
void remember(string code) { recent.push_back(std::move(code)); if (recent.size() > 11) recent.erase(recent.begin()); }
bool buttonDown(int b) { if (!gamepad) return false; int s = SDL_OF[b]; if (s >= LT) return SDL_GetGamepadAxis(gamepad, s == LT ? SDL_GAMEPAD_AXIS_LEFT_TRIGGER : SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16000; return SDL_GetGamepadButton(gamepad, SDL_GamepadButton(s)); }
Vec point(float fx, float fy) { return {double(fx) * screen.w, double(fy) * screen.h}; }
Stick* stickOf(u64 finger) { return moveStick.on && moveStick.finger == finger ? &moveStick : aimStick.on && aimStick.finger == finger ? &aimStick : nullptr; }

struct Key { SDL_Scancode s; const char *code, *name; };
const Key SPECIAL[] = {
  {SDL_SCANCODE_SPACE, "Space", "Space"}, {SDL_SCANCODE_LSHIFT, "ShiftLeft", "Left Shift"}, {SDL_SCANCODE_RSHIFT, "ShiftRight", "Right Shift"}, {SDL_SCANCODE_LALT, "AltLeft", phone::mac ? "Left Option" : "Left Alt"}, {SDL_SCANCODE_RALT, "AltRight", phone::mac ? "Right Option" : "Right Alt"},
  {SDL_SCANCODE_LCTRL, "ControlLeft", "Left Ctrl"}, {SDL_SCANCODE_RCTRL, "ControlRight", "Right Ctrl"}, {SDL_SCANCODE_ESCAPE, "Escape", "Esc"}, {SDL_SCANCODE_RETURN, "Enter", "Enter"}, {SDL_SCANCODE_TAB, "Tab", "Tab"},
  {SDL_SCANCODE_BACKSPACE, "Backspace", "Backspace"}, {SDL_SCANCODE_CAPSLOCK, "CapsLock", "Caps Lock"}, {SDL_SCANCODE_UP, "ArrowUp", "Up arrow"}, {SDL_SCANCODE_DOWN, "ArrowDown", "Down arrow"}, {SDL_SCANCODE_LEFT, "ArrowLeft", "Left arrow"}, {SDL_SCANCODE_RIGHT, "ArrowRight", "Right arrow"},
  {SDL_SCANCODE_MINUS, "Minus", "-"}, {SDL_SCANCODE_EQUALS, "Equal", "="}, {SDL_SCANCODE_COMMA, "Comma", ","}, {SDL_SCANCODE_PERIOD, "Period", "."}, {SDL_SCANCODE_SLASH, "Slash", "/"}, {SDL_SCANCODE_SEMICOLON, "Semicolon", ";"},
  {SDL_SCANCODE_APOSTROPHE, "Quote", "'"}, {SDL_SCANCODE_LEFTBRACKET, "BracketLeft", "["}, {SDL_SCANCODE_RIGHTBRACKET, "BracketRight", "]"}, {SDL_SCANCODE_BACKSLASH, "Backslash", "\\"}, {SDL_SCANCODE_GRAVE, "Backquote", "`"}, {SDL_SCANCODE_KP_ENTER, "NumpadEnter", "Numpad Enter"},
};
void hit(const string& code) { for (Act a : actsOf(code)) press(a); any = true; }
}
bool isDown(int b) { return buttonDown(b); } string padName() { const char* n = gamepad ? SDL_GetGamepadName(gamepad) : nullptr; return !gamepad ? "" : n ? n : "unknown"; }
string codeOf(SDL_Scancode s) {
  if (s >= SDL_SCANCODE_A && s <= SDL_SCANCODE_Z) return string("Key") + char('A' + (s - SDL_SCANCODE_A));
  if (s >= SDL_SCANCODE_1 && s <= SDL_SCANCODE_0) return "Digit" + std::to_string((s - SDL_SCANCODE_1 + 1) % 10);
  if (s >= SDL_SCANCODE_F1 && s <= SDL_SCANCODE_F12) return "F" + std::to_string(s - SDL_SCANCODE_F1 + 1);
  if (s >= SDL_SCANCODE_KP_1 && s <= SDL_SCANCODE_KP_0) return "Numpad" + std::to_string((s - SDL_SCANCODE_KP_1 + 1) % 10);
  for (auto& k : SPECIAL) if (k.s == s) return k.code;
  return "Key" + std::to_string(int(s));
}
string keyName(const string& code) {
  for (auto& k : SPECIAL) if (code == k.code) return k.name;
  if (startsWith(code, "Key")) return code.substr(3); if (startsWith(code, "Digit")) return code.substr(5); if (startsWith(code, "Numpad")) return "Numpad " + code.substr(6);
  return code;
}
const char* buttonName(int b) { return b >= 0 && b < PADS ? BUTTONS[b] : "?"; }
const char* idOf(Act a) { return INFO[int(a)].id; }
const char* nameOf(Act a) { return INFO[int(a)].name; }
string cap(Act a) {
  if (pad && !buttons[int(a)].empty()) return buttonName(buttons[int(a)][0]);
  if (keys[int(a)].empty()) return ""; const string& c = keys[int(a)][0]; if (startsWith(c, "Shift")) return "Shift"; if (startsWith(c, "Alt")) return phone::mac ? "Option" : "Alt"; if (startsWith(c, "Control")) return "Ctrl"; return replaceAll(keyName(c), " arrow", "");
}
static void store() { settings.keys = Json::object(); settings.pad = Json::object(); for (int a = 0; a < N; a++) { Json k = Json::list(), b = Json::list(); for (auto& s : keys[a]) k.add(s); for (int i : buttons[a]) b.add(i); settings.keys[INFO[a].id] = k; if (!INFO[a].buttons.empty()) settings.pad[INFO[a].id] = b; } }
void load() {
  for (int a = 0; a < N; a++) {
    keys[a] = INFO[a].keys; buttons[a] = INFO[a].buttons; const Json &k = std::as_const(settings.keys)[INFO[a].id], &b = std::as_const(settings.pad)[INFO[a].id];
    if (k.size()) { keys[a].clear(); for (auto& s : k) keys[a].push_back(s.text()); } if (b.size()) { buttons[a].clear(); for (auto& i : b) buttons[a].push_back(std::clamp(i.whole(), 0, PADS - 1)); }
  }
}
void bind(Act a, vector<string> k) { keys[int(a)] = std::move(k); store(); }
void bindPad(Act a, vector<int> b) { buttons[int(a)] = std::move(b); store(); }
void defaults() { for (int a = 0; a < N; a++) { keys[a] = INFO[a].keys; buttons[a] = INFO[a].buttons; } settings.keys = settings.pad = Json(); }

void press(Act a) {
  pressed[int(a)] = true; any = true;
  if (a == Act::Focus && settings.focusMode == "toggle") focusOn = !focusOn;
  if (a == Act::Dash && settings.sprintMode == "toggle") sprintOn = !sprintOn;
}
bool take(Act a) { bool p = pressed[int(a)]; pressed[int(a)] = false; return p; }
bool takeAny() { bool p = any; any = false; return p; }
void clear() { for (bool& p : pressed) p = false; any = false; }
bool held(Act a) {
  for (auto& k : keys[int(a)]) for (auto& d : down) if (d == k) return true;
  for (int b : buttons[int(a)]) if (buttonDown(b)) return true;
  return false;
}
bool focus() { return settings.focusMode == "toggle" ? focusOn : held(Act::Focus) || touchFocus; }
bool sprint() { return settings.sprintMode == "toggle" ? sprintOn : held(Act::Dash) || touchSprint; }

static void stroke(const SDL_Event& e) {
  static Vec from; if (!strokes) return; Vec p = point(e.tfinger.x, e.tfinger.y); if (e.type == SDL_EVENT_FINGER_DOWN) from = p; if (e.type != SDL_EVENT_FINGER_UP) return; double dx = p.x - from.x, dy = p.y - from.y; if (len(dx, dy) < 40) return;
  remember(std::abs(dx) > std::abs(dy) ? (dx > 0 ? "ArrowRight" : "ArrowLeft") : dy > 0 ? "ArrowDown" : "ArrowUp"); if (!--strokes) for (const char* k : {"KeyB", "KeyA", "Enter"}) remember(k);
}
void watch(const SDL_Event& e) { // a page took it
  stroke(e);
  if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) { remember(codeOf(e.key.scancode)); if (!phone::is) touch = false; } else if (e.type == SDL_EVENT_FINGER_DOWN) touch = true; else if (e.type == SDL_EVENT_KEY_UP || e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_FINGER_UP || e.type == SDL_EVENT_FINGER_CANCELED) event(e);
}
void event(const SDL_Event& e) {
  stroke(e);
  auto toPoint = [](float x, float y) { mouse.x = x * SDL_GetWindowPixelDensity(app::window) / screen.rs; mouse.y = y * SDL_GetWindowPixelDensity(app::window) / screen.rs; mouse.here = true; };
  switch (e.type) {
    case SDL_EVENT_KEY_DOWN: {
      if (e.key.repeat) break; string code = codeOf(e.key.scancode); if (nextKey) { auto f = std::move(nextKey); nextKey = nullptr; f(code); break; }
      down.push_back(code); touch = false; hit(code); break;
    }
    case SDL_EVENT_KEY_UP: std::erase(down, codeOf(e.key.scancode)); break;
    case SDL_EVENT_WINDOW_FOCUS_LOST: down.clear(); moveStick.on = aimStick.on = false; break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE: mouse.here = false; break;
    case SDL_EVENT_MOUSE_MOTION: if (e.motion.which == SDL_TOUCH_MOUSEID) break; toPoint(e.motion.x, e.motion.y); if (std::fabs(e.motion.xrel) + std::fabs(e.motion.yrel) > 1) { touch = false; pad = false; } break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN: if (e.button.which == SDL_TOUCH_MOUSEID) break; touch = false; pad = false; toPoint(e.button.x, e.button.y); any = true; if (playing && e.button.button == SDL_BUTTON_LEFT) press(Act::Split); if (playing && e.button.button == SDL_BUTTON_RIGHT) press(Act::Fold); break;
    // a thumb on the left half moves, one on the right half aims (or the other way round for the left-handed)
    case SDL_EVENT_FINGER_DOWN: {
      touch = true; any = true; if (!playing) break; Vec p = point(e.tfinger.x, e.tfinger.y); bool left = settings.lefty ? p.x >= screen.w / 2 : p.x < screen.w / 2; Stick *want = left ? &moveStick : &aimStick, *other = left ? &aimStick : &moveStick; if (want->on) want = other; if (want->on) break;
      *want = {true, e.tfinger.fingerID, p.x, p.y, p.x, p.y, app::seconds(), 0}; break;
    }
    case SDL_EVENT_FINGER_MOTION: if (Stick* s = stickOf(e.tfinger.fingerID)) { // the stick comes along if the thumb is dragged far
      Vec p = point(e.tfinger.x, e.tfinger.y); s->x = p.x; s->y = p.y; double dx = p.x - s->ox, dy = p.y - s->oy, d = len(dx, dy); s->moved = most(s->moved, d); if (d > 70) { s->ox = p.x - dx / d * 70; s->oy = p.y - dy / d * 70; } } break;
    case SDL_EVENT_FINGER_UP: case SDL_EVENT_FINGER_CANCELED: if (Stick* s = stickOf(e.tfinger.fingerID)) { if (s == &aimStick && app::seconds() - s->t < 0.26 && s->moved < 14) press(Act::Split); s->on = false; } break; // a quick tap on the aiming side splits
    case SDL_EVENT_GAMEPAD_ADDED: if (!gamepad) gamepad = SDL_OpenGamepad(e.gdevice.which); break;
    case SDL_EVENT_GAMEPAD_REMOVED: if (gamepad && SDL_GetGamepadID(gamepad) == e.gdevice.which) { SDL_CloseGamepad(gamepad); gamepad = nullptr; if (pad && playing && app::seconds() - padT < 60) padGone = true; pad = false; } break;
    default: break;
  }
}
void poll() {
  padMove = padAim = {}; if (!gamepad) return;
  for (int b = 0; b < PADS; b++) {
    bool now = buttonDown(b), edge = now && !was[b]; was[b] = now; if (!edge) continue; pad = true; padT = app::seconds(); if (nextButton) { auto f = std::move(nextButton); nextButton = nullptr; f(b); continue; }
    any = true; for (int a = 0; a < N; a++) for (int k : buttons[a]) if (k == b) press(Act(a));
    static const std::pair<int, const char*> AS_KEY[] = {{12, "ArrowUp"}, {13, "ArrowDown"}, {14, "ArrowLeft"}, {15, "ArrowRight"}, {1, "KeyB"}, {0, "KeyA"}, {9, "Enter"}}; if (!playing) for (auto& [i, code] : AS_KEY) if (i == b) remember(code);
  }
  auto stick = [](SDL_GamepadAxis ax, SDL_GamepadAxis ay, double dead) { double x = SDL_GetGamepadAxis(gamepad, ax) / 32767.0, y = SDL_GetGamepadAxis(gamepad, ay) / 32767.0, m = len(x, y); if (m < dead) return Vec{}; double s = least(1, (m - dead) / (1 - dead)) / m; return Vec{x * s, y * s}; };
  padMove = stick(SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, 0.18); padAim = stick(SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY, 0.3);
  if (padMove.x || padMove.y || padAim.x || padAim.y) { pad = true; touch = false; padT = app::seconds(); }
}
Steering steering() {
  Steering s; s.mx = held(Act::Right) - held(Act::Left); s.my = held(Act::Down) - held(Act::Up); if (s.mx && s.my) { s.mx *= SQRT1_2; s.my *= SQRT1_2; }
  if (padMove.x || padMove.y) { s.mx = padMove.x; s.my = padMove.y; }
  auto thumb = [](const Stick& t, double dead, double full, Vec& dir) { double dx = t.x - t.ox, dy = t.y - t.oy, d = len(dx, dy); if (!t.on || d <= dead) return 0.0; dir = {dx / d, dy / d}; return least(1, (d - dead) / full); };
  Vec d; if (double k = thumb(moveStick, 6, 52, d)) { s.mx = d.x * k; s.my = d.y * k; }
  auto dir = [&](Vec v, bool held) { s.how = Steering::Dir; s.ax = v.x; s.ay = v.y; s.held = held; };
  if (aimStick.on) { if (thumb(aimStick, 10, 1, d)) dir(d, false); }
  else if (padAim.x || padAim.y) { double m = len(padAim.x, padAim.y); lastAim = {padAim.x / m, padAim.y / m}; dir(lastAim, false); }
  else if (touch || settings.autoAim) s.how = Steering::Auto;
  else if (pad || !mouse.here) dir(lastAim, true);
  else { s.how = Steering::Point; s.ax = mouse.x; s.ay = mouse.y; }
  s.focus = focus(); s.sprint = sprint(); s.split = take(Act::Split); s.fold = take(Act::Fold); s.dash = take(Act::Dash); return s;
}
Vec stick(bool right) { return right ? padAim : padMove; }
void rumble(double strong, int ms) { if (!gamepad || !pad) return; double k = clamp(strong * settings.vibAmt, 0, 1); SDL_RumbleGamepad(gamepad, u16(k * 65535), u16(k * 0.6 * 65535), u32(ms)); }
}

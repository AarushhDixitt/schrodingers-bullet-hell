// A drop-down menu: a button that shows what is chosen, and a list that opens under it, with headings and a mark on the
// current choice. Only one can be open.
#include "screens/screens.h"

namespace screens::menu {
static Node *list = nullptr, *button = nullptr; static vector<Option> open_; static vector<Node*> rows; static int at = -1; static std::function<void(const string&)> chosen;
bool isOpen() { return list != nullptr; }
void close() { if (!list) return; if (button) button->cls("open", false).set("aria-expanded", "false"); Node* l = list; list = nullptr; rows.clear(); l->remove(); page::touch(); }
static void mark(int i) { at = i; for (size_t k = 0; k < rows.size(); k++) rows[k]->cls("hi", int(k) == i); if (i >= 0) page::scrollTo(*rows[size_t(i)]); }
static void step(int by) { int n = int(open_.size()), i = at; for (int k = 0; k < n; k++) { i = (i + by + n) % n; if (!open_[size_t(i)].off) break; } mark(i); page::felt(*button, "tick"); }
static void take(int i) { if (i < 0 || open_[size_t(i)].off) return; string v = open_[size_t(i)].value; auto f = chosen; Node* b = button; b->say(open_[size_t(i)].label); page::felt(*b, "select"); close(); f(v); }
static void unfold(Node& b, const vector<Option>& options, const string& value, std::function<void(const string&)> pick) {
  close(); button = &b; open_ = options; chosen = std::move(pick); b.cls("open").set("aria-expanded", "true"); Made ul = el("ul", "dd-list"); string group; at = 0;
  for (size_t i = 0; i < options.size(); i++) { auto& o = options[i]; if (o.group != group) { group = o.group; if (!group.empty()) ul->add(el("li", "grp", safe(group))); } Made li = el("li", o.off ? "off" : "", safe(o.label)); li->set("aria-selected", o.value == value ? "true" : "false"); if (o.value == value) at = int(i); li->hovered = [i](bool on) { if (on && list) { at = int(i); for (size_t k = 0; k < rows.size(); k++) rows[k]->cls("hi", k == i); } }; li->on([i] { take(int(i)); }); rows.push_back(li.get()); ul->add(std::move(li)); }
  list = ul.get(); list->look("max-height:320px"); page::root.add(std::move(ul)); page::layoutNow(); Vec p = page::corner(b); double h = least(list->insideH, 320), below = page::view.h - p.y - b.h - 8, w = most(list->w, b.w); bool down = below >= h || below >= p.y - 8;
  list->look(str("min-width:%.0fpx;max-height:%.0fpx;left:%.0fpx;top:%.0fpx", b.w, least(320, down ? below : p.y - 12), most(8, least(p.x, page::view.w - w - 8)), down ? p.y + b.h + 4 : most(8, p.y - h - 4))); page::layoutNow(); mark(at);
}
Made make(const string& name, vector<Option> options, const string& value, std::function<void(const string&)> pick) {
  Made box = el("span", "dd"), b = el("button", "dd-btn"); auto now = std::make_shared<string>(value); const Option* cur = options.empty() ? nullptr : &options[0]; for (auto& o : options) if (o.value == value) cur = &o; if (cur) { b->say(cur->label); *now = cur->value; } b->set("aria-label", name); Node* it = b.get();
  auto toggle = [=] { if (list && button == it) close(); else unfold(*it, options, *now, [=](const string& v) { *now = v; pick(v); }); }; b->on(toggle); b->key = [=](const string& k) { bool mine = list && button == it; if (k == "Down" || k == "Up") { if (!mine) toggle(); else step(k == "Down" ? 1 : -1); return true; } if (!mine) return false; if (k == "Return" || k == "Keypad Enter" || k == "Space") take(at); else if (k == "Escape" || k == "Tab") close(); else return false; return true; };
  box->add(std::move(b)); return box;
}
bool event(const SDL_Event& e) { // a click somewhere else closes it; keys and a controller move in it
  if (!list) return false; double x = -1, y = -1; if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) { double k = SDL_GetWindowPixelDensity(app::window) / screen.rs; x = e.button.x * k; y = e.button.y * k; } else if (e.type == SDL_EVENT_FINGER_DOWN) { x = e.tfinger.x * page::view.w; y = e.tfinger.y * page::view.h; }
  if (x >= 0) { for (Node* n = page::at(x, y); n; n = n->parent) if (n == list || n == button) return false; close(); return true; }
  if (e.type == SDL_EVENT_KEY_DOWN) { auto k = e.key.scancode; if (k == SDL_SCANCODE_ESCAPE || k == SDL_SCANCODE_TAB) close(); else if (k == SDL_SCANCODE_DOWN) step(1); else if (k == SDL_SCANCODE_UP) step(-1); else if (k == SDL_SCANCODE_RETURN || k == SDL_SCANCODE_SPACE) take(at); else return false; return true; }
  if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) { auto b = e.gbutton.button; if (b == SDL_GAMEPAD_BUTTON_DPAD_DOWN) step(1); else if (b == SDL_GAMEPAD_BUTTON_DPAD_UP) step(-1); else if (b == SDL_GAMEPAD_BUTTON_SOUTH) take(at); else if (b == SDL_GAMEPAD_BUTTON_EAST) close(); return true; } return false;
}
}

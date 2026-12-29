// The settings: a notebook with one page per kind of setting. What there is to set is in data/text/settings.json: rows with
// a control, the name of the setting, and what each choice does. A few things draw their own rows: keys, controller, songs,
// saves.
#include "game/hud/hud.h"
#include "game/pace.h"
#include "look/sprites.h"
#include "meta/cabinet.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "screens/screens.h"
#include "sound/sound.h"
#include "platform/phone.h"
#include <SDL3/SDL_clipboard.h>
#include <SDL3/SDL_gamepad.h>

namespace screens::options {
static string tab = "Gameplay"; static const Json& T() { static const Json t = files::json("text/settings.json"); return t; }
static void draw();

// a setting has a new value: tell whoever has to do something about it
void apply(const string& k) {
  settings_file::save(); if (k == "fullscreen") app::setFullscreen(settings.fullscreen); if (k == "vsync") app::setVsync(settings.vsync); if (k == "theme" || k == "cb") { cabinet::apply(); page::recolour(); } if (k == "bulletOutline") { sprites::bulletOutline = settings.bulletOutline; sprites::clear(); }
  if (k == "announcer") settings.voice = settings.announcer != "off"; if (k == "lefty") page::root.cls("lefty", settings.lefty); if (k == "btnLabels") page::root.cls("blabels", settings.btnLabels); if (k == "keys" || k == "pad") input::load(); if (k == "textSize") fit(); if (k == "musicPick" || k == "titleSong") sound::music(game.mode == Mode::Attract ? "title" : "", game.wave, k == "musicPick" && settings.musicPick == "shuffle");
}

// ----- a row, and the line under its name that says what the current choice does -----
struct Now { Made line; vector<std::pair<string, Node*>> of; }; // the sentences for all choices lie on top of each other and one shows, so nothing moves when another is picked
static Now nowLine(const vector<std::pair<string, string>>& says) { Now n; n.line = el("small", "now"); for (auto& [v, t] : says) { if (t.empty()) continue; Node* s = nullptr; for (auto& k : n.line->kids) if (k->words() == t) s = k.get(); if (!s) { Made m = el("span", "", safe(t)); s = m.get(); n.line->add(std::move(m)); } n.of.push_back({v, s}); } if (n.of.empty()) n.line.reset(); return n; }
using Say = std::function<void(const string&)>;
static Say sayer(const Now& n) { return [of = n.of](const string& v) { Node* on = nullptr; for (auto& [k, s] : of) if (k == v) on = s; for (auto& [k, s] : of) s->cls("on", s == on); }; }
static void row(const string& name, const string& help, Made control, Made extra, Now now, bool sw) { Made r = el("div", sw ? "srow sw" : "srow"), lab = el("div", "lab", safe(name)), c = el("div", "player"); if (!help.empty()) lab->add(el("small", "", safe(help))); if (now.line) lab->add(std::move(now.line)); c->add(std::move(control)); if (extra) c->add(std::move(extra)); r->add(std::move(lab)); r->add(std::move(c)); need("set-body").add(std::move(r)); }
static Made small(const string& text, std::function<void()> go, const char* cls = "icon-btn") { Made b = el("button", cls, safe(text)); b->on(std::move(go)); return b; }
static string valueOf(const string& k) { if (k == "shake") return !settings.shake ? "off" : settings.shakeAmt < 0.75 ? "low" : "full"; string t = settings_file::text(k); return !t.empty() || k == "voiceName" ? t : fmtNum(settings_file::get(k)); }
static void setTo(const string& k, const Json& v) { if (k == "shake") { settings.shake = v.text() != "off"; settings.shakeAmt = v.text() == "low" ? 0.5 : 1; } else settings_file::set(k, v); apply(k); }

static void one(const Json& it) {
  if (phone::web && it[1].text() == "uiHaptics" && !phone::buzzes()) return;
  if (phone::is ? it[1].text() == "fullscreen" || it[1].text() == "vsync" : it[1].text() == "uiHaptics" || (phone::web && it[1].text() == "vsync")) return; // a phone has no windows, and a PC doesn't buzz. A browser always waits for the screen
  const string kind = it[0].text(), k = it[1].text(), name = it[2].text(), help = phone::mac && k == "fullscreen" ? "The green button of the window does the same." : it[3].text(); const Json& o = it[4];
  if (kind == "btn") { row(name, help, small(o["text"].text(), [k] { if (k == "btnSpeed") clip(pace::report(), "Copied. Paste it anywhere."); else layout::open("scr-settings"); }, "btn"), nullptr, {}, false); return; }
  if (kind == "tog") {
    Now now = nowLine({{"1", o["says"][0].text()}, {"0", o["says"][1].text()}}); Say say = sayer(now); Made b = el("button", "tog"); b->set("role", "switch").set("aria-label", name); Node* n = b.get(); auto sync = [=] { bool on = settings_file::get(k) != 0; n->set("aria-checked", on ? "true" : "false"); say(on ? "1" : "0"); }; sync(); b->on([=] { setTo(k, Json(settings_file::get(k) == 0)); sync(); });
    Made extra = k == "hints" ? small("Show again", [] { save::d["seen"] = Json(); save::soon(); toast("First-time hints will show again."); }) : nullptr; bool sw = !extra; row(name, help, std::move(b), std::move(extra), std::move(now), sw); return;
  }
  if (kind == "range") { double lo = o["min"].num(0), hi = o["max"].num(1); Made w = el("div", "rng"), i = el("input"), out = el("output"); Node *in = i.get(), *n = out.get(); i->set("type", "range").set("aria-label", name); in->least = 0; in->most = 100; in->step = 1; in->value = std::round((settings_file::get(k) - lo) / (hi - lo) * 100); auto sync = [=] { n->say(str("%d%%", int(std::lround(settings_file::get(k) * 100)))); }; sync(); in->input = [=] { setTo(k, Json(lo + (hi - lo) * in->value / 100)); sync(); }; w->add(std::move(i)); w->add(std::move(out)); row(name, help, std::move(w), nullptr, {}, false); return; }
  if (kind == "seg") {
    vector<std::pair<string, string>> says; auto key = [](const Json& v) { return v.isText() ? v.text() : fmtNum(v.num()); }; for (auto& x : o["opts"]) says.push_back({key(x[0]), x[2].text()}); Now now = nowLine(says); Say say = sayer(now); Made s = el("div", "seg"); Node* all = s.get(); s->set("role", "group").set("aria-label", name); string cur = valueOf(k); say(cur);
    for (auto& x : o["opts"]) { Json v = x[0]; Made b = el("button", "", safe(x[1].text())); Node* me = b.get(); b->set("aria-pressed", key(v) == cur ? "true" : "false"); b->on([=] { setTo(k, v); say(key(v)); for (auto& q : all->kids) q->set("aria-pressed", q.get() == me ? "true" : "false"); }); s->add(std::move(b)); } row(name, help, std::move(s), nullptr, std::move(now), false); return;
  }
  if (kind == "select") {
    vector<Option> opts; vector<std::pair<string, string>> says; auto add = [&](const string& v, const string& t, const string& does = "") { opts.push_back({v, t}); says.push_back({v, does}); };
    if (k == "cb") for (auto& x : T()["colourBlind"]) add(x[0].text(), x[1].text(), x[2].text()); else if (k == "theme") { add("auto", "Changes as you play", "Each chapter has its own colour, tinted by your palette."); add("chapter", "Chapters only", "Each chapter has its own colour, whatever your palette."); for (auto& t : theme::all()) add(t.id, t.name, "Every chapter and wave keeps this colour."); } else { add("", "Best available"); for (auto& v : sound::voices()) add(v, v); }
    Now now = nowLine(says); Say say = sayer(now); string cur = settings_file::text(k); say(cur); Made extra = k == "voiceName" ? small("Test", [] { sound::speak("The cat is alive. In this timeline."); }) : nullptr; row(name, help, menu::make(name, opts, cur, [=](const string& v) { setTo(k, Json(v)); say(v); }), std::move(extra), std::move(now), false);
  }
}

// ----- songs -----
static void songs() {
  auto& all = sound::songs(); auto pick = [&](const string& name, const string& key, vector<Option> opts, vector<std::pair<string, string>> says, auto about) { for (auto& t : all) { opts.push_back({t.id, t.locked ? "Locked: " + t.why : t.of.empty() ? t.name : t.name + " (" + t.of + ")", t.group, t.locked}); if (!t.locked) says.push_back({t.id, about(t)}); } Now now = nowLine(says); Say say = sayer(now); string cur = settings_file::text(key); bool there = false; for (auto& o : opts) there |= o.value == cur && !o.off; if (!there) cur = key == "titleSong" ? "menu" : "auto"; say(cur);
    row(name, "", menu::make(name, opts, cur, [=](const string& v) { setTo(key, Json(v)); say(v); }), key == "musicPick" ? small("Add your own…", [] { sound::addSongs([](int n) { toast(n ? "Added " + plural(n, "song") + "." : "Those files could not be read."); if (up("scr-settings")) draw(); }); }) : nullptr, std::move(now), false); };
  pick("Title song", "titleSong", {}, {}, [](auto& t) { return t.about; }); pick("Songs in a run", "musicPick", {{"auto", "Let the game choose"}, {"shuffle", "Shuffle everything unlocked"}}, {{"auto", "Each chapter plays its own song, and each boss its own theme."}, {"shuffle", "Plays everything you have unlocked, in a random order."}}, [](auto& t) { return t.group == "Your own" ? string("Every run plays only your own file.") : string("Every run plays only this song. Beat a boss to unlock its theme."); });
  bool own = false; for (auto& t : all) own |= t.group == "Your own"; if (own) { Made r = el("div", "btnrow one"); r->add(small("Remove your files", [] { sound::forgetSongs(); if (startsWith(settings.musicPick, "file:")) setTo("musicPick", Json("auto")); if (startsWith(settings.titleSong, "file:")) setTo("titleSong", Json("menu")); draw(); })); need("set-body").add(std::move(r)); }
}

// ----- keys and controller -----
static void waiting(Node& b, const char* text) { b.cls("wait").say(text); }
static void keys() {
  Node& box = need("set-body"); box.add(el("p", "", "Click a key to rebind it, then press the new key (Esc cancels). Each action can have two keys. The mouse always splits (left button) and folds (right button).")); Made g = el("div", "keys");
  for (int a = 0; a < int(Act::COUNT); a++) { g->add(el("span", "", safe(input::nameOf(Act(a))))); for (size_t k = 0; k < 2; k++) { auto& mine = input::keys[a]; Made b = el("button", "kb", safe(k < mine.size() ? input::keyName(mine[k]) : "—")); Node* n = b.get(); b->on([=] {
    draw(); (void)n; Node* me = need("set-body").all(".keys")[0]->all(".kb")[size_t(a) * 2 + k]; waiting(*me, "press a key"); input::nextButton = nullptr; input::nextKey = [=](const string& code) { if (code != "Escape") { for (int o = 0; o < int(Act::COUNT); o++) { auto v = input::keys[o]; std::erase(v, code); if (o == a) { if (k < v.size()) v[k] = code; else v.push_back(code); if (v.size() > 3) v.resize(3); } input::bind(Act(o), v); } } draw(); }; }); g->add(std::move(b)); } } // a key does one thing
  box.add(std::move(g)); Made r = el("div", "btnrow one"); r->add(small("Reset keys", [] { settings.keys = Json(); apply("keys"); draw(); })); box.add(std::move(r));
}
static string does(int b) { static const std::map<string, string> VERB = {{"dash", "sprint"}}; for (int a = 0; a < int(Act::COUNT); a++) for (int x : input::buttons[a]) if (x == b) { string id = input::idOf(Act(a)); auto it = VERB.find(id); return string(input::buttonName(b)) + " " + (it == VERB.end() ? id : it->second); } return ""; }
static string both(int i, int j) { for (auto& v : input::buttons) if (std::count(v.begin(), v.end(), i) && std::count(v.begin(), v.end(), j)) return string(input::buttonName(i)) + " · " + does(j); string a = does(i), b = does(j); return a + (!a.empty() && !b.empty() ? " · " : "") + b; }
static void diagram(Canvas& c, double w, double) { // a controller, with what each button does; what is pressed lights up
  c.save(); double k = w / 660; c.scale(k); c.translate(70, 0); c.fillStyle = hex(0x1e1838); c.strokeStyle = hex(0x5f5890); c.lineWidth = 2; c.beginPath(); c.moveTo(120, 70); c.bezierCurveTo(60, 70, 30, 200, 70, 230); c.bezierCurveTo(110, 250, 150, 190, 200, 180); c.lineTo(320, 180); c.bezierCurveTo(370, 190, 410, 250, 450, 230); c.bezierCurveTo(490, 200, 460, 70, 400, 70); c.closePath(); c.fill(); c.stroke();
  struct Spot { double x, y; string label; int button; int side = 0; }; Steering now = input::steering(); auto on = [&](int b) { return input::isDown(b); }; const Spot spots[] = {{118, 64, both(4, 6), 4}, {402, 64, both(5, 7), 5}, {392, 150, does(0), 0}, {432, 112, does(1), 1}, {352, 112, does(2), 2, -1}, {278, 112, does(9), 9, 1}, {140, 150, "Left stick: move", 100}, {330, 200, "Right stick: aim", 101}, {190, 205, "D-pad: menus", 12}};
  for (auto& s : spots) { bool lit = s.button == 100 ? input::pad && (now.mx || now.my) : s.button == 101 ? input::pad && now.held : on(s.button) || (s.button == 4 && on(6)) || (s.button == 5 && on(7)); c.fillStyle = lit ? hex(0x4cf2ff) : hex(0x2b2448); c.beginPath(); c.arc(s.x, s.y, s.button >= 100 ? 16 : 11); c.fill(); c.strokeStyle = hex(0x9a93c4); c.stroke(); hud::text(c, s.label, s.x + (s.side ? 0 : s.x > 260 ? 22 : -22), s.y + (s.side < 0 ? -18 : s.side ? 26 : 4), Font{Type::Mono, 11}, hex(0xece7ff), s.side ? Align::Center : s.x > 260 ? Align::Left : Align::Right); } c.restore();
}
static void controller() {
  Node& box = need("set-body"); string who = input::padName(); box.add(el("p", "pad-state", who.empty() ? "No controller detected. Plug one in and press a button." : "<b>● Controller detected: </b>" + safe(who))); box.add(el("p", "", "Click a button to change it, then press the new one on your controller. If another action was using it, the two swap.")); Made g = el("div", "keys");
  for (Act act : {Act::Split, Act::Fold, Act::Focus, Act::Dash, Act::Pause}) { int a = int(act); g->add(el("span", "", safe(input::nameOf(act)))); for (size_t k = 0; k < 2; k++) { auto& mine = input::buttons[a]; Made b = el("button", "kb", safe(k < mine.size() ? input::buttonName(mine[k]) : "—")); Node* n = b.get(); b->on([=] {
    if (input::nextButton) { input::nextButton = nullptr; draw(); return; } waiting(*n, "press a button"); input::nextKey = [](const string&) { input::nextButton = nullptr; draw(); }; input::nextButton = [=](int i) {
      input::nextKey = nullptr; auto P = input::buttons; vector<int> now[int(Act::COUNT)]; for (int o = 0; o < int(Act::COUNT); o++) now[o] = P[o]; auto& me = now[a]; int old = k < me.size() ? me[k] : -1, from = -1; for (int o = 0; o < int(Act::COUNT); o++) if (std::count(now[o].begin(), now[o].end(), i)) from = o;
      if (from >= 0 && from != a) { auto& F = now[from]; auto it = std::find(F.begin(), F.end(), i); if (old >= 0) *it = old; else if (F.size() > 1) F.erase(it); else { toast(string("That is the only button for ") + input::nameOf(Act(from)) + ". Give it another one first."); draw(); return; } } else if (from == a && size_t(std::find(me.begin(), me.end(), i) - me.begin()) != k) { std::erase(me, i); if (old >= 0) me.push_back(old); }
      if (!std::count(me.begin(), me.end(), i)) { if (k < me.size()) me[k] = i; else me.push_back(i); } for (int o = 0; o < int(Act::COUNT); o++) if (now[o] != P[o]) input::bindPad(Act(o), now[o]); draw(); }; }); g->add(std::move(b)); } }
  box.add(std::move(g)); Made r = el("div", "btnrow one"); r->add(small("Reset controller", [] { settings.pad = Json(); apply("pad"); draw(); })); box.add(std::move(r)); Made p = el("canvas", "pad"); p->set("width", "660").set("height", "250"); p->paint = diagram; p->alive = true; box.add(std::move(p));
}

// ----- saves -----
static void data() {
  Node& box = need("set-body"); box.add(el("p", "", "Progress is saved on this device automatically. To carry it to another device, or from Cloud Edition to this one, copy an export code and paste it into Import there.")); Made area = el("textarea", "code"); area->hide().set("aria-label", "Save code"); Node* code = area.get(); Made row = el("div", "btnrow");
  auto button = [&](const string& t, std::function<void(Node&)> go) { Made b = el("button", "btn", t); Node* n = b.get(); b->on([=] { go(*n); }); row->add(std::move(b)); };
  button("Export save", [code](Node&) { if (phone::web) { clip(save::code(), "Save code copied."); return; } code->hide(false); code->typed = save::code(); code->caret = 0; page::touch(); clip(code->typed, "Save code copied."); });
  button("Import save", [code](Node& b) {
    auto use = [](const string& given) { string why = save::why(given); if (!why.empty()) { toast(why); return; } save::take(given); cabinet::apply(); toast("Save loaded. Your old save is kept: Undo import brings it back."); title::refresh(); draw(); };
    if (phone::web) { phone::askCode("Import a save", "Paste your save code here. Your old save is kept.", use); return; } if (code->hidden() || !b.has("ready")) { code->hide(false); code->typed.clear(); code->set("placeholder", "Paste a save code here, then press Import save again."); b.cls("ready"); if (phone::is) { if (char* t = SDL_GetClipboardText()) { if (startsWith(trim(t), "QCAT")) code->typed = trim(t); SDL_free(t); } toast(code->typed.empty() ? "Copy a save code first, then press Import save." : "This is the code you copied. Press Import save again to use it."); if (code->typed.empty()) b.cls("ready", false); page::touch(); return; } page::focus(code); return; } use(code->typed); });
  if (save::canUndo()) button("Undo import", [](Node&) { save::undo(); cabinet::apply(); toast("Your previous save is back."); title::refresh(); draw(); });
  button("Erase all progress", [](Node& b) { twice(b, "Click again to erase everything", [] { save::reset(); cabinet::apply(); toast("All progress erased."); title::refresh(); draw(); }); });
  box.add(std::move(row)); box.add(std::move(area));
}

// ----- the page -----
static void snap() { // it is ruled every 28 points: each row is rounded up to whole lines, so that every row starts on a line
  Node& box = need("set-body"); for (auto& k : box.kids) k->look("min-height", ""); page::layoutNow(); vector<double> h; for (auto& k : box.kids) h.push_back(k->h); for (size_t i = 0; i < h.size(); i++) if (h[i] > 0) box.kids[i]->look("min-height", str("%.0fpx", most(1, std::ceil((h[i] - 0.5) / 28)) * 28)); page::layoutNow();
}
static void rows(const Json& list, bool sound) { int k = 0; for (auto& it : list) { if (phone::is && it.text() == "Window") continue; if (it.isText()) need("set-body").add(el("h3", "set-h", safe(it.text()))); else if (it.isNull()) { if (sound) songs(); else if (k++ == 0) keys(); else controller(); } else one(it); } }
static void draw() {
  unsure();
  menu::close(); input::nextKey = nullptr; input::nextButton = nullptr; Node &box = need("set-body"), &tabs = need("set-tabs").clear(); double was = box.scrollY; box.clear(); vector<string> names; for (auto& t : T()["tabs"]) names.push_back(t[0].text()); names.push_back("Save"); int at = 0; const Json& pages = T()["pages"];
  for (size_t i = 0; i < names.size(); i++) { const string& n = names[i]; if (n == tab) at = int(i); Made t = el("button", "tab", str("<span class=\"tno\">6.%d</span>", int(i) + 1) + n); t->set("role", "tab").set("aria-selected", n == tab ? "true" : "false").look("--tc", pages[n][0].text("#4cf2ff")); t->on([n] { if (n == tab) return; tab = n; draw(); need("set-body").scrollY = 0; if (Node* on = need("set-tabs").find("[aria-selected=\"true\"]")) { page::focus(on); page::layoutNow(); page::scrollTo(*on); } }); tabs.add(std::move(t)); }
  box.look("--tc", pages[tab][0].text("#4cf2ff")); box.add(el("div", "pg-h", str("<span class=\"pg-no\">§6.%d</span><h3 class=\"pg-t\">", at + 1) + (tab == "Save" ? "Your data" : tab) + "</h3>")); if (const string& n = pages[tab][1].text(); !n.empty()) box.add(el("p", "pg-note", safe(n)));
  if (tab == "Save") data(); else if (tab == "Controls") { bool glass = input::touch || page::view.coarse; for (const char* k : {"press", glass ? "touch" : "keys", "buzz", glass ? "keys" : "touch"}) rows(T()["controls"][k], false); } else for (auto& t : T()["tabs"]) if (t[0].text() == tab) rows(t[1], tab == "Sound"); snap(); box.scrollY = was;
}
void again(bool other) { if (up("scr-settings")) other ? draw() : snap(); } // the screen has a new size. other: it was turned, and the HUD has other sizes now
void open(const string& from) { show("scr-settings", from); draw(); page::focus(&need("b-set-back")); }
void start() {
  click("b-set-back", [] { menu::close(); input::nextKey = nullptr; input::nextButton = nullptr; hide("scr-settings"); }); click("b-settings", [] { open("scr-title"); }); click("p-settings", [] { open("scr-pause"); });
  sprites::bulletOutline = settings.bulletOutline; page::root.cls("lefty", settings.lefty).cls("blabels", settings.btnLabels);
}
}

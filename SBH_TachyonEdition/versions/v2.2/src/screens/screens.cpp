#include "platform/phone.h"
#include "screens/screens.h"
#include "core/files.h"
#include "draw/gpu.h"
#include "game/announce.h"
#include "game/camera.h"
#include "game/hud/hud.h"
#include "meta/runsave.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "platform/app.h"
#include "platform/input.h"
#include "sound/sound.h"
#include <SDL3/SDL_clipboard.h>
#include <ctime>
#include <deque>

namespace screens {
bool quit = false; Setup now;
namespace {
std::unordered_map<string, string> cameFrom;                    // which page to go back to
std::deque<Note> waiting; double slipT = -1, slipGap = 0;      // the notes at the edge of the screen, one after another
struct { Node* button = nullptr; string note; double t = 0; vector<Made> kids, kept; } ask;  // the button that waits for its second press
constexpr const char* OVERLAYS[] = {"scr-guide", "scr-settings", "scr-notebook", "scr-grants", "scr-setup", "scr-cabinet", "scr-refs", "scr-paper"};
constexpr const char* PAGES[] = {"scr-title", "scr-pause", "scr-over", "scr-win", "scr-choice", "scr-tutoffer", "scr-daily", "scr-map", "scr-room"};
constexpr const char* ONE_PAGE[] = {"scr-setup", "scr-pause", "scr-choice", "scr-room", "scr-daily", "scr-tutoffer", "scr-over", "scr-win"}; // these fit a phone without scrolling
void hands(bool playing) { input::playing = playing; input::clear(); page::root.cls("playing", playing || game.state == State::Paused || game.state == State::Choice); }
void slip(const vector<Note>& lines, double seconds) {
  Node& t = need("toast"); t.clear(); const char* sound = "";
  for (auto& n : lines) { if (lines.size() > 1) t.add(el("p")); Node& to = lines.size() > 1 ? *t.kids.back() : t; if (!n.title.empty()) to.add(el("b", "", safe(n.title) + ". ")); Made w = std::make_unique<Node>(); w->text = n.text; to.add(std::move(w)); if (!*sound) sound = n.sound; }
  t.cls("on"); slipT = seconds; if (*sound) sfx(sound);
}
// What to say next: all publications that are waiting in one line, and up to three notes together. A sideways phone has room for two,
// on an upright one more than one would reach the cats
void nextSlip() {
  size_t room = !phone() ? 3 : page::view.w > page::view.h ? 2 : 1; vector<Note> lines; double longest = 0;
  while (!waiting.empty() && lines.size() < room) {
    Note n = std::move(waiting.front()); waiting.pop_front(); if (n.paper.empty()) { lines.push_back(std::move(n)); continue; }
    vector<string> names{n.paper}; for (auto it = waiting.begin(); it != waiting.end();) if (it->paper.empty()) ++it; else { names.push_back(it->paper); n.cites += it->cites; n.medals += it->medals; it = waiting.erase(it); }
    if (size_t k = names.size(); k > 1) {
      string last = k > 4 ? str("%d more", int(k) - 4) : names.back(); names.resize(std::min<size_t>(4, k - 1)); n.title = "Published: " + join(names, ", ") + " and " + last;
      n.text = "+" + fmtInt(n.cites) + " citations" + (n.medals ? str(", +%d medal%s", n.medals, n.medals == 1 ? "" : "s") : "") + "."; n.seconds = 4.8;
    } lines.push_back(std::move(n));
  }
  for (auto& n : lines) longest = most(longest, n.seconds); slip(lines, least(longest + 1.4 * double(lines.size() - 1), game.calmLeft() + 1.5)); // gone soon after the next fight begins
}
void queue(const Note& n) { waiting.push_back(n); if (waiting.size() <= 12) return; auto tip = std::find_if(waiting.begin(), waiting.end(), [](const Note& w) { return w.paper.empty(); }); waiting.erase(tip == waiting.end() ? waiting.begin() : tip); }
bool back() { // Escape, or B on a controller
  if (layout::editing) { layout::close(); return true; }
  if (up("scr-choice") || up("scr-room") || up("scr-map")) return true; for (const char* id : {"scr-daily", "scr-tutoffer"}) if (up(id)) { need(id).hide(); return true; }
  for (const char* id : OVERLAYS) if (up(id)) { hide(id); return true; } if (up("scr-pause")) { resume(); return true; } return true;
}
void asked(const Ask& a) { hands(false); page::root.cls("playing"); switch (a.what) { case Ask::Pause: pause(); break; case Ask::Special: choice::special(a); break; case Ask::School: choice::school(a); break; case Ask::Discovery: choice::discovery(a); break; case Ask::Map: map::open(); break; case Ask::Room: choice::room(a); break; case Ask::GameOver: report::over(); break; case Ask::Victory: report::won(); break; } }
}
bool up(const string& id) { Node* n = page::id(id); return n && !n->hidden(); }
bool open() { return page::showing(); }
void show(const string& id, const string& from) { cameFrom[id] = from; if (!from.empty()) need(from).hide(); need(id).hide(false); page::focus(nullptr); fit(); }
void hide(const string& id) {
  need(id).hide(); string from = cameFrom[id]; cameFrom[id].clear(); if (from.empty()) return; need(from).hide(false); page::focus(nullptr); if (from == "scr-title") title::refresh(); if (from == "scr-pause") pausing::refresh(); fit();
}
void hideAll() { unsure(); menu::close(); bench::show(false); for (const char* id : PAGES) need(id).hide(); for (const char* id : OVERLAYS) need(id).hide(); page::focus(nullptr); }
void click(const string& id, std::function<void()> fn) { need(id).on(std::move(fn)); }
bool phone() { return page::view.w <= 560 || (page::view.h <= 520 && page::view.coarse); }

// ----- making it fit -----
static bool shown(const Node& n) { for (const Node* k = &n; k; k = k->parent) if (!k->style || k->show == page::Show::None) return false; return true; }
// The title and the references are laid out in units of the window, so they fit as they are. If a long word or a bigger text
// size still pushes something out, the unit gets a little smaller
static void fitPaper(Node& p) {
  static const char *const WIDE = ".pp-tog,.pp-gear,.pp-exit,.pp-ed,.pp-back,.pp-dates,h1>span,.ket,.toc-i,.toc-i .tx,.pp-mode,.pp-link,#cited,.pp-go .ct,.pp-new>span,.rp-tabs button,.rp-nav b,.rp-nav span", *const TALL = ".abstract,.pp-meta,.pp-play,.toc,.pp-foot,.rp-refs,.rp-hist";
  auto spills = [](Node& e) { for (Node* k : e.flow) if (!k->isText() && k->style && !k->style->out() && k->around == &e && (k->y + k->h > e.h + 2 || k->y < -2)) return true; return e.insideH > e.h + 2; }; // something in it stands out above or below
  auto over = [&] {
    page::layoutNow(); Vec c = page::corner(p); double right = c.x + p.w - p.padR + 1, bottom = c.y + p.h + 1; if (p.insideH > p.h + 1) return true;
    for (Node* e : p.all(WIDE)) if (shown(*e)) { if (e->show != page::Show::InlineBlock && e->show != page::Show::Inline && e->insideW > e->w + 1) return true; if (page::corner(*e).x + e->w > right) return true; } for (Node* e : p.all(TALL)) if (shown(*e) && (spills(*e) || page::corner(*e).y + e->h > bottom)) return true; return false;
  };
  auto set = [&](const char* name, double k) { p.look(name, k > 0 ? str("%.3f", k) : ""); }; for (const char* v : {"--tk", "--ft", "--fl"}) set(v, 0); double top = (page::view.coarse ? 1.1 : 1) * settings.textSize, base = least(1, top); // bigger text first takes the room that is there: the labels on one line, then the text that wraps
  set("--ft", base); set("--fl", base); for (double k = 0.98; k > 0.7 && over(); k -= 0.02) set("--tk", k); for (const char* v : {"--fl", "--ft"}) for (double k = top; k > base + 1e-6; k -= 0.02) { set(v, k); if (!over()) break; set(v, base); }
}
void fit() {
  page::root.look("--ts", str("%.3f", settings.textSize));
  for (auto& k : page::root.kids) {
    if (!k->has("screen") || k->hidden()) continue; Node* p = nullptr; for (auto& q : k->kids) if (!q->isText()) { p = q.get(); break; } if (!p) continue; if (p->has("preprint")) { fitPaper(*p); continue; }
    bool one = false; for (const char* id : ONE_PAGE) one |= k->id == id; p->look("zoom", ""); p->look("--fz", ""); if ((phone() && !one) || k->id == "scr-notebook" || p->has("guide")) continue; // long lists scroll inside their box on a phone; the notebook fits itself
    auto over = [&] { page::layoutNow(); return p->insideH > p->h + 1 || k->insideH > k->h + 1; }; if (!over()) continue; auto set = [&](double z) { p->look("zoom", str("%.3f", z)); p->look("--fz", str("%.3f", z)); };
    double lo = 0.62, hi = 1; for (int i = 0; i < 7; i++) { double z = (lo + hi) / 2; set(z); if (over()) hi = z; else lo = z; } set(lo); // text wraps differently at every size, so this tries sizes instead of working one out
  }
}
void grid(Node& g, double small, bool even) {
  page::layoutNow(); vector<Node*> kids; for (auto& k : g.kids) if (!k->isText()) kids.push_back(k.get()); int n = int(kids.size()); if (!n) return; double w = g.w > 0 ? g.w : 860; int c = std::max(1, std::min(3, int((w + 10) / (small + 10))));
  for (; c > 1; c--) if (n % c == 0 || n % c >= c - 1 || (even && n % c)) break; int rest = even && c > 2 ? n % c : 0; g.look("grid-template-columns", str("repeat(%d, minmax(0, 1fr))", rest ? c * rest : c)); if (even) for (int i = 0; i < n; i++) kids[size_t(i)]->look("grid-column", rest ? str("span %d", i < n - rest ? rest : c) : "");
}

// ----- a run -----
static void begun() { game.countdown = 0; hands(true); sound::click("confirm"); }
void play(const Setup& s) {
  bool same = &s == &now; if (!same) now = s; hideAll(); hushToasts(Keep::Papers); if (s.mode == Mode::Arcade) runsave::abandon(); hands(true); game.newRun(now.mode, now.wave, now.options); if (game.playing()) begun(); laboratory::open(now.mode == Mode::Lab);
}
void restart() { runsave::clear(); play(now); }
void goOn() { if (!runsave::any()) { title::refresh(); return; } hideAll(); hushToasts(Keep::Papers); const Json& s = runsave::saved(); now = {Mode::Arcade, s["stats"]["startWave"].whole(1), {.difficulty = s["difficulty"].text(), .variant = variantOf(s["variant"].text()), .daily = s["daily"].text()}}; hands(true); runsave::go(); if (game.playing()) begun(); } // Restart goes back to where this run began
void pause(const string& why) {
  if (!game.playing() || game.mode == Mode::Attract || open()) return; game.countdown = 0; runsave::mark(); game.state = State::Paused; hands(false); hushToasts(Keep::All); save::soon(); pausing::refresh(); static const vector<string> SAYINGS = {"The wavefunction is holding its breath.", "Time is frozen. Mostly.", "The cat is in a superposition of paused and unpaused.", "Nobody is looking. Anything could happen."};
  need("pause-sub").cls("ask", !why.empty()).say(why.empty() ? looks().pick(SAYINGS) : why); show("scr-pause");
}
void resume() {
  if (game.state != State::Paused) return; hideAll(); game.state = State::Playing; hands(true); if (settings.countdown && !announce::reading()) { game.countdown = 1.95; sfx("tick"); } // a card on the screen holds the run still already, so there is nothing to count down to
}
void home() { if (!boot::on) sound::music("title"); need("scr-title").hide(false); title::refresh(); }
void toTitle() { hideAll(); hushToasts(Keep::Papers); need("lab").hide(); runsave::suspend(); game.newRun(Mode::Attract); hands(false); page::root.cls("playing", false); home(); }
void leave() { if (game.mode == Mode::Arcade) runsave::suspend(); save::write(); settings_file::save(); }
void keep() { if (game.mode == Mode::Arcade) runsave::mark(); save::write(); settings_file::save(); }

// ----- small things -----
void toast(const string& text, double seconds) { slip({{"", text, seconds}}, seconds); }
void hushToasts(Keep k) { // hides what is showing. What still waits can come back later: all of it after a pause, only publications in a new run
  if (k != Keep::All) std::erase_if(waiting, [&](const Note& n) { return k == Keep::Nothing || n.paper.empty(); }); slipT = -1; slipGap = 0.4; need("toast").cls("on", false);
}
Made icon(const string& name) { static const Json all = files::json("pages/icons.json"); Made i = el("svg", "ico", all[name].text()); i->set("viewBox", "0 0 24 24"); return i; }
void withIcon(Node& n, const string& name) { for (auto& k : n.kids) if (k->tag == "svg") return; Made i = icon(name); i->parent = &n; n.kids.insert(n.kids.begin(), std::move(i)); page::touch(); }
void withIcon(const string& id, const string& name) { withIcon(need(id), name); }
bool asking(const string& id) { return ask.button && ask.button == &need(id); }
void unsure() {
  if (!ask.button) return; Node& b = *ask.button; ask.button = nullptr; b.look("min-width", ""); b.cls("sure", false).clear(); for (auto& k : ask.kids) b.add(std::move(k)); ask.kids.clear();
  if (!ask.note.empty()) { Node& n = need(ask.note); n.cls("ask", false).clear(); for (auto& k : ask.kept) n.add(std::move(k)); ask.kept.clear(); } fit();
}
void twice(Node& b, const string& words, std::function<void()> go, const string& why, const string& note) {
  if (ask.button == &b) { if (page::now - ask.t < 0.25) return; unsure(); go(); return; } unsure(); ask.button = &b; ask.note = note; ask.t = page::now; b.look("min-width", str("%.0fpx", b.w));
  auto keep = [](Node& from, vector<Made>& to) { to = std::move(from.kids); from.kids.clear(); page::touch(); }; keep(b, ask.kids); b.cls("sure").say(words); if (!note.empty()) { Node& n = need(note); keep(n, ask.kept); n.say(why); n.cls("ask"); } fit();
}
void sure(const string& id, std::function<void()> go, const string& why, const string& note) { twice(need(id), "Press again", std::move(go), why, note); }
const Json& words() { static const Json w = files::json("text/words.json"); return w; }
string causeText(const string& c) { string k = c.empty() ? "bullet" : c; const Json& t = words()["causeText"][k]; return t.isText() ? t.text() : (enemies::isBody(k) ? "run over by " : "measured by ") + k; }
string when(double ms) {
  double s = (save::nowMs() - ms) / 1000; if (s < 90) return "just now"; if (s < 3600) return str("%.0f min ago", s / 60); if (s < 86400) return str("%.0f h ago", s / 3600);
  std::time_t t = std::time_t(ms / 1000); std::tm* d = std::localtime(&t); return d ? std::to_string(d->tm_mday) + " " + std::as_const(words())["months"][size_t(d->tm_mon)].text() : "";
}
void handwrite(const vector<Node*>& where, bool underline) { // a small tilt, height and ink for each word, worked out from the words themselves, so the same text always looks the same
  for (Node* e : where) {
    if (e->attr("data-hw")) continue; e->set("data-hw", "1"); u32 h = 7; auto roll = [&] { h = (h ^ (h >> 15)) * 2246822519u + 0x9e3779b9u; return double(h ^ (h >> 13)) / 4294967296 - 0.5; };
    std::function<void(Node&)> walk = [&](Node& n) {
      vector<Made> kids = std::move(n.kids); n.kids.clear(); for (auto& k : kids) {
        if (!k->isText()) { if (!k->has("cstamp") && !k->has("bar")) walk(*k); n.add(std::move(k)); continue; }
        const string t = k->text; size_t i = 0; while (i < t.size()) {
          size_t from = i; bool gap = isspace(u8(t[i])); while (i < t.size() && bool(isspace(u8(t[i]))) == gap) i++; string w = t.substr(from, i - from); if (gap) { Made space = std::make_unique<Node>(); space->text = " "; n.add(std::move(space)); continue; }
          for (size_t q = 0; q < w.size();) h = h * 31 + utf8Next(w, q); double small = least(1, 5.0 / countChars(w)), turn = roll() * 3.4 * small, up = roll() * 2.2, dark = 0.93 + roll() * 0.14; // a long word swings less
          Made s = el("span", "w"); s->say(w); s->look(str("--wr:%.2fdeg;--wy:%.2fpx;--wo:%.2f", turn, up, dark)); n.add(std::move(s));
        }
      }
    }; walk(*e); if (underline) e->cls("inkh");
  } page::touch();
}
string plural(int n, const string& one, const string& many) { return std::to_string(n) + " " + (n == 1 ? one : many.empty() ? one + "s" : many); }
void clip(const string& text, const string& said) { if (phone::web) phone::copy(text, [said] { toast(said); }); else toast(SDL_SetClipboardText(text.c_str()) ? said : "The clipboard is not available."); }
string color(Rgb c) { return str("#%02x%02x%02x", int(clamp(c.r, 0, 255)), int(clamp(c.g, 0, 255)), int(clamp(c.b, 0, 255))); }
string color(int hue) { return color(PAL[hue]); }

// ----- the program -----
void backKey() { // Android's back button: one page back, pause during a run, and out of the game from the title page
  if (input::playing && !open()) { pause(); return; } bool deep = layout::editing || photo::on || menu::isOpen() || up("scr-daily") || up("scr-tutoffer"); for (const char* id : OVERLAYS) deep |= up(id); if (up("scr-title") && !deep) { app::minimise(); return; }
  SDL_Event e{}; e.type = SDL_EVENT_KEY_DOWN; e.key.scancode = SDL_SCANCODE_ESCAPE; event(e); e.type = SDL_EVENT_KEY_UP; event(e);
}
bool event(const SDL_Event& e) {
  if (boot::event(e) || photo::event(e) || glass::event(e) || layout::event(e)) return true; if (!input::nextKey && lesson::event(e)) return true;
  if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
    string code = input::codeOf(e.key.scancode); if (input::nextKey) { input::event(e); return true; }
    if (!input::playing) { input::watch(e); if (theme::gloss()) return true; }
    if (up("scr-choice") && (startsWith(code, "Digit") || startsWith(code, "Numpad")) && isdigit(u8(code.back()))) return choice::number(code.back() - '1');
    if (game.trial && code == "Backquote") { bench::show(!bench::shown()); return true; }
    if (up("scr-pause") && code == "KeyP" && !page::focused) { resume(); return true; }
    if ((code == "Enter" || code == "NumpadEnter") && !(page::focused && page::focused->focusShown)) { // Enter takes what stands out, without choosing it first
      for (const char* id : {"scr-daily", "scr-tutoffer"}) if (up(id)) { page::press(need(id).find(".btn-primary")); return true; } if (up("scr-title")) return title::enter();
    }
  }
  if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) { if (input::nextButton) return true; if (e.gbutton.button == SDL_GAMEPAD_BUTTON_START && up("scr-pause")) { resume(); return true; } }
  if (menu::event(e)) return true; if (!page::event(e)) return false; if (e.type != SDL_EVENT_KEY_DOWN) input::watch(e); return true;
}
static void edges() { // the part of the screen that is clear of the camera and the round corners, for the pages and for the HUD
  static double was[4] = {}; const double now[4] = {app::edges.l, app::edges.t, app::edges.r, app::edges.b}; if (std::equal(was, was + 4, now)) return; std::copy(now, now + 4, was);
  auto& v = page::view; v.sl = now[0]; v.st = now[1]; v.sr = now[2]; v.sb = now[3]; hud::safe = {now[0], now[1], now[2], now[3]}; page::resize(); fit(); glass::place();
}
void tick(double dt) {
  if (slipT > 0) { if ((slipT -= dt) <= 0) { need("toast").cls("on", false); slipGap = 0.38; } } else if ((slipGap -= dt) <= 0 && !waiting.empty() && !up("scr-choice") && game.calm()) nextSlip(); // notes wait until the player has chosen, and until the fight is over
  if (ask.button && page::now - ask.t > 4) unsure(); title::tick(dt); bench::tick(dt); static double w = 0, h = 0; static bool coarse = false; page::view.coarse = input::touch; edges(); page::update(dt); if (w != page::view.w || h != page::view.h || coarse != page::view.coarse) { w = page::view.w; h = page::view.h; if (coarse != page::view.coarse) page::resize(); coarse = page::view.coarse; bool other = settings_file::turned(h > w); if (up("scr-map")) map::refresh(); fit(); lab_notes::turned(); options::again(other); glass::place(); laboratory::place(); layout::turned(); } glass::tick(); lesson::tick(); layout::tick(); photo::tick(dt);
}
void draw(GpuCanvas& c) { page::draw(c); boot::draw(c); }
void start() { // boot.html is left out: screens/boot.cpp draws the box itself
  vector<string> files; for (auto& f : split(files::data("pages/order.txt"), '\n')) if (!f.empty() && f != "boot") files.push_back("pages/" + f + ".html"); page::view.scale = app::scale; page::view.w = screen.w; page::view.h = screen.h; page::start(files::data("pages/style.css") + files::data("pages/own.css"), files);
  hideAll(); for (const char* id : {"btn-edit", "lab", "photo-bar"}) need(id).hide(); page::back = back; page::felt = [](Node&, const char* what) { sound::click(what); };
  title::start(); setup::start(); options::start(); pausing::start(); report::start(); sheet::start(); choice::start(); map::start(); cursors::start(); grants::start(); cabinet_page::start(); lab_notes::start(); guide::start(); refs::start(); layout::start(); glass::start(); lesson::start(); photo::start(); laboratory::start(); bench::start(); events::on<Ask>(asked); events::on<Note>(queue);
}
}

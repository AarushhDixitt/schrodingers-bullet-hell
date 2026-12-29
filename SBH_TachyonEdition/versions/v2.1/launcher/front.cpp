#include "launcher/front.h"
#include "core/files.h"
#include "core/log.h"
#include "core/text.h"
#include "core/version.h"
#include "launcher/copies.h"
#include "launcher/saves.h"
#include "launcher/shelf.h"
#include "launcher/system.h"
#include "launcher/tasks.h"
#include "meta/daily.h"
#include "page/page.h"
#include "platform/app.h"
#include <SDL3/SDL.h>

namespace front {
using namespace page; bool leaving = false, wantsAway = false;
namespace {
constexpr const char *CLOUD = "https://aarushhdixitt.github.io/schrodingers-bullet-hell/", *SOURCE = "https://github.com/AarushhDixitt/schrodingers-bullet-hell", *PAGES[] = {"front", "news", "settings", "copies"};
constexpr const char *GATE = R"(<path d="M3.5 10.5l8.5 3.5 8.5-3.5"/><path d="M3.5 10.5v8l8.5 3.5 8.5-3.5v-8"/><path d="M12 14v8"/><path d="M8 7.5l-1-4 3 2.2h4l3-2.2-1 4"/><path d="M3.5 10.5l3-3M20.5 10.5l-3-3"/>)", *DOWN = R"(<path d="M12 4v11M7.5 10.5L12 15l4.5-4.5M5 19.5h14"/>)";
struct Options { bool close = true, automatic = false, skip = false; string tried; } options; // tried: the last launcher that came by itself. If it somehow didn't help, it isn't fetched again and again
string source, shown = "front", wrong, repairText; bool stale = true, history = false, asked = false, online = false, repairBad = false; double sinceAsk = 0;
bool looking = false, answered = false, byHand = false; double lookT = 0; string lookedAt; // is GitHub being asked right now, has it answered, was it the player who asked
struct Work { bool on = false; string v, verb; double bytes = 0; net::Watch watch; } work; string readySetup;                // work: the one thing being downloaded. readySetup: an update that waits until the game is closed
SDL_Process* game = nullptr; string gameV; vector<copies::Copy> kept;
Node* sureOf = nullptr; double sureT = 0; string sureWas;

// ----- the launcher's own settings -----
string path() { return files::saveFolder() + "launcher/launcher.json"; }
void load() { string t; if (!files::read(path(), t)) return; Json j = Json::parse(t); options = {j["close"].yes(true), j["automatic"].yes(), j["skip"].yes(), j["tried"].text()}; }
void store() { Json j = Json::object(); j["close"] = options.close; j["automatic"] = options.automatic; j["skip"] = options.skip; j["tried"] = options.tried; files::write(path(), j.write(true)); }

bool knows(const string& v) { return !shelf::newer("1.3", v); }                                          // since 1.3 the game can be told where to begin
string size(double bytes) { return str("%.0f MB", most(1, bytes / 1e6)); }
void turnTo(const string& p) { shown = p; sureOf = nullptr; if (p == "copies") kept = copies::all(); stale = true; }

// ----- playing -----
void play(const string& v, const vector<string>& more = {}) {
  if (game) return; wrong.clear(); if (wrong = saves::turn(v); !wrong.empty()) { stale = true; return; }
  string exe = shelf::program(v), in = exe.substr(0, exe.rfind('/')); vector<const char*> words{exe.c_str()}; string app = exe.substr(0, exe.find("/Contents/"));
  if (MAC) { words = {"open", "-W", "-n", app.c_str()}; if (!more.empty()) words.push_back("--args"); } // a Mac's own program for opening apps. It brings the game to the front, and it waits (-W) until the game is closed
  for (auto& m : more) words.push_back(m.c_str()); words.push_back(nullptr);
  SDL_PropertiesID p = SDL_CreateProperties(); SDL_SetPointerProperty(p, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, words.data()); SDL_SetStringProperty(p, SDL_PROP_PROCESS_CREATE_WORKING_DIRECTORY_STRING, in.c_str());
  for (int i = 0; !(game = SDL_CreateProcessWithProperties(p)) && MAC && i < 10; i++) SDL_Delay(30); SDL_DestroyProperties(p); // on a Mac it can fail if a download beside it closes a file at the same moment
  if (!game) { logLine("could not start %s: %s", exe.c_str(), SDL_GetError()); wrong = string(SYSTEM) + " couldn’t start it. Settings, Repair may help."; } else { gameV = v; wantsAway = options.close; } stale = true;
}

// ----- getting -----
void done(const string& why) { work.on = false; wrong = why == "Stopped." ? "" : why; stale = true; }
void bring(const string& v) {
  const shelf::Version* k = shelf::find(v); if (!k || work.on) return; work.on = true; work.v = v; work.bytes = k->bytes; work.verb = k->here ? "Repairing" : "Installing"; work.watch.share = 0; work.watch.stop = false; wrong.clear(); stale = true;
  tasks::start([k = *k] { string why = shelf::bring(k, work.watch); tasks::later([why] { shelf::again(); if (why.empty() && shelf::best()) windows::tellVersion(shelf::best()->v); done(why); }); });
}
void finishSetup() { if (readySetup.empty() || game) return; if (windows::update(readySetup, shelf::home())) leaving = true; else done(string(SYSTEM) + " couldn’t start the update."); readySetup.clear(); }
void update() { // the newest version. If there is a newer launcher as well, Windows' installer fetches both. A Mac has none, so there the game comes first, then the launcher
  if (work.on) return; auto s = shelf::setup(); auto* n = shelf::newest(); if (s.v.empty()) { if (n && !n->here) bring(n->v); return; } shelf::Version first; if (MAC && n && !n->here) first = *n;
  work.on = true; work.v = s.v; work.bytes = first.v.empty() ? s.bytes : first.bytes; work.verb = "Getting"; work.watch.share = 0; work.watch.stop = false; wrong.clear(); stale = true;
  tasks::start([s, first] {
    string at, why; if (!first.v.empty()) { why = shelf::bring(first, work.watch); tasks::later([s] { shelf::again(); work.bytes = s.bytes; }); work.watch.share = 0; }
    if (why.empty()) why = shelf::bringSetup(s, work.watch, at); tasks::later([=] { done(why); if (why.empty()) { readySetup = at; finishSetup(); } });
  });
}
void repair() {
  if (work.on || game) return; vector<shelf::Version> here; for (auto& k : shelf::all()) if (k.here) here.push_back(k); work.on = true; work.v.clear(); work.verb = "Checking"; work.watch.share = 0; work.watch.stop = false; repairText = "Checking every file ..."; repairBad = false; stale = true;
  tasks::start([here] {
    vector<string> fixed; string why; for (auto& k : here) if (!shelf::whole(k.v)) { if (string w = k.file.empty() ? "Repairing needs the internet." : shelf::bring(k, work.watch); w.empty()) fixed.push_back(k.v); else why = w; }
    tasks::later([=] { shelf::again(); work.on = false; repairBad = !why.empty(); repairText = !why.empty() ? why : fixed.empty() ? "Every file is as it should be" : "Repaired " + join(fixed, " and "); stale = true; });
  });
}
string brief(string f) { if (f.size() > 1) f.pop_back(); if (const char* me = MAC ? getenv("HOME") : nullptr; me && *me && f.starts_with(string(me) + "/")) f = "~" + f.substr(strlen(me)); return countChars(f) > 46 ? f.substr(0, 3) + " … " + f.substr(f.find_last_of("/\\", f.size() - 32)) : f; } // a folder's name, short enough for one line
string homeNote() { return files::saveFolder() + "launcher/home.txt"; }
void SDLCALL picked(void*, const char* const* f, int) { // the player has chosen a folder for the game, or not
  if (!f || !*f) return; tasks::later([to = string(*f) + "/Schrödinger's Bullet Hell/"] {
    if (work.on || shelf::best()) return; if (SDL_CreateDirectory(to.c_str()) && files::write(to + "test", "")) { SDL_RemovePath((to + "test").c_str()); files::write(homeNote(), to); shelf::use(to); shelf::again(); wrong.clear(); } else wrong = string(SYSTEM) + " doesn’t let me write in that folder. Please choose another one."; stale = true;
  });
}
void openHome() { string url = MAC ? "file://" : "file:///"; for (char c : shelf::home()) url += MAC && !isalnum(u8(c)) && !strchr("/-_.", c) ? str("%%%02X", u8(c)) : string(1, c); SDL_OpenURL(url.c_str()); } // a Mac wants spaces and the like written as %20
string clockNow() { SDL_Time t = 0; SDL_DateTime d{}; SDL_GetCurrentTime(&t); SDL_TimeToDateTime(t, &d, true); return str("%02d:%02d", d.hour, d.minute); }
void ask(bool hand = false) {
  if (looking) return; looking = true; answered = false; byHand = hand; lookT = page::now; sinceAsk = 0; stale = true; if (hand && !work.on) shelf::again(); // folders may have changed too
  shelf::look(source, [](bool ok) { asked = answered = true; online = ok; lookedAt = clockNow(); stale = true; if (!ok || !options.automatic || !news() || work.on) return; if (string v = shelf::setup().v; !v.empty()) { if (v == options.tried) return; options.tried = v; store(); } update(); });
}
void askNow() { if (looking || work.on) return; wrong.clear(); ask(true); }

// ----- a button that has to be pressed twice -----
void twice(Node& b, const string& words, std::function<void()> go) { if (sureOf == &b) { if (page::now - sureT < 0.25) return; sureOf = nullptr; go(); stale = true; return; } if (sureOf) { sureOf->cls("sure", false).say(sureWas); } sureOf = &b; sureT = page::now; sureWas = b.words(); b.cls("sure").say(words); }

// ----- what the pages say -----
void click(const string& id, std::function<void()> f) { need(id).on(std::move(f)); }
Made pill(const string& name, const string& cls, std::function<void(Node&)> f, bool on = true) { Made b = el("button", "pill " + cls, name); if (!on) b->set("disabled"); Node* n = b.get(); b->on([n, f, on] { if (on) f(*n); }); return b; }
void big(const string& name, const string& small, const char* icon, bool on, double full = -1) {
  static string last; if (last != icon) { last = icon; need("go-ic").html(string("<svg class=\"ico\" viewBox=\"0 0 24 24\">") + icon + "</svg>"); } need("go-t").say(name); need("go-s").say(small); if (on) need("b-go").drop("disabled"); else need("b-go").set("disabled");
  need("go-fill").hide(full < 0).look("width", str("%.1f%%", clamp(full, 0, 1) * 100));
}
std::function<void()> goes, under;
void sayUnder(const string& words, const string& button = "", std::function<void()> f = nullptr, bool bad = false) { need("under").hide(words.empty() && button.empty()).cls("bad", bad); need("under-t").say(words); need("b-under").hide(button.empty()).say(button); under = std::move(f); }

string sayShare() { double k = work.watch.share; return k < 1 ? str("%s %d%%", work.verb.c_str(), int(k * 100)) : "Unpacking"; }
string sayMegabytes() { double all = work.bytes / 1e6; return str("Version %s · %.1f of %.1f MB", work.v.c_str(), work.watch.share * all, all); }

void frontPage() {
  auto *n = shelf::newest(), *b = shelf::best(); auto s = shelf::setup(); string next = !s.v.empty() ? s.v : n && !n->here ? n->v : ""; double bytes = (n && !n->here ? n->bytes : 0) + (!s.v.empty() ? s.bytes + shelf::launcherBytes() : 0); if (!next.empty() && b && shelf::newer(b->v, next)) next.clear();
  if (work.on && !work.v.empty()) { double k = work.watch.share; big(sayShare(), sayMegabytes(), DOWN, true, k); goes = nullptr; sayUnder("", "Stop", [] { work.watch.stop = true; }); if (k >= 1) sayUnder("Almost there."); }
  else if (game) { big("Playing", "Version " + gameV + " is open", GATE, false); goes = nullptr; sayUnder(readySetup.empty() ? "" : "The update starts when you close the game."); }
  else if (!next.empty()) { big(b ? "Update" : "Install", next + (b ? " is out · " : ", the latest · ") + size(bytes), DOWN, true); goes = update; if (b) sayUnder("You have " + b->v + ".", "Play " + b->v, [v = b->v] { play(v); }); else if (MAC) sayUnder("It goes into " + (shelf::home() == files::saveFolder() ? "your Library folder" : brief(shelf::home())) + ".", "Change", [] { SDL_ShowOpenFolderDialog(picked, nullptr, app::window, nullptr, false); }); else sayUnder(""); }
  else if (b) { big("Play", b->v + (online && n == b ? ", the latest" : ""), GATE, true); goes = [v = b->v] { play(v); }; sayUnder(""); }
  else { big(asked ? "Try again" : "One moment", asked ? "The game has to be downloaded, and there is no internet" : "Looking for the game on GitHub", DOWN, asked); goes = [] { asked = false; askNow(); }; sayUnder(""); }
  if (!wrong.empty() && !work.on) sayUnder(wrong, b && !next.empty() ? "Play " + b->v : "", b ? std::function<void()>([v = b->v] { play(v); }) : nullptr, true);

  // the player's own lines, from the save
  bool can = b && knows(b->v); Json save = can ? copies::read(b->v) : Json(); string day = daily::today(); const Json& first = std::as_const(save)["daily"][day]["first"]; bool played = first.isObject();
  need("r-daily").hide(!can || history); need("daily-t").html(safe(daily::brief(day)) + (played ? str(", wave <em>%d</em>, <em>%s</em>", first["w"].whole(), fmtInt(first["s"].num()).c_str()) : ", <em>not played yet</em>")); need("b-daily").say(played ? "Practise" : "Play it");
  double score = std::as_const(save)["life"]["bestScore"].num(); int wave = std::as_const(save)["life"]["bestWave"].whole(); need("r-best").hide(score <= 0 || history); need("best-t").html("<em>" + fmtInt(score) + "</em>" + (wave ? str(", wave <em>%d</em>", wave) : ""));
  auto* fresh = n ? n : b; need("r-news").hide(!fresh || history); if (fresh) { need("news-l").say("New in " + fresh->v + ":"); need("news-t").say(fresh->name); } if (game) need("b-daily").set("disabled"); else need("b-daily").drop("disabled");
  need("abstract").hide(history); need("b-history").html(string("<svg class=\"tri\" viewBox=\"0 0 10 10\"><path d=\"") + (history ? "M1 2.5h8L5 8.5z" : "M2 1v8l6-4z") + "\"/></svg>Submission history"); Node& h = need("history"); need("history-box").hide(!history); h.look("max-height", need("under").hidden() ? "204px" : "174px"); h.clear(); if (!history) return;

  for (auto& k : shelf::all()) {
    if ((!k.here && !k.there) || (n && k.v == n->v)) continue; Made r = el("div", "v", "<b>" + safe(k.v) + "</b><span>" + safe(k.name) + "</span>");
    if (k.here) { r->add(pill("Play", "on", [v = k.v](Node&) { play(v); }, !game)); r->add(pill("Remove", "off", [v = k.v](Node& me) { twice(me, "Remove?", [v] { if (string why = shelf::drop(v); !why.empty()) wrong = why; shelf::again(); if (shelf::best()) windows::tellVersion(shelf::best()->v); }); }, !game && !work.on)); }
    else { r->add(pill("Install · " + size(k.bytes), "", [v = k.v](Node&) { bring(v); }, !work.on)); } h.add(std::move(r));
  }
  Made c = el("div", "v web", "<b>Cloud</b><span>v1 to v6, in the browser</span>"); c->add(pill("Open ↗", "web", [](Node&) { SDL_OpenURL(CLOUD); })); h.add(std::move(c));
}
void newsPage() { Node& l = need("news-list"); l.clear(); l.scrollY = 0; for (auto& k : shelf::all()) if (!k.text.empty()) l.add(el("div", "n", "<h3><b>" + safe(k.v) + "</b>" + safe(k.name) + (k.date.empty() ? "" : " <small>" + safe(daily::label(k.date)) + "</small>") + "</h3>" + safe(k.text))); }
void settingsPage() {
  need("s-close").cls("on", options.close); need("s-auto").cls("on", options.automatic); need("s-skip").cls("on", options.skip); auto all = copies::all(); need("copy-t").say(all.empty() ? "No copy yet" : "Last copy: " + copies::when(all[0].when)); need("b-copies").hide(all.empty());
  need("repair-t").say(repairText.empty() ? "Checks the files and fetches the bad ones again" : repairText).cls("bad", repairBad); need("folder-t").say(brief(shelf::home()));
  if (work.on || game) need("b-repair").set("disabled"); else need("b-repair").drop("disabled");
}
void copiesPage() {
  need("copies-t").say(game ? "Close the game first, then you can bring a copy back." : "Bringing one back replaces your progress in " + (shelf::best() ? shelf::best()->v : string("the game")) + ". That is copied first, so you can undo it."); Node& l = need("copies-list"); l.clear();
  for (auto& c : kept) { Made r = el("div", "v copy", "<span>" + safe(copies::when(c.when)) + "<small>" + (c.v.empty() ? "" : "from " + safe(c.v) + " · ") + safe(c.why) + (c.best > 0 ? " · best " + fmtInt(c.best) : "") + "</small></span>"); r->add(pill("Bring back", "", [c](Node& me) { twice(me, "Replace?", [c] { if (!(shelf::best() && copies::bringBack(c, shelf::best()->v))) wrong = "That copy couldn’t be brought back."; turnTo("front"); }); }, !game)); l.add(std::move(r)); }
}
void refresh() {
  stale = false; sureOf = nullptr; page::focus(nullptr); for (const char* p : PAGES) need(p).hide(shown != p); need("b-gear").cls("on", shown == "settings" || shown == "copies"); need("ver").say("Launcher " + VERSION + (looking || !asked ? "" : !online ? " · can’t reach GitHub, so only what is here" : news() ? " · there is something new" : " · nothing newer on GitHub at " + lookedAt));
  Node& look = need("b-look"); look.cls("busy", looking); need("look-t").say(looking ? "Checking ..." : "Check for updates"); if (looking || work.on) look.set("disabled"); else look.drop("disabled");
  if (shown == "front") frontPage(); else if (shown == "news") newsPage(); else if (shown == "settings") settingsPage(); else copiesPage();
}
}

string home() { string t; return files::read(homeNote(), t) && !trim(t).empty() ? trim(t) : files::saveFolder(); }
bool playing() { return game; } bool skips() { return options.skip; }
bool news() { auto* n = shelf::newest(); auto* b = shelf::best(); return !shelf::setup().v.empty() || (n && !n->here && (!b || shelf::newer(n->v, b->v))); }
bool playNow() { auto* b = shelf::best(); if (!b) return false; play(b->v); return game != nullptr; }
void start(const string& from) {
  source = from; load(); saves::start(shelf::best() ? shelf::best()->v : ""); page::back = [] { if (shown == "front") { if (!history) return false; history = false; } turnTo(shown == "copies" ? "settings" : "front"); return true; };
  click("b-min", [] { app::minimise(); }); click("b-close", [] { leaving = true; }); click("b-go", [] { if (goes) goes(); }); click("b-under", [] { if (under) under(); });
  click("b-daily", [] { if (auto* b = shelf::best()) play(b->v, {"--daily"}); }); click("b-news", [] { turnTo("news"); }); click("b-history", [] { history = !history; stale = true; });
  click("b-look", askNow); need("win").key = [](const string& k) { if (k != "F5") return false; askNow(); return true; };
  click("b-source", [] { SDL_OpenURL(SOURCE); }); click("b-gear", [] { repairText.clear(); repairBad = false; turnTo(shown == "settings" || shown == "copies" ? "front" : "settings"); }); for (Node* b : page::root.all(".back")) b->on([] { page::back(); });
  for (auto [id, set] : {std::pair<const char*, bool*>{"s-close", &options.close}, {"s-auto", &options.automatic}, {"s-skip", &options.skip}}) click(id, [set] { *set = !*set; store(); stale = true; });
  click("b-copy", [] { need("copy-t").say((shelf::best() && copies::make(shelf::best()->v, "You asked for it")) ? "Copied just now" : "There is no progress to copy yet"); need("b-copies").hide(copies::all().empty()); }); click("b-copies", [] { turnTo("copies"); }); click("b-repair", repair); click("b-folder", openHome);
  ask();
}
void tick(double dt) {
  tasks::settle(); if (game) { int code = 0; if (SDL_WaitProcess(game, false, &code)) { logLine("%s ended with %d", gameV.c_str(), code); SDL_DestroyProcess(game); game = nullptr; wantsAway = false; stale = true; finishSetup(); } }
  static int percent = -1; if (work.on && shown == "front") { int p = int(work.watch.share * 1000); if (p != percent && !history) { percent = p; stale = true; } else if (p != percent) { percent = p; double k = work.watch.share; need("go-t").say(sayShare()); need("go-s").say(sayMegabytes()); need("go-fill").look("width", str("%.1f%%", k * 100)); } } // with the list open, only the button changes, so that a second press isn't lost
  if (looking && answered && page::now - lookT > 0.7) { looking = false; stale = true; if (byHand && news() && shown != "front") turnTo("front"); } // long enough to be seen turning
  if (sureOf && page::now - sureT > 4) { sureOf->cls("sure", false).say(sureWas); sureOf = nullptr; } if ((sinceAsk += dt) > (online ? 6 * 3600 : 120) && !work.on) ask(); // a launcher that stays open looks again
  if (stale) refresh();
}
}

// The bench: sliders, switches and lists for trying things out by hand. It borrows its rows from the laboratory's look; what
// they are called comes with the look they are made for.
#include "game/boss.h"
#include "game/hud/hud.h"
#include "game/laws.h"
#include "game/waves.h"
#include "game/weather.h"
#include "meta/cabinet.h"
#include "meta/mods.h"
#include "meta/notes.h"
#include "meta/progress.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "screens/screens.h"
#include "sound/sound.h"
#include "space/bullets.h"

namespace screens::bench {
static Json T; static Node *box = nullptr, *sec = nullptr; static struct { double t = -1; Node* n = nullptr; } sign; // T: the words
static const string& w(const char* k, int i = -1) { const Json& j = std::as_const(T)[k]; return i < 0 ? j.text() : j[size_t(i)].text(); }
static string kept() { return files::saveFolder() + "/save-before-tests.json"; }
static bool unkept() { string t; return files::read(kept(), t) && t.size() > 2; }
static void build();

// ----- the rows -----
static void head(const string& t) { box->add(el("div", "lab-h", safe(t))); Made c = el("div", "chips"); sec = c.get(); box->add(std::move(c)); }
static void chip(const string& t, std::function<void()> does, std::function<bool()> on = nullptr) {
  Made b = el("button", on ? "chip" : "chip sel", safe(t)); Node* n = b.get(); auto sync = [n, on] { if (on) n->set("aria-pressed", on() ? "true" : "false"); }; sync(); b->on([=] { does(); sync(); page::focus(nullptr); }); sec->add(std::move(b));
}
static void flip(const string& t, bool& v) { bool* p = &v; chip(t, [p] { *p = !*p; settings_file::save(); }, [p] { return *p; }); }
static void slider(const string& t, double lo, double hi, double step, double now, const char* form, std::function<void(double)> set, const string& go = "") {
  Made r = el("label", "bench-row"), i = el("input"), o = el("b", "", str(form, now)); Node *in = i.get(), *out = o.get(); i->set("type", "range").set("aria-label", t); in->least = lo; in->most = hi; in->step = step; in->value = now; bool wait = !go.empty();
  in->input = [=] { out->say(str(form, in->value)); if (!wait) set(in->value); }; if (!t.empty()) r->add(el("span", "", safe(t))); r->add(std::move(i)); r->add(std::move(o)); if (wait) { Made b = el("button", "icon-btn", safe(go)); b->on([=] { set(in->value); page::focus(nullptr); }); r->add(std::move(b)); } sec->add(std::move(r));
}
static void list(const string& t, vector<menu::Option> all, string now, const string& go, std::function<void(const string&)> does) {
  if (all.empty()) return; if (now.empty()) now = all[0].value; auto v = std::make_shared<string>(now); Made r = el("div", "bench-row"), b = el("button", "icon-btn", safe(go)); r->add(el("span", "", safe(t))); r->add(menu::make(t, std::move(all), now, [v](const string& x) { *v = x; })); b->on([=] { does(*v); page::focus(nullptr); }); r->add(std::move(b)); sec->add(std::move(r));
}
static void done() { save::write(); toast(w("done")); if (!game.running) title::refresh(); }

// ----- what they do -----
static void crowd(int splits) {
  Player& P = player; if (P.dead) return; P.boost = 0; P.boostQ = 0; P.boostQ = std::max(0, splits - P.maxSplits()); P.boost = P.boostQ ? 1e9 : 0; if (splits < P.splits) P.collapseTo({0}); while (P.splits < splits) { P.splitCd = 0; P.coh = cfg.coh.max; if (!P.split()) break; }
}
static void jump(int n, Variant v) {
  if (game.mode != Mode::Arcade || game.variant != v) { play({Mode::Arcade, n, {.difficulty = game.difficulty, .variant = v}}); return; }
  game.removeBoss(); for (Enemy* e : game.enemies.list()) e->dead = true; game.spawns.clear(); bullets.clear(); resume(); director.start(n);
}
static void everyNote() { double now = save::nowMs(); for (auto& id : notes::subjects()) { Json& r = save::d["obs"][id]; const Json& D = notes::subject(id); auto put = [&](Json& x, double v) { if (!x.yes()) x = v; }; put(r["s"], now); if (r["at"].text().empty()) r["at"] = "the bench"; const Json& all = D["obs"]; for (auto& k : all.keys()) put(r["o"][k], now); put(r["h"], now); put(r["c"], now); r["n"] = most(r["n"].num(), D["need"].num()); } }
static void keep() { if (unkept()) return; Json k = Json::object(); for (const char* part : {"unlock", "reached", "tracks", "cos", "obs", "upg"}) k[part] = save::d[part]; files::write(kept(), k.write()); }
static void giveAll() {
  keep(); Json& S = save::d; for (const char* k : {"endless", "rush", "nobel", "programme"}) S["unlock"][k] = true; for (auto& D : config::difficulties) S["reached"][D.id] = int(config::chapters.size()); for (auto& C : config::chapters) S["tracks"][C.boss] = true;
  for (int k = 0; k < cabinet::SHELVES; k++) for (auto& i : cabinet::shelf(cabinet::Shelf(k))) S["cos"]["own"][string(cabinet::KEY[k]) + ":" + i.id] = true; for (auto& g : run::grants()) S["upg"][g.id] = int(g.cost.size()); everyNote(); done(); build();
}
static void giveBack() { string t; if (!files::read(kept(), t)) return; const Json k = Json::parse(t); for (auto& part : k.keys()) save::d[part] = k[part]; files::write(kept(), ""); cabinet::apply(); save::write(); toast(w("undone")); if (!game.running) title::refresh(); build(); }

static void build() {
  if (!box) { Made b = el("aside", "bench"); box = b.get(); page::root.add(std::move(b)); } double was = box->scrollY; box->clear(); auto& G = game; auto& V = game.trim; bool live = G.mode != Mode::Attract; auto again = [] { run::compute(); };
  Made top = el("div", "lab-top"), x = el("button", "icon-btn", safe(w("close"))); x->on([] { show(false); }); top->add(el("h3", "", safe(w("panel")))); top->add(std::move(x)); box->add(std::move(top)); box->add(el("p", "", safe(w("note")))); if (!live) box->add(el("p", "", safe(w("off_run"))));
  if (live) {
    head(w("sec", 0)); flip(w("god"), G.unhurt); flip(w("coh"), V.cool); slider(w("lives"), 0, 99, 1, G.lives, "%.0f", [](double v) { game.lives = int(v); });
    { vector<menu::Option> o; for (int q = 0; q <= 8; q++) o.push_back({std::to_string(q), std::to_string(1 << q)}); list(w("cats"), o, std::to_string(player.splits), w("set"), [](const string& v) { crowd(atoi(v.c_str())); }); }
    static constexpr std::pair<const char*, Pickup::What> KITS[] = {{"H", Pickup::Boost}, {"T", Pickup::Cool}, {"F", Pickup::Fridge}, {"E", Pickup::Eraser}, {"S", Pickup::Echo}, {"C", Pickup::Life}}; for (auto [name, what] : KITS) { Pickup::What k = what; chip(name, [k] { game.pickups.push_back({k, player.x, player.y}); }); }
    { vector<menu::Option> o; for (auto& d : run::discoveries()) o.push_back({d.id, d.name}); list(w("disc"), o, "", w("give"), [](const string& id) { run::take(id); toast(run::discovery(id)->name); }); }
    { vector<menu::Option> o; for (auto& s : run::schools()) o.push_back({s.id, s.name}); list(w("school"), o, run::school, w("set"), [](const string& id) { run::on = true; run::choose(id); }); }
    slider(w("speed"), 0.5, 3, 0.05, V.move, "%.2f", [again](double v) { game.trim.move = v; again(); }); slider(w("fire"), 0.5, 5, 0.1, V.fire, "%.2f", [again](double v) { game.trim.fire = v; again(); }); slider(w("dmg"), 0.5, 10, 0.1, V.dmg, "%.2f", [again](double v) { game.trim.dmg = v; again(); });
    head(w("sec", 1)); static string mode; mode = game.variant == Variant::Endless ? "endless" : game.variant == Variant::Rush ? "rush" : "campaign"; { Made r = el("div", "bench-row"); r->add(el("span", "", safe(w("jump")))); r->add(menu::make(w("jump"), {{"campaign", w("mode", 0)}, {"endless", w("mode", 1)}, {"rush", w("mode", 2)}}, mode, [](const string& v) { mode = v; })); sec->add(std::move(r)); }
    slider("", 1, 120, 1, clamp(G.wave, 1, 120), "%.0f", [](double v) { jump(int(v), variantOf(mode)); show(false); }, w("go"));
    { vector<menu::Option> o; for (auto& id : enemies::ids()) if (id != "quark" && id != "virtual") o.push_back({id, enemies::kind(id)->name}); o.push_back({"@triad", "Quark triad"}); for (auto& id : bosses::ids()) o.push_back({"boss:" + id, bosses::nameOf(id)}); list(w("spawn"), o, "", w("go"), [](const string& v) { if (startsWith(v, "boss:")) { game.removeBoss(); game.spawnBoss(v.substr(5)); director.phase = Director::BossFight; } else game.queue(v, player.x + std::cos(player.aim) * 320, player.y + std::sin(player.aim) * 320); }); }
    { vector<menu::Option> o; for (auto& D : config::difficulties) o.push_back({D.id, D.name}); list(w("diff"), o, G.difficulty, w("set"), [](const string& id) { game.difficulty = id; game.D = config::difficulty(id); game.setLevel(game.level); }); }
    chip(w("kill"), [] { for (Enemy* e : game.enemies.list()) if (!e->dead) { if (e->boss) e->hp = 0; game.kill(*e, "shot"); } }); chip(w("clear"), [] { bullets.clear(); });
    head(w("laws")); for (auto& id : laws::ids()) chip(laws::find(id)->name, [id] { laws::toggle(id); }, [id] { return std::find(laws::active.begin(), laws::active.end(), laws::find(id)) != laws::active.end(); }); head(w("events")); for (auto& id : weather::ids()) chip(weather::nameOf(id), [id] { weather::start(id); });
    head(w("sec", 2)); slider(w("time"), 0.1, 4, 0.05, G.speedup, "%.2f", [](double v) { game.speedup = v; }); chip(w("freeze"), [] { game.speedup = game.speedup == 0 ? 1 : 0; }, [] { return game.speedup == 0; }); chip(w("step"), [] { if (game.playing()) game.step(1 / 60.0, {}); });
  }
  head(w("sec", 3)); chip(w("unlock"), giveAll); chip(w("notes"), [] { keep(); everyNote(); done(); build(); }); if (unkept()) chip(w("undo"), giveBack); chip(w("cites"), [] { save::d["cites"] = save::d["cites"].num() + 1000; done(); }); chip(w("medals"), [] { save::d["medals"] = save::d["medals"].num() + 10; done(); });
  for (auto [what, part] : {std::pair{"resetRec", "rec"}, {"resetAch", "ach"}}) { vector<menu::Option> o; for (auto& k : std::as_const(save::d)[part].keys()) { const papers::Paper* p = papers::find(k); o.push_back({k, string(part) == "ach" && p ? p->name : k}); } string from = part; list(w(what), o, "", w("reset"), [from](const string& k) { save::d[from].remove(k); done(); build(); }); }
  head(w("sec", 4)); flip(w("hit"), V.rims); flip(w("fps"), settings.fps); flip(w("boss"), V.inside); slider(w("zoom"), 0.35, 1.2, 0.05, V.zoom, "%.2f", [](double v) { game.trim.zoom = v; cam.free = v < 0.99; });
  flip(w("grid"), settings.gridWarp); flip(w("flash"), settings.flashes); flip(w("rot"), settings.camRotate); flip(w("pix"), settings.pixelate); flip(w("shake"), settings.shake); chip(w("glow"), [] { settings.fx = settings.fx > 0 ? 0 : 1; settings_file::save(); }, [] { return settings.fx > 0; });
  page::layoutNow(); box->scrollY = was;
}
void show(bool on) { if (on && !game.cheats) return; if (box) box->hide(!on); if (on) { build(); box->hide(false); } }
bool shown() { return box && !box->hidden(); }

// ----- where it can be reached from, and what it leaves on the other pages -----
void refresh() {
  if (T.isNull()) return; auto door = [](const char* id, const char* after, const char* cls, const string& text) { Node* n = page::id(id); if (!game.cheats) { if (n) n->hide(); return; } if (!n) { Node* at = page::id(after); if (!at || !at->parent) return; Made b = el("button", cls, safe(text)); b->id = id; b->on([] { show(true); }); n = b.get(); Node* p = at->parent; b->parent = p; for (size_t i = 0; i < p->kids.size(); i++) if (p->kids[i].get() == at) { p->kids.insert(p->kids.begin() + long(i) + 1, std::move(b)); break; } page::touch(); } n->hide(false); };
  door("b-bench", "b-refs", "pp-link", w("btn")); door("p-bench", "p-settings", "btn", w("btn"));
}
void remark(Node& pane) { if (game.cheats && !T.isNull()) pane.add(el("p", "odd-note", safe(w("note")))); }
static void turn(const string& words) {
  T = Json::parse(words); bool on = game.cheats = !game.cheats; sfx("master"); if (!on) { game.unhurt = false; game.trim = {}; game.speedup = 1; cam.free = false; show(false); toast(w("off")); } else {
    if (!sign.n) { Made s = el("div", "bench-flash"); s->add(el("b", "", safe(w("title")))); s->add(el("span", "", safe(w("sub")))); sign.n = s.get(); page::root.add(std::move(s)); } sign.n->hide(false); sign.t = 0; }
  run::compute(); refresh();
}
void tick(double dt) {
  if (sign.t >= 0) { sign.t += dt; sign.n->cls("on", sign.t > 0.02 && sign.t < 2.6); if (sign.t > 3.2) { sign.t = -1; sign.n->hide(); } }
  if (!game.cheats || T.isNull()) return; if (game.trim.cool) player.coh = cfg.coh.max;
}
static void rims(GpuCanvas& c) {
  if (!game.trim.rims) return; c.lineWidth = 1; c.strokeStyle = ink(Rgb{255, 255, 0}, 0.7); for (Enemy* e : game.enemies.list()) if (!e->dead) c.ring(cam.nearX(e->x), cam.nearY(e->y), e->r); c.strokeStyle = ink(Rgb{255, 80, 80}, 0.8); for (auto& b : bullets) c.ring(cam.nearX(b.x), cam.nearY(b.y), b.r * 0.78);
  c.strokeStyle = ink(Rgb{0, 255, 0}, 1); for (auto& k : player.cats) c.ring(cam.nearX(k.x), cam.nearY(k.y), cfg.player.hitR * mods.hitR * (game.mode == Mode::Arcade ? game.D.hitR : 1));
}
static void inside(Canvas& c, const hud::Frame& f) {
  if (!game.cheats || T.isNull() || game.mode == Mode::Attract) return; bool lab = game.mode == Mode::Lab; double x = lab ? f.l : f.r, y = f.t + (lab ? 84 : 64); Align a = lab ? Align::Left : Align::Right; hud::text(c, w("tag"), x, y, hud::label(10, true), hud::tint::red, a, 2);
  if (Enemy* b = game.boss; b && !b->dead && game.trim.inside) { const char* open = b->boss->window(); hud::text(c, str("%s · t %.1f · %s · hp %.0f/%.0f", b->boss->moveName.empty() ? "—" : b->boss->moveName.c_str(), b->boss->nameT, open ? open : "armoured", std::ceil(b->hp), b->maxHp), x, y + 16, hud::label(10), open ? hud::tint::green : hud::tint::chalk, a); }
}
void start() {
  events::on<Varnished>([](const Varnished& v) { turn(v.with); }); hud::extras.push_back(inside); overArena.push_back(rims);
  if (Node* h = page::root.find(".preprint h1")) h->on([] { static double last = -9; static int n = 0; n = page::now - last < 0.9 ? n + 1 : 1; last = page::now; if (n >= 7) { n = 0; input::recent.clear(); input::strokes = 8; sfx("tick"); } });
}
}

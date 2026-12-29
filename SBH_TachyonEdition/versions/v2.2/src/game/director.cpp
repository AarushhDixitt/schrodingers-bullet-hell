// The director plays a wave out: the card, the flocks one after another, the elites, the boss, and what comes after.
#include "game/boss.h"
#include "game/game.h"
#include "game/laws.h"
#include "game/programme.h"
#include "game/waves.h"
#include "game/weather.h"
#include "look/theme.h"
#include "meta/mods.h"
#include "sound/sound.h"

Director director;
static int elitesFor(const WaveDef& d) { // the campaign has one in the second wave of every chapter from II, sometimes more. Endless: one from wave 3, two from 15, three from 30
  int n = d.n; if (!d.boss.empty() || !hardEnough()) return 0; if (game.variant == Variant::Programme) return d.elites; if (game.variant != Variant::Campaign) return n < 3 ? 0 : 1 + (n >= 15) + (n >= 30);
  Rng r = seeded::fresh("elites:" + std::to_string(n)); int k = n >= 6 && n % 4 == 2 ? 1 : n >= 7 && r.chance(0.25) ? 1 : 0; if (n >= 22 && r.chance(0.3)) k++; return k;
}
static string method(int chapter) { // "Three waves (this; that; and that), then the boss."
  string s; for (int n = (chapter - 1) * config::CHAPTER_LEN; n < chapter * config::CHAPTER_LEN; n++) { auto& w = config::campaign[size_t(n)]; if (!w.boss.empty()) return "Three waves (" + s + "), then " + bosses::nameOf(w.boss) + "."; string l; for (auto& id : w.laws) l += (l.empty() ? "" : " with ") + laws::find(id)->name; s += (s.empty() ? "" : "; ") + (l.empty() ? "nothing suspended" : l); } return s;
}
static string tagOf(const WaveDef& d) { // the small line at the top of the card
  int n = d.n, all = int(config::chapters.size()); switch (game.variant) {
    case Variant::Endless: return (game.daily.empty() ? string("ENDLESS") : "DAILY · " + game.daily) + str(" · WAVE %d", n) + (d.laws.size() > 1 ? str(" · %d LAWS SUSPENDED", int(d.laws.size())) : "");
    case Variant::Rush: return str("BOSS RUSH · %d OF %d", (n - 1) % all + 1, all) + (d.cycle ? str(" · CYCLE %d", d.cycle + 1) : ""); case Variant::Programme: return programme::tag(d); default: return str("WAVE %d · EXPERIMENT %s", n, roman(d.chapter));
  }
}
void Director::start(int n, const WaveDef* saved) {
  def = saved ? *saved : waves::make(n); has = true; auto& d = def; Variant V = game.variant; bool boss = !d.boss.empty(); events::send(WaveAhead{d}); game.wave = n; game.setLevel(d.level); phase = boss ? BossIntro : Intro; t = 0; howT = 0;
  double b = boss ? 0 : V == Variant::Endless ? 34 + n * 3.2 : V == Variant::Programme ? (20 + d.level * 3.3) * d.budgetMul : n == 1 ? 14 : 16 + n * 4; if (std::find(d.laws.begin(), d.laws.end(), "vacuum") != d.laws.end()) b *= 0.7;
  budget = std::round(b); spawnT = 0.4; groups = 0; t0 = game.stats.time; d.elites = elitesFor(d); if (run::is("qb") && player.rerolls < mods.rerolls) player.rerolls++; laws::set(d.laws);
  if (V == Variant::Endless) theme::endless(n); else theme::chapter(d.chapter - 1); if (V == Variant::Programme) { programme::fightStarts(); if (d.weather) weather::next = 1.5; } sound::key(V == Variant::Endless ? n : d.chapter - 1); // the room changes colour with each chapter
  how = boss ? bosses::briefOf(d.boss) : ""; if (!boss) for (auto& id : d.laws) { Law* l = laws::find(id); string s = l->brief; if (!s.empty() && s.back() == '.') s.pop_back(); if (!s.empty()) s[0] = char(std::tolower(s[0])); how += (how.empty() ? "" : " · ") + l->name + ": " + s; } howFull = waves::explain(d);
  Announcement a; a.card = true; a.n = n; a.title = d.name; a.boss = boss; a.equation = d.laws.empty() ? (boss ? "" : "ℒ = −¼F² + iψ̄D̸ψ + |Dφ|² − V(φ)") : waves::lines(d, &Law::equation, "    "); a.sub = boss ? bosses::briefOf(d.boss) : d.laws.empty() ? "Nothing is broken yet." : waves::lines(d, &Law::brief, " "); a.tag = tagOf(d); a.length = boss ? 3 : 2;
  if (V == Variant::Campaign && game.mode == Mode::Arcade && game.cardChapter != d.chapter) { // a new experiment: its aim and method, and a note of where it started for the paper at its end
    auto& S = game.stats; auto& C = config::chapters[size_t(d.chapter - 1)]; game.cardChapter = d.chapter; game.experiment = {true, d.chapter, S.time, S.log10p, S.survived, S.measurements, S.catsLost}; a.experiment = true; a.length = C.saying.empty() ? 6.5 : 8; a.aim = C.aim; a.method = method(d.chapter); a.saying = C.saying; a.author = C.author; a.tag = str("EXPERIMENT %s · ", roman(d.chapter)) + upper(C.title) + str(" · WAVE %d", n);
  }
  announce::card(a); sound::music(boss ? "boss" : "wave", n); sound::say(boss ? d.name + "." : str("Wave %d. ", n) + d.name + ".", boss); if (boss) lastBoss = d.boss; game.waveSplits = 0; game.waveMeas = game.stats.measurements; events::send(WaveStarted{d});
  if (boss && game.mode == Mode::Arcade) game.later(0.3, [] { game.once("hint-expect", "Bosses aim at the average of your cats. Spread out."); });
}
void Director::update(double dt) {
  if (!has) return; t += dt;
  switch (phase) {
    case Intro: if (t > 2.4) { phase = Fight; t = 0; } break;
    case BossIntro: if (t > 2.6 && !game.boss) game.spawnBoss(def.boss, def.cycle, def.hpMul); if (t > 3.4) { phase = BossFight; t = 0; } break;
    case Fight: {
      spawnT -= dt; int alive = int(game.spawns.size()); for (Enemy* e : game.enemies.list()) alive += !e->dead && e->kind->id != "virtual"; double L = game.level, room = least(64, 22 + L * 1.2);
      if (budget > 0 && spawnT <= 0 && alive < room) { sendGroup(); spawnT = most(game.variant == Variant::Endless ? 0.75 : 1, 3 - L * 0.1) * rnd(0.8, 1.2) * (groups <= 2 ? 0.6 : 1); }
      if (!def.last.empty() && budget <= 0 && alive <= 3) { // the first wave ends with something one cat can't hurt, so nobody gets past it without a split
        waves::spawnGroup(def.last); def.last.clear(); how = "One cat can’t hurt a logical qubit. Split."; howT = 0; banner("LOGICAL QUBIT", "It repairs whatever one cat does. Split: two are too many for it.", 3); break;
      }
      if (def.elites > 0 && groups >= 2 && alive < room) { def.elites--; sendElite(); } if (budget <= 0 && alive == 0 && game.spawns.empty() && !laws::boxesLeft() && t > 3) clear(); break;
    }
    case BossFight: if (!game.boss) { phase = BossDead; t = 0; events::send(WaveLasted{def.n, game.stats.time - t0}); } break; // Game lets go of the boss once it is dead
    case BossDead: if (t > 2.6) afterBoss(); break;
    case Ending: if (t > 4.2) game.victory(); break;
    case Clear: if (game.variant == Variant::Programme) { if (t > 2.2) { phase = Map; programme::roomCleared(); } } else if (t > 2.6) start(def.n + 1); break;
    default: break;
  }
}
void Director::sendGroup() { budget -= waves::sendAny().cost; groups++; }
void Director::sendElite() { // one this level allows, with a warning. Sometimes it brings help
  Rng& r = seeded::g("elite:" + std::to_string(game.wave)); vector<string> can; for (auto& id : enemies::elites()) if (enemies::kind(id)->minLevel <= game.level) can.push_back(id); string id = can.empty() ? "professor" : r.pick(can); Vec p = game.farPoint(420, 160);
  game.queue(id, p.x, p.y, 0.6); if (r.chance(0.35)) game.queue("assistant", p.x + rnd(-60, 60), p.y + rnd(40, 80), 0.9); banner("ELITE · " + upper(enemies::kind(id)->name), "It drops a power-up when it falls.", 1.8); sfx("bossPhase");
}
void Director::afterBoss() {
  int all = int(config::chapters.size()); Variant V = game.variant; if (V == Variant::Campaign && def.boss == config::chapters.back().boss) { phase = Ending; t = 0; game.beginEnding(); return; } if (V == Variant::Rush && def.n % all == 0) feat("rush"); clear();
  if (V == Variant::Programme) { phase = Map; programme::bossBeaten(); return; } if (game.mode != Mode::Arcade || !run::on || events::listeners<Ask>().empty()) return; // nobody there to ask
  phase = Choice; auto pick = [] { game.ask({Ask::Discovery, "Paper accepted", "Choose one discovery. It lasts for the rest of this run.", [] { director.chosen(); }, true}); }; if (run::school.empty()) game.ask({Ask::School, "", "", pick, true}); else pick();
}
void Director::clear() {
  bool boss = !def.boss.empty(); if (!boss) events::send(WaveLasted{def.n, game.stats.time - t0}); phase = Clear; t = 0; double bonus = 1000.0 * std::min(def.n, 40) * (boss ? 3 : 1); auto& S = game.stats; double won = game.addScore(bonus, player.x, player.y - 60, "wave clear", true);
  if (game.mode == Mode::Arcade) for (auto& id : def.laws) { counted("law:" + id); S.lawWaves[id]++; } S.wavesCleared++; string more; events::send(WaveSummary{more}); banner(str("WAVE %d CLEAR", def.n), "+" + fmtInt(won) + more, 1.6, 1);
  laws::clear(); if (game.boss && game.boss->dead) game.boss = nullptr; sfx("clear"); S.cleanWaves = S.measurements == game.waveMeas ? S.cleanWaves + 1 : 0; events::send(WaveCleared{def});
}

// What the game asks of the sound, turned into work for the mixer: which song plays when, how loud, and what the announcer says.
#include "sound/sound.h"
#include "core/files.h"
#include "core/text.h"
#include "game/boss.h"
#include "game/game.h"
#include "game/waves.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "sound/orchestra.h"
#include "sound/player.h"

namespace sound {
static string playing, lastKind; static int chapterNow = 0; static bool working = false; static std::unordered_map<string, std::shared_ptr<Score>> read;
void hush(); static vector<SongInfo> list; void forgetList() { list.clear(); }

bool start() { orchestra::load(); update(0); working = mixer::start(); if (!working) mixer::prepare(); loadEffects(); return working; }
void stop() { mixer::stop(); hush(); }

const vector<SongInfo>& songs() {
  if (list.empty()) { const Json j = files::json("sound/songs.json"); for (auto& id : j.keys()) { SongInfo s; s.id = id; s.name = j[id][0].text(); s.about = j[id][1].text(); s.group = startsWith(id, "ch") ? "Chapters" : startsWith(id, "boss:") ? "Bosses" : id == "over" ? "After a run" : ""; list.push_back(s); } for (auto& f : ownSongs()) { SongInfo s; s.id = "file:" + f; s.name = f.substr(0, f.rfind('.')); s.about = "Your own file, again and again."; s.group = "Your own"; list.push_back(s); } }
  int reached = 1; for (auto& k : save::d["reached"].keys()) reached = std::max(reached, save::d["reached"][k].whole()); const Json& T = std::as_const(save::d)["tracks"]; // a song opens with its chapter, a boss's song when the boss is beaten
  for (auto& s : list) if (startsWith(s.id, "ch")) { int n = atoi(s.id.c_str() + 2); s.of = str("Chapter %s", roman(n)); s.locked = n > reached && !T[s.id].yes(); s.why = str("reach Chapter %s", roman(n)); } else if (startsWith(s.id, "boss:")) { string b = s.id.substr(5); s.of = bosses::nameOf(b); s.locked = !T[b].yes(); int n = 1; for (auto& x : bosses::ids()) { if (x == b) break; n++; } s.why = str("beat the boss of Chapter %s", roman(n)); } else if (!startsWith(s.id, "file:")) s.of = s.id == "over" ? "game over" : "the theme";
  return list;
}
static std::shared_ptr<Score> score(const string& id) { auto& s = read[id]; if (!s && startsWith(id, "file:")) { s = std::make_shared<Score>(); s->id = id; } if (!s) s = scores::read(id); return s; }
void music(const string& what, int wave, bool again) {
  const string kind = what.empty() ? lastKind : what; // "": the same as before, because the player chose another song
  auto open = [](const string& id) { for (auto& s : songs()) if (s.id == id) return !s.locked; return false; }; string id, want = settings.musicPick;
  if (kind == "title") id = open(settings.titleSong) ? settings.titleSong : "menu"; // the title page has its own choice; the rest is for runs
  else if (want == "shuffle") { vector<string> deck; for (auto& s : songs()) if (!s.locked && s.id != "over") deck.push_back(s.id); id = !again && kind == lastKind && std::find(deck.begin(), deck.end(), playing) != deck.end() ? playing : looks().pick(deck); }
  else if (want != "auto" && open(want)) id = want; else if (kind == "tutorial") id = "menu"; else if (kind == "over") id = "over";
  else { auto& d = director.def; int all = int(config::chapters.size()); if (startsWith(kind, "boss") && director.has && !d.boss.empty()) id = "boss:" + d.boss; else id = str("ch%d", std::clamp(game.variant == Variant::Endless ? (wave - 1) % all + 1 : director.has ? d.chapter : 1, 1, all)); } // Endless walks through the songs as the waves go up
  lastKind = kind; if (id == playing && !again) return; auto S = score(id); if (!S) return; playing = id; orchestra::fetch(S->players); auto s = std::make_shared<Song>(); s->score = S; if (startsWith(id, "file:")) s->tape = tapeOf(id.substr(5)); s->boss = startsWith(id, "boss:"); mixer::play(s, s->boss ? 0.12 : 0.6);
}
const string& song() { return playing; }
void key(int chapter) { chapterNow = chapter; }
void tempo(double k) { mood.tempo = float(clamp(k, 0.25, 4)); }
void crush(bool on) { mood.crush = on && game.mode != Mode::Attract; } // the title's demo stays clean
void pan(double x) { mood.pan = float(clamp(x, -1, 1)); }

void update(double) {
  bool live = game.playing() && game.mode != Mode::Attract, held = game.state == State::Paused; int ph = game.boss && !game.boss->dead ? game.boss->boss->phase : 0, level = 0;
  if (game.state == State::Playing) level = director.phase == Director::Intro || director.phase == Director::Clear || game.mode == Mode::Tutorial ? 1 : game.enemies.list().size() > 18 || player.splits >= 3 ? 3 : 2;
  mood.live = live; mood.level = level; mood.bossPhase = ph; mood.cats = player.splits; mood.paused = held;
  mood.musicMix = live ? 0.5f : held ? 0.8f : 1; mood.effectsMix = live ? 1.15f : 1; // in a run the game's sounds come forward and the music steps back
  mood.vol = float(settings.vol); mood.music = float(settings.sound && settings.music ? 0.9 * settings.musicVol : 0); mood.effects = float(settings.sound ? settings.sfxVol : 0); mixer::follow();
  static bool rest = false; static double wait = 0; if (!rest && !playing.empty() && working && (wait += game.real) > 3) { rest = true; vector<int> all; for (int i = 0; i < orchestra::count(); i++) all.push_back(i); orchestra::fetch(all); } // the rest of the orchestra gets ready early, so that no later song has to wait
}
void say(const string& text, int importance) {
  int least = settings.announcer == "off" ? 9 : settings.announcer == "all" ? 0 : 1; if (!settings.voice || !settings.sound || game.mode == Mode::Attract || importance < least) return; static double last = -1e9; double now = game.now; if (importance < 2 && now - last < (settings.announcer == "all" ? 1.2 : 3.5) && now >= last) return; last = now; speak(text);
}
}

// The game itself: one run and everything in it. This is the middle of the program; the parts around it do one thing each.
//   game.cpp     a run from start to end, and one frame: time, input, the order in which everything moves
//   fight.cpp    damage, deaths, explosions, and who touches whom
//   pickups.cpp  power-ups and the score
//   scene.cpp    the camera and the picture
#pragma once
#include "game/announce.h"
#include "game/camera.h"
#include "game/config.h"
#include "game/enemy.h"
#include "game/player.h"
#include "game/say.h"
#include "draw/post.h"
#include "core/rng.h"
#include <map>

enum class Mode : u8 { Attract, Arcade, Lab, Tutorial };        // Attract: the bot plays behind the title page
enum class State : u8 { Boot, Title, Playing, Paused, Choice, Over, Won };
enum class Variant : u8 { Campaign, Endless, Rush, Programme };
const char* name(Variant v); Variant variantOf(std::string_view name); // the names used in saves: "campaign", "endless", "rush", "programme"

struct Spawn { string what; double x, y, t = 0, length = 0.75, delay = 0; Extra extra; Ref<Enemy> by; };   // a marker on the floor: something arrives here
struct Pickup { enum What : u8 { Cool, Boost, Pierce, Fridge, Eraser, Echo, Life } what; double x, y, vx = 0, vy = 0, t = 0, life = 24; };
struct Zap { double x0, y0, x1, y1, t = 0, seed = 0; };                                                   // a short lightning between two places
struct Blast { double x, y, t = 0, r = 80; };                                                             // vacuum decay: it goes off soon
struct Speech { Ref<Enemy> who; double x, y; string text; double t = 0, length = 1.8; };

struct Stats {                                                  // what the report at the end of a run is made of
  int kills = 0, splits = 0, folds = 0, perfect = 0, measurements = 0, survived = 0, observed = 0, decohered = 0, deaths = 0, maxCats = 1, wavesCleared = 0, bossKills = 0, eliteKills = 0, grazes = 0, pickups = 0, startWave = 1, catsLost = 0,
    events = 0, mergers = 0, perks = 0, rerolls = 0, medals = 0, holeKills = 0, dashes = 0, steady = 0, cleanWaves = 0, cleanBosses = 0;
  double log10p = 0, time = 0, bestMult = 1, bossDmg = 0, windowDmg = 0, lastWin = 0, sprintT = 0;
  string lastCause, lastCat; vector<string> bosses, pubs; vector<int> rolls;
  struct Lost { string name, cause; int wave = 0; }; vector<Lost> lost;   // the cats that didn't make it
  struct { double p = 0; string cause; int n = 0, wave = 0; } lucky;       // the least likely survival
  std::map<string, int> causes, killsBy, lawWaves, eventsBy;
  struct WaveTime { int n; double t, cum; bool gold = false, hasDiff = false; double diff = 0; }; vector<WaveTime> waveTimes;
  struct Result { int ch = 0; double time = 0; int survived = 0, measured = 0, lost = 0; double log = 0, win = 0; };
  struct Paper { string boss, text, journal; bool hasResult = false; Result result; }; vector<Paper> papers;
};

struct PostState {                                              // short effects on the whole picture; they fade by themselves
  double glitch = 0, invert = 0, rewind = 0, ca = 0, flash[4] = {1, 1, 1, 0};
  struct Wave { double x, y, r, most, t, life, a; }; vector<Wave> waves;
  void flashOf(double r, double g, double b, double a) { flash[0] = r; flash[1] = g; flash[2] = b; flash[3] = a; }
};

struct RunOptions { string difficulty; Variant variant = Variant::Campaign; string daily; const Json* saved = nullptr; };

// what the pages around the game may want to do something about
struct RunStarted { Mode mode; };
struct RunEnding { const char* how; };                          // "dead", "win", "quit"
struct BossBeaten { Enemy& boss; };
struct WaveAhead { const struct WaveDef& def; };                // nothing of it has begun: the moment to save a run
struct WaveSummary { string& more; };                          // listeners may add a few words to "wave clear"
struct WaveStarted { const struct WaveDef& def; };
struct WaveCleared { const struct WaveDef& def; };
struct WaveLasted { int n; double seconds; };                    // for the split times
struct Survived { double p; };
struct CatDied { string cause; };
struct Ask {                                                    // the game stops here until a page has an answer
  enum What { Pause, Special, School, Discovery, Map, Room, GameOver, Victory } what; string title, text; std::function<void()> then; bool paper = false; // paper: right after a boss, so the page shows what was published about it
};

struct Game {
  State state = State::Boot; Mode mode = Mode::Attract; Variant variant = Variant::Campaign; string difficulty = "graduate", daily;
  double t = 0, now = 0, real = 0;                               // time in the world, time since the start, how long this frame took
  double timeScale = 1, slowT = 0, slowScale = 1, hitStop = 0, countdown = 0, dyingT = 0;
  int wave = 0, lives = 9, runId = 0; double score = 0, mult = 1, nextLife = 1e5, scoreMul = 1; bool running = false;     // running: it counts as a run until it ends
  double level = 1, enemySpeed = 1, fireRate = 1, hpMul = 1, bulletSpeed = 1; // they grow with the level
  Difficulty D;                                                 // the difficulty as it is at this level
  Vec target{W / 2, H / 2};                                      // where the enemies think the cat is: the average of all places

  Slots<Enemy> enemies; vector<Spawn> spawns;
  vector<std::shared_ptr<Triad>> triads; vector<Pickup> pickups; vector<Zap> zaps; vector<Blast> blasts; vector<Speech> speech;
  Enemy* boss = nullptr; int bossHits = 0; struct { double t = 0; int splits = 0; } bossFrom; Ref<Enemy> summonBy;
  struct { string text; double t = 0; } bossSays;
  Stats stats; PostState post;
  struct Experiment { bool on = false; int ch = 0; double t = 0, log = 0; int survived = 0, measured = 0, lost = 0; } experiment; int cardChapter = 0;
  int waveSplits = 0, waveMeas = 0, foldKills = 0, chainDepth = 0; bool inFold = false;
  double dropPity = 0, cohFlash = 0, cardT = 0; Ref<Enemy> aimLock, nearest; View view{0, 0, W, H};
  bool trial = false, unhurt = false; double speedup = 1;        // for tests: the run doesn't count
  struct { double move = 1, fire = 1, dmg = 1, zoom = 1; bool cool = false, rims = false, inside = false; } trim; // and more of them
  struct { std::function<double(int)> wave; double total = 0; } pace;   // the best run so far: when it had finished a wave, and all of it (meta/records.cpp)
  std::unordered_map<string, bool> told;

  // game.cpp
  void init();
  void newRun(Mode m, int startWave = 1, const RunOptions& o = {});
  void setLevel(double L);
  void frame(double dt, const Steering& in, bool bot = false);    // everything that moves. in.split, in.fold, in.dash: pressed just now
  void frozen(double dt);                                        // only what moves while the run holds still
  void step(double dt, const Steering& in);
  void resetWorld(); void later(double seconds, std::function<void()> fn);
  void endRun(const char* how); void gameOver(); void victory(); void beginEnding();
  void slowmo(double seconds, double scale); void ask(Ask a);    // ask: holds the run until a page has the answer
  bool calm() const;                                            // a moment to read something: no fight, or a second or two before the next one
  double calmLeft() const;                                      // and how many seconds of it are left
  bool counts() const;                                          // does this run go on the record?
  bool playing() const { return state == State::Playing; }
  double tele(bool boss = false) const;                          // how much longer warnings last
  void once(const char* key, const string& text);                // a hint, once per start of the program

  // fight.cpp
  Enemy* add(std::string_view kind, double x, double y, const Extra& o = {});
  void queue(const string& what, double x, double y, double delay = 0, const Extra& o = {});
  Enemy* spawnBoss(const string& kind, int cycle = 0, double hp = 1); void removeBoss();
  void damage(Enemy& e, double dmg, double x, double y, bool viaLink = false);
  void kill(Enemy& e, const char* cause, bool silent = false);
  void blastAt(double x, double y, double r, double dmg);       // hurts every enemy in a circle
  void foldBlast(double x, double y, int n, double k = 1, double dmgK = 1, double hits = 1); // k: bigger and harder, dmgK: only harder, hits: what the words say
  void collapseWave(double x, double y);
  void annihilate(double x, double y, double r, double dmg, bool hurtsPlayer = false);
  void beam(double x, double y, double angle, double length, double half, const string& cause);
  bool nearestEnemy(double x, double y, double r, Vec& where, double bossBias = 0); // fills nearest too
  bool autoTarget(double x, double y, Vec& where);
  Vec aimOf(Enemy& e, double x, double y);                       // its nearest part that can be hit
  Vec autoAimOf(Enemy& e, double x, double y);                   // where auto-aim shoots at it
  const char* bossWindow(Enemy& b);                              // the name of its weakness while it is open, or nullptr
  double hitR() const;
  void onDeath(const string& cause, double x, double y);
  void onSurvive(double p);
  void outcome(double p) { if (p > 0 && p < 1) stats.log10p += std::log10(p); }
  Vec farPoint(double from = 300, double margin = 80);
  bool inView(double x, double y, double pad = 0) const;
  bool canFire() const { return (state == State::Playing || state == State::Title) && !player.dead && dyingT <= 0; }
  int clearBullets(double x, double y, double r, bool points = false);
  void say(Enemy& e, const string& text, double seconds = 1.8, bool detach = false);
  void bossLine(const string& text) { bossSays = {text, 0}; }

  // pickups.cpp
  double addScore(double base); double addScore(double base, double x, double y, const string& label = "", bool quiet = false);
  void drop(Enemy& e); Pickup::What rollPower(); void spawnPickup(Pickup::What k, double x, double y); void updatePickups(double dt);

  // scene.cpp
  void moveCamera(double dt); void fadePost(double dt); void render(GpuCanvas& c, Post& p, const gl::Target* to = nullptr); Looks effects();

 private:
  void moveEnemies(double dt); void sendSpawns(double dt); void bossPhase(Enemy& b); void bossDeath(Enemy& b); void summonHurt(Enemy& e, Enemy& b); void eliteDown(Enemy& e); void chainArc(double x, double y, double dmg);
  void tickBlasts(double dt); void collideShots(); void collideCats(); bool resolveCopies(Enemy& e, int k, double x, double y); void collect(Pickup p);
  struct Later { double t; int run; std::function<void()> fn; }; vector<Later> timers;
};
extern Game game;

namespace buckets {                                              // enemies sorted by place, so that a shot only looks at those nearby
constexpr double SIZE = 110;
void build();
const vector<Enemy*>* at(double x, double y);
}

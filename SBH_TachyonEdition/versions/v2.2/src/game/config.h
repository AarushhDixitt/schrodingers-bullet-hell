// The numbers of the game, read from data/config.json. Change them there and start the game again: nothing has to be built.
#pragma once
#include "core/json.h"

struct Tuning {
  struct { double speed, grip, focusMul, focusSpread, hitR, drawSize, fireRate, bulletSpeed, bulletLife, bulletDmg, maxQubits, maxBoost, invulnAfterHit, invulnDecided, invulnRespawn, splitGrace; } player;
  struct { double max, regen, regenDelay, splitCost, minToSplit, drainBase, drainExp, envR, envPer, envMax, hitCost, foldRefund; } coh;   // coherence: the blue bar
  struct { double dur, mul, tapDur, tapMul, tapWin, cost, perQ, cd, soloCd, sprintMul, drain, soloDrain; } dash;
  struct { double dur, cd, invulnAfter, perfectLook, perfectPad, perfectRefund, perfectBlast, perfectHit, perfectCd; } fold; // perfectHit: how much harder a perfect fold hits at the last moment
  struct { double need, graze, perfect; } evid; // QBism: evidence for a reroll, and what a near miss and a perfect fold are worth
  struct { double fuse, dmg; } decay;
  struct { double slow, dur, recentSlow, recentDur, badDur, oddsR; } meas;                                                               // the moment the dice decide
  struct { double hp, tele, armour, window, firstDur, firstSlow; } boss;
  double multStep, multMax, grazeR;
  double spread[9], catScale[9];                                                                                                          // how far apart and how large the cats are, by number of splits
};
extern Tuning cfg;

struct Difficulty {
  string id, name, blurb; int lives = 10; double hp = 1, fire = 1, bspd = 1, espd = 1, boss = 1, drain = 1, tele = 1, gap = 1, hitR = 1, score = 1, cites = 1; string col; bool noExtra = false, locked = false;
};
struct Chapter { string title, boss, saying, author, aim; };
struct Wave1 { vector<string> laws; string boss, name, last; }; // one wave of the campaign

namespace config {
void load();
extern vector<Difficulty> difficulties;      // from easy to hard
extern vector<Chapter> chapters;             // each ends with its boss
extern vector<Wave1> campaign;
constexpr int CHAPTER_LEN = 4;               // waves in a chapter
int rank(const string& difficulty);          // 0 for the easiest, -1 if there is none by that name
const Difficulty& difficulty(const string& id);
inline int chapterOf(int wave) { return std::min(int(chapters.size()), (wave - 1) / CHAPTER_LEN + 1); }
}
const char* roman(int n);                    // I, II, III ...

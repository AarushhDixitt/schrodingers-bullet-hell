// What the player has achieved: records, unlocked modes, medals and publications. The facts are in the save; this knows what
// they mean.
#pragma once
#include "core/json.h"

namespace progress {
Json& record(const string& variant, const string& difficulty);    // {score, wave, runs, clears, fastest, kills}
int reached(const string& difficulty);                            // the furthest chapter, on this difficulty or a harder one
bool cleared(const string& difficulty);                           // the campaign finished on it or a harder one
int furthest();
bool unlocked(std::string_view what);                             // "endless", "rush", "programme", "nobel"
bool locked(const string& difficulty);
bool beaten(const string& boss, const string& difficulty);        // on it, or harder
bool bossCat(const string& boss); extern const char* const BOSS_CAT; // the difficulty it takes to get a boss's cat
int bossesBeaten(); double bestScore();
double award(double citations);                                   // gives them, and says how many that was
}

// Medals are for mastery, and every reason pays only once. A reason is a key: "boss:die:nobel", "clear:postdoc", "endless:graduate:20"
namespace medals {
int worth(const string& key); bool paid(const string& key);
int give(const string& key);                                      // quietly
void earn(const string& key, const string& why);                  // with a note, if the run counts
void note(int n, const string& why);
int settle();                                                     // pays what the save proves was done before. How many that was
extern int owed;                                                  // for a note once the title page can be seen
struct Row { string name, about; vector<int> pay; vector<string> keys; };
extern const int PAY_BOSS[6], PAY_CLEAN[6], PAY_CLEAR[6], PAY_RUSH[6], PAY_ENDLESS[6], PAY_CYCLE[6], PAY_PROGRAMME[6]; // from High School to Nobel Committee
}

// Publications (achievements). Each pays citations once
namespace papers {
struct Paper { string id, name, desc; double cites = 0; };
void load(); const vector<Paper>& all(); const Paper* find(const string& id);
bool has(const string& id); int count();
bool unlock(const string& id, bool anyMode = false, const vector<string>& also = {}, int won = 0); // also: papers that come with it. won: medals already paid that the note should name
vector<string> standing();                                        // what the whole save proves by now, and isn't published yet
void checkStanding();
}

// What happened in the run that just ended, for the pages that report it
struct RunResult { bool counted = false, win = false, isBest = false, bestWave = false, daily = false, firstDaily = false; double cites = 0, before = 0; vector<string> records; };
namespace records { extern RunResult last; void start(); }        // start: listens to what happens in the game

// What the lab notes know. Every subject (an enemy, a law, a boss, space weather, a kind of black hole) is written up in
// stages, once and for all runs: seen for the first time, observations of what it does, a hypothesis, and a conclusion.
// The texts are in data/text/notes.json. In the save: obs[subject] = {s: first seen, at: where, o: {what: when}, n: how many, c: concluded, h: hypothesis, x: seconds on the screen}
#pragma once
#include "core/json.h"

namespace notes {
void start();                                             // reads the texts and listens to the game
const Json& subject(const string& id); const vector<string>& subjects(); // its texts; all of them in the order of the book
const Json& seen(const string& id);                       // its entry in the save, empty if there is none
string titleOf(const string& id);
int total(const string& id); int seenCount(const string& id); bool hasHypothesis(const string& id);
struct Count { int seen = 0, all = 0, done = 0; }; Count count(const vector<string>& kinds); // kinds: "enemy:", "law:" ...
void tick(double dt);
}

// The family tree of the cats. Every cat has a name. One that survives three measurements in a run is remembered, comes back
// in later runs, and is good at something. When it dies its name can pass on: Mittens II.
#pragma once
#include "core/json.h"

struct Cat;
namespace lineage {
void load();
void newRun();
string name(bool full = false);                            // for a new cat: sometimes a veteran's
void splitting(bool on);                                   // names given during one split are all different
const char* trait(const string& name);                     // what a veteran does better, "" for everybody else
bool isVet(const string& name);
bool lost(const Cat& c);                                   // a cat goes. If it was a veteran, says so and returns true
void survived(const vector<Cat>& cats, double p);
void died(const string& name, const string& cause);
Json pack(); void unpack(const Json& j);                   // for a saved run
vector<string> endRun();                                   // what to report about them
struct Trait { string id, name, desc; }; const Trait& traitOf(const string& name);
string baseOf(const string& name); string core(const string& name); // without the numeral; only the first name, which a whole line of cats shares
}

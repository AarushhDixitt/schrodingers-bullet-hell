// The Research programme: a run on a map. Each grant cycle is six layers of rooms to choose between, then a boss. Fights earn
// funding, and other rooms take it. After the third boss the paper is out; whoever goes on is on tenure track, for as long
// as it lasts.
//
// Only the rules are here. Where a page is needed (the map, a room with cards to pick from) it sends an Ask, and the page
// shows `map` or `sheet`.
#pragma once
#include "core/json.h"
#include "game/waves.h"

namespace programme {
struct Kind { const char *id, *brief, *name, *icon, *blurb; int fund; };
const vector<Kind>& kinds(); const Kind& kind(const string& id);

struct Room { int layer = 1, i = 0; string kind; vector<int> to; bool done = false; }; // to: which rooms of the next layer it leads to
struct Card { const char* icon; string tag, name, text; std::function<void()> take; bool off = false; };
struct Sheet { string title, text; vector<Card> cards; bool leave = false; bool funding = false; }; // what a room without a fight shows. leave: there is a way out without picking anything

constexpr int CYCLES = 3, LAYERS = 6;
extern vector<vector<Room>> map; extern Sheet sheet;
extern int cycle, layer, fund, rooms; extern string boss, room;    // room: the kind of the fight that is on
extern int atLayer, atRoom;                                       // where the cats are on the map; atLayer 0: at the start

void begin();
vector<Room*> reachable();
void enter(Room& r);
void leave();                                                    // out of a room, back to the map
WaveDef wave(int n);                                             // what waits in the room just entered
void fightStarts(); void roomCleared(); void bossBeaten();
string title();                                                  // "Grant cycle II of III"
string label(); string hudLine(); string where();                  // where: "CYCLE II · ROOM 5", for the HUD
string tag(const WaveDef& d);
Json pack(); void unpack(const Json& j);                         // for a saved run
}

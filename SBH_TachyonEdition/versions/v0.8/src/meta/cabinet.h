// The cabinet: everything the player can wear or change the look with. A cat, the trail of the shots, the colours, the mouse
// cursor. The list is data/looks/cabinet.json; what is owned and worn is in the save, under "cos".
#pragma once
#include "look/palette.h"

namespace cabinet {
enum Shelf : u8 { Cats, Trails, Palettes, Cursors, SHELVES };
struct Item { Shelf shelf; string id, name, desc, group, boss; int cost = 0; };   // boss: a cat that has to be earned from that boss
extern const char* const KEY[SHELVES];                    // their names in the save: "skin", "trail", "pal", "cursor"
void load();
const vector<Item>& shelf(Shelf s); const Item* find(Shelf s, const string& id);
const PaletteLook& palette(const string& id);
bool have(const Item& i); bool worn(const Item& i);
bool buy(const Item& i); void wear(const Item& i);       // buy: false if there aren't enough medals
void apply();                                             // makes the game look the way the save says
string wearing(Shelf s);
}

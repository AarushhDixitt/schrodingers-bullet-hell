// The messages in the middle of the screen, one at a time. A card (a new wave) holds the run still until it has been read.
#pragma once
#include "core/base.h"

struct Announcement {
  bool card = false; string title, sub; double t = 0, length = 2; int prio = 2;
  int n = 0; string equation, tag; bool boss = false;                     // cards
  bool experiment = false; string aim, method, saying, author;            // the big card at the start of a chapter
};
constexpr double CARD_FADE = 0.4;
namespace announce {
extern std::unique_ptr<Announcement> now;
void clear();
void banner(string title, string sub, double seconds = 1.8, int prio = -1); // prio: 5 beats everything, 1 waits for everything
void card(Announcement a);
bool reading();                                                           // the run holds still
bool dismiss();                                                           // a key was pressed; true if there was a card to put away
void tick(double dt);
}
inline void banner(string title, string sub, double seconds = 1.8, int prio = -1) { announce::banner(std::move(title), std::move(sub), seconds, prio); }

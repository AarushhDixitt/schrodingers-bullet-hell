// What the rules of the game tell the rest of the program: "this enemy was seen", "a cat survived", "shake the controller".
// Whoever is interested listens (see core/events.h). The rules never know who that is.
#pragma once
#include "core/events.h"
#include "core/text.h"

// for the lab notes. Subjects are "enemy:electron", "law:zeno", "boss:die", "event:rays", "hole:stellar"
struct Seen { string subject; };                            // it is on the screen
struct Learned { string subject; const char* what; };       // the player witnessed one of its tricks
struct Counted { string subject; };                         // one more of it was beaten
struct Feat { string id; };                                 // something a publication is waiting for
struct FeedLine { string text; const char* colour; string detail; }; // the small list at the side
struct Note { string title, text; double seconds; const char* sound = ""; string paper; double cites = 0; int medals = 0; }; // a card at the edge of the screen, once there is a calm moment. paper: the name of a publication, so that several can share one card
struct Tip { const char* key; string text; };               // a hint that is given once a run
struct Whisper { string text; int hue; double seconds; };   // a few words right beside the cat
struct Rumble { double strength; int ms; };
struct Power { const char* what; };                         // a power-up starts, for the tray of icons
struct FirstTime { string what; };                          // the guide marks what the player has met

inline void saw(string subject) { events::send(Seen{std::move(subject)}); }
inline void learned(string subject, const char* what) { events::send(Learned{std::move(subject), what}); }
inline void counted(string subject) { events::send(Counted{std::move(subject)}); }
inline void feat(string id) { events::send(Feat{std::move(id)}); }
inline void feed(string text, const char* colour = "chalk", string detail = "") { events::send(FeedLine{std::move(text), colour, std::move(detail)}); }
inline void note(string title, string text, double seconds = 5, const char* sound = "") { events::send(Note{std::move(title), std::move(text), seconds, sound}); }
inline void tip(const char* key, string text) { events::send(Tip{key, std::move(text)}); }
inline void whisper(string text, int hue, double seconds = 1.4) { events::send(Whisper{std::move(text), hue, seconds}); }
inline void rumble(double strength, int ms) { events::send(Rumble{strength, ms}); }
struct Offer { const char* move; const char* why; };         // the player might want to press this now: "fold", because "coh" runs out
struct MoveDone { const char* move; const char* why; };       // a move worked (why is ""), or didn't, and why

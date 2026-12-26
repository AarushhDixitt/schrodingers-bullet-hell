// Everything the game can ask of the sound: effects by name, the music, the voice of the announcer.
#pragma once
#include "core/base.h"

struct Tape; struct SDL_Window;
void sfx(const char* name, double value = 0);              // "boom", "split" (value: which one in a row), ...
namespace sound {
bool start(); void stop(); void loadEffects();             // start: false if this PC has no loudspeakers. The game goes on without
void hit(bool boss);                                       // a shot lands on something
void explode(double size);
void shot(int cats);                                       // the cats' own shots, all of them together
void meow(const char* mood);                               // "happy", "sad", "big"
void say(const string& text, int importance = 0);          // the announcer. 0: only if nothing else is being said, 2: always
void music(const string& kind, int wave = 1, bool again = false);              // "title", "wave", "boss", "boss2", "over", "tutorial"
void key(int chapter);
void tempo(double k);                                      // laws play with the music
void crush(bool on);
void pan(double x);
void drone(bool on);                                       // the hum of a black hole
void update(double dt);
void click(const char* kind);                              // the menus: "light", "select", "confirm", "back", "nope" ...
void clip(const char* name, double room);                  // one of the recordings in data/sound/clips
struct SongInfo { string id, group, name, about, of, why; bool locked = false; }; // of: whose song it is. why: what opens it
vector<string> ownSongs(); void addSongs(std::function<void(int)> done); void forgetSongs(); void forgetList(); std::shared_ptr<::Tape> tapeOf(const string& name); // own.cpp: the player's own mp3 files. done: how many could be read
vector<string> voices(); void speak(const string& text);    // speech.cpp: the voices Windows has
const vector<SongInfo>& songs(); const string& song();     // all of them, and the one that is playing
}

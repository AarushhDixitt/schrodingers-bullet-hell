// Hands: keyboard, mouse, controller and touch screen. Everything ends up as an action ("split") or, during a run, as one
// Steering a frame. Which key does what is kept in the settings; keys have the names a browser uses ("KeyW"), so the saved
// settings of the web version fit.
#pragma once
#include "game/player.h"
#include <SDL3/SDL_events.h>

enum class Act : u8 { Up, Down, Left, Right, Split, Fold, Focus, Dash, Pause, Mute, COUNT };
namespace input {
struct Stick { bool on = false; u64 finger = 0; double ox = 0, oy = 0, x = 0, y = 0, t = 0, moved = 0; }; // a thumb on the glass: where it came down, and where it is. In points
extern Stick moveStick, aimStick;
extern bool touch, pad, padGone;                        // what the player uses right now. padGone: the controller was unplugged while playing
extern bool playing;                                     // a run has the screen: fingers on empty glass are sticks, the mouse shoots cats apart
extern struct Mouse { double x = 0, y = 0; bool here = false; } mouse; // in points
extern bool touchFocus, touchSprint;                     // the buttons on the glass

void load();                                             // reads the settings
void event(const SDL_Event& e); void watch(const SDL_Event& e); // watch: for what a page has used already
void press(Act a);                                       // as if its key had been pressed (buttons on the glass)
bool take(Act a);                                        // was it pressed since last time? Forgets it
bool takeAny();                                          // was anything pressed?
void clear();
bool held(Act a); bool focus(); bool sprint();
void poll();                                             // once a frame: the sticks of the controller
Steering steering();                                     // what the hands want now, with the presses since last time
Vec stick(bool right);                                    // a stick of the controller, for the photo mode
void rumble(double strong, int ms);

const char* idOf(Act a); const char* nameOf(Act a);       // "split", "Split Ĥ"
extern vector<string> keys[int(Act::COUNT)]; extern vector<int> buttons[int(Act::COUNT)];
void bind(Act a, vector<string> k); void bindPad(Act a, vector<int> b); void defaults();
string codeOf(SDL_Scancode s);                           // "KeyW"
string keyName(const string& code);                      // what is printed on it: "W", "Up arrow"
const char* buttonName(int b);
bool isDown(int button); string padName();               // for the picture of a controller in the settings; "" if there is none
string cap(Act a);                                       // the short label for the HUD: "Space", or "A" on a controller
extern std::function<void(const string&)> nextKey; extern std::function<void(int)> nextButton; // the settings page waits for a key to give to an action
extern vector<string> recent; extern int strokes;        // the last few keys. strokes: so many strokes of a finger count as arrow keys
}

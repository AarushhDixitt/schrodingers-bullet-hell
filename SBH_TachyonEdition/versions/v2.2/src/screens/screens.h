// The menus: every page the player sees outside the arena. How a page is made:
//   data/pages/*.html and style.css   what is on it, and how it looks
//   screens/*.cpp                     what it says right now, and what its buttons do
// This file is what they share: opening and closing, starting and leaving a run, notes at the edge of the screen.
#pragma once
#include "core/json.h"
#include "core/text.h"
#include "game/camera.h"
#include "game/game.h"
#include "platform/app.h"
#include "platform/input.h"
#include "core/files.h"
#include "page/page.h"
#include "look/theme.h"

namespace screens {
using page::el; using page::Made; using page::need; using page::Node; using page::safe;
extern bool quit;                                              // the player leaves the program
void start();                                                  // reads the pages and listens to the game
void backKey();                                                // the back button of a phone
bool event(const SDL_Event& e);                                // true: a page took it
void tick(double dt); void draw(GpuCanvas& c);
bool open();                                                   // a page covers the game right now

// going from page to page. from: the page to come back to
void show(const string& id, const string& from = ""); void hide(const string& id); void hideAll(); bool up(const string& id);
void fit();                                                    // makes a page that is too tall a little smaller, until it fits
bool phone();                                                  // the window has the size of a phone
void click(const string& id, std::function<void()> fn);        // what a button does

// a run
struct Setup { Mode mode = Mode::Arcade; int wave = 1; RunOptions options; }; extern Setup now; // what is being played, for Restart
void play(const Setup& s); void restart(); void goOn();        // goOn: with the saved run
void pause(const string& why = ""); void resume(); void toTitle(); void home();     // home: only the page, when the program starts
void mute();                                                   // the M key
void leave();                                                  // the window is closed
void keep();                                                   // everything is saved, and the game goes on

// small things
void toast(const string& text, double seconds = 2.4); enum class Keep { Nothing, Papers, All }; void hushToasts(Keep k = Keep::Nothing);
Made icon(const string& name); void withIcon(Node& n, const string& name); void withIcon(const string& id, const string& name);
// a button that wants to be pressed twice, and is red in between. why says what will happen, in the line called note
void sure(const string& id, std::function<void()> go, const string& why, const string& note = "pause-sub"); void unsure();
void twice(Node& button, const string& words, std::function<void()> go, const string& why = "", const string& note = "");
bool asking(const string& id);
const Json& words();                                           // data/text/words.json
string causeText(const string& cause); string when(double ms); // when: "5 min ago", "25 Dec"
void handwrite(const vector<Node*>& where, bool underline = false); // every written word a little different, like a hand does it
 string plural(int n, const string& one, const string& many = "");
void grid(Node& g, double least = 260, bool even = true);      // as many columns as fit, without a lonely card in the last row
void clip(const string& text, const string& said = "Copied");  // to the clipboard
string color(int hue); string color(Rgb c);                    // as the style sheet writes it

// the pages, each in a file of its own
namespace title { void start(); void refresh(); void tick(double dt); void daily(const string& date); void straightToDaily(); bool enter(); }
namespace boot { extern bool on; void start(); void tick(double dt); void draw(GpuCanvas& c); bool event(const SDL_Event& e); bool covers(); } // the box that opens when the program starts. covers: nothing behind it can be seen, ask once for each picture
namespace caption { void tick(double dt); }                        // the line under Figure 1
namespace menu { struct Option { string value, label, group; bool off = false; }; Made make(const string& name, vector<Option> options, const string& value, std::function<void(const string&)> pick); bool isOpen(); void close(); bool event(const SDL_Event& e); }
namespace options { using menu::Option; void start(); void open(const string& from); void apply(const string& setting); void again(bool other); }
namespace cursors { // the mouse cursors from the cabinet
void start(); void tick();
void paint(Canvas& c, const string& id, bool over, double size);   // its picture, size across
extern string trying; extern bool tryOver;                        // a card in the cabinet lets you try one
}
namespace sketch { std::function<void(Canvas&, double, double)> of(const string& id); } // small moving pictures: "enemy:proton", "boss:die", "hole:stellar", "pickup:H"
namespace lab_notes { void turned(); void start(); void open(const string& from, const string& section = "", const string& subject = ""); }
namespace guide { void start(); void open(const string& from); }
namespace refs { void start(); void open(const string& from); }
namespace cabinet_page { void start(); void open(const string& from); }
namespace grants { void start(); void open(const string& from); }
inline constexpr double LEAST = 0.6, MOST = 1.8, FAINTEST = 0.15; // how small, large and see-through the parts on the screen can be made
namespace layout { extern bool editing; void start(); void open(const string& from); void close(); bool event(const SDL_Event& e); void tick(); void turned(); }
namespace photo { extern bool on; void start(); void open(); void close(); bool event(const SDL_Event& e); void tick(double dt); void capture(GpuCanvas& c); }
namespace bench { void start(); void show(bool on); bool shown(); void refresh(); void tick(double dt); void remark(Node& pane); }
namespace laboratory { void start(); void open(bool on); void place(); string code(); bool load(const string& code); } // the panel beside the arena
namespace lesson { void start(); void tick(); bool event(const SDL_Event& e); } // the box of the tutorial
namespace glass { void start(); void tick(); bool event(const SDL_Event& e); void show(bool on); void place(); double sizeOf(const string& id); double alphaOf(const string& id); Vec centre(const string& id); string at(double x, double y); }
namespace setup { void start(); void open(const string& variant, const string& from = "scr-title"); }
namespace pausing { void start(); void refresh(); }
namespace sheet { void start(); void open(const string& from); } // the one-page paper about a run
namespace report { void start(); void over(); void won(); }
namespace map { void start(); void open(); void refresh(); }
namespace choice { void start(); void discovery(const Ask& a); void special(const Ask& a); void school(const Ask& a); void room(const Ask& a); bool number(int k); }
}

// The page engine: keeps the tree of all pages, works out styles and places when something changed, paints them, and
// passes on what the hands do. How it hangs together:
//   node.h     the tree                       style.h    the style sheet, and which rules fit an element
//   layout.cpp where everything goes          paint.cpp  how it looks               page.cpp  mouse, fingers, keys, controller, movement
#pragma once
#include "page/node.h"
#include <SDL3/SDL_events.h>
class GpuCanvas;

namespace page {
extern Node root; extern Node* focused;
void start(const string& css, const vector<string>& files);
Node* id(const string& name);                                       // the element with that name, or nullptr
Node& need(const string& name);                                     // the same, for one that must exist
bool event(const SDL_Event& e);                                     // true: it was for the pages
void update(double dt); void draw(GpuCanvas& c); bool showing();     // showing: is any page open that covers the game?
void resize(); void recolour();                                     // the window changed; the palette changed
void focus(Node* n, bool ring = false); void press(Node* n);          // press: as if it had been clicked
void scrollTo(Node& n); void forget(Node& n, bool itself = false);
bool pointer(Vec& at); bool overControl();                          // where the mouse is, if there is one; and is it over something to click on?
Node* at(double x, double y);                                       // what is under this point
void layoutNow();                                                   // for tests, and for code that needs to know a size right now
Vec corner(const Node& n);                                          // where it is on the screen
extern std::function<void(Node&, const char*)> felt;                 // a control was used, for the click sound: "click", "tick", "hover"
extern std::function<bool()> back;                                  // Escape, or B on the controller
extern double now;

// between the parts of the engine
void restyle(); void layout(Node& n, double w, double h); Mat animated(Node& n, double& opacity); double glided(Node& n, const char* what, double now); void paintAll(GpuCanvas& c); void clearHits();
struct Hit { Node* n; Mat m; double x0, y0, x1, y1; bool bar = false; double w = 0, h = 0; }; extern vector<Hit> hits;                                       // everything that was painted, in order, for finding out what is under the mouse. w, h: only for a piece of text, which is smaller than its node
Svg* svgOf(Node& n); void svgPaint(Canvas& c, Node& n, double w, double h); void svgStretch(Canvas& c, const string& url, double w, double h, Ink ink); Vec svgSize(Node& n);
double widthOf(const Style& s, std::string_view t); string shaped(const Style& s, std::string_view t);
}

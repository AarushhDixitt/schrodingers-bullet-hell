// Canvas: the drawing commands of the whole game. They are the ones of a browser's canvas, under nearly the same names,
// so that everything the web version draws can be written the same way here.
//
// Two painters stand behind it. SoftCanvas (soft.h) paints into a picture in memory: for things that are drawn once and
// used often, like cats and bullets. GpuCanvas (gpu.h) turns shapes into triangles for the graphics card: for things
// that change every frame. Code that draws doesn't have to know which of the two it has.
#pragma once
#include "draw/font.h"
#include "draw/image.h"

struct Ink { Rgb c; double a; Ink(Rgb c = {}, double a = 1) : c(c), a(a) {} };                              // a colour and how solid it is
inline Ink ink(Rgb c, double a = 1) { return {c, a}; }
inline Ink ink(u32 rgb, double a = 1) { return {hex(rgb), a}; }

struct Stop { double at; Ink ink; };                              // a colour somewhere along a gradient
struct Gradient { bool round = false; double x0 = 0, y0 = 0, r0 = 0, x1 = 0, y1 = 0, r1 = 0; vector<Stop> stops; };
struct Paint {                                                    // what a shape is filled with: one colour or a gradient
  Ink ink; int gradient = -1;
  Paint(Ink i = {BLACK, 1}) : ink(i) {}
  Paint(Rgb c) : ink{c, 1} {}
  static Paint of(int gradient) { Paint p; p.gradient = gradient; return p; }
};

// Over: paint on top. Light: add light, like a glow. Erase: take away. Keep: keep only what is under the shape.
enum class Blend : u8 { Over, Light, Erase, Keep };
enum class Align : u8 { Left, Center, Right };
enum class Base : u8 { Line, Middle, Top, Bottom };               // Line: the line that letters stand on

struct Place { u16 x = 0, y = 0, w = 0, h = 0; u32 age = 0; };    // where a sprite lies in the big texture (see atlas.h)
struct Sprite { Image img; mutable Place place; bool blank = false; int w() const { return img.w; } int h() const { return img.h; } };

struct CanvasState {
  Mat m;
  Paint fillStyle, strokeStyle;
  double lineWidth = 1, alpha = 1, fade = 1, miterLimit = 10, spacing = 0;
  Blend blend = Blend::Over;
  Cap cap = Cap::Butt;
  Join join = Join::Miter;
  Font font;
  Align align = Align::Left;
  Base base = Base::Line;
  Dash dash;
  double shadowBlur = 0; Ink shadowInk;
  int clips = 0;
};

class Canvas : public CanvasState { // fade: a second alpha that multiplies the first, for making a whole part of the screen fainter
 public:
  virtual ~Canvas() = default;
  int width = 0, height = 0;                                      // in pixels

  void save() { stack.push_back(*this); }
  void restore();
  void translate(double x, double y) { m.translate(x, y); }
  void rotate(double a) { m.rotate(a); }
  void scale(double x, double y) { m.scale(x, y); }
  void scale(double k) { m.scale(k, k); }
  void setLineDash(std::initializer_list<double> d) { dash.n = 0; for (double v : d) if (dash.n < 6) dash.len[dash.n++] = v; }

  void beginPath() { path.clear(); }
  void closePath() { path.close(); }
  void moveTo(double x, double y) { path.move(m(x, y)); }
  void lineTo(double x, double y) { path.line(m(x, y)); }
  void quadraticCurveTo(double cx, double cy, double x, double y) { path.quad(m(cx, cy), m(x, y)); }
  void bezierCurveTo(double ax, double ay, double bx, double by, double x, double y) { path.cubic(m(ax, ay), m(bx, by), m(x, y)); }
  void arc(double x, double y, double r, double from = 0, double to = TAU, bool backwards = false) { path.arc(m, x, y, r, r, 0, from, to, backwards); }
  void ellipse(double x, double y, double rx, double ry, double turn = 0, double from = 0, double to = TAU, bool backwards = false) { path.arc(m, x, y, rx, ry, turn, from, to, backwards); }
  void rect(double x, double y, double w, double h) { path.rect(m, x, y, w, h); }
  void roundRect(double x, double y, double w, double h, double r) { roundRect(x, y, w, h, r, r, r, r); }
  void roundRect(double x, double y, double w, double h, double tl, double tr, double br, double bl);
  void arcTo(double x1, double y1, double x2, double y2, double r);

  void fill(bool evenOdd = false) { doFill(path, evenOdd); }
  void stroke() { doStroke(path); }
  void clip(bool evenOdd = false) { clips++; doClip(path, evenOdd); }
  void fillRect(double x, double y, double w, double h) { spare.clear(); spare.rect(m, x, y, w, h); doFill(spare, false); }
  void strokeRect(double x, double y, double w, double h) { spare.clear(); spare.rect(m, x, y, w, h); doStroke(spare); }

  // shortcuts for what the game draws most
  void dot(double x, double y, double r) { beginPath(); arc(x, y, r); fill(); }
  void ring(double x, double y, double r) { beginPath(); arc(x, y, r); closePath(); stroke(); }
  void seg(double x0, double y0, double x1, double y1) { beginPath(); moveTo(x0, y0); lineTo(x1, y1); stroke(); }
  void poly(std::initializer_list<Vec> pts, bool closed = true) { bool f = true; for (Vec p : pts) { if (f) moveTo(p.x, p.y); else lineTo(p.x, p.y); f = false; } if (closed) closePath(); }

  Paint linear(double x0, double y0, double x1, double y1, std::initializer_list<Stop> stops);
  Paint radial(double x0, double y0, double r0, double x1, double y1, double r1, std::initializer_list<Stop> stops);
  Paint gradient(Gradient g) { gradients.push_back(std::move(g)); return Paint::of(int(gradients.size()) - 1); }

  void fillText(std::string_view s, double x, double y) { doText(s, x, y, false); }
  void strokeText(std::string_view s, double x, double y) { doText(s, x, y, true); }
  double measureText(std::string_view s) const { return fonts::width(font, s, spacing); }
  Vec inward(double width, double x, double y) const;             // how far a word of this width has to move so that the edge of the picture cuts no letter off
  void label(std::string_view s, double x, double y) { Vec d = inward(measureText(s), x, y); fillText(s, x + d.x, y + d.y); } // fillText for the name of something that may stand close to the edge
  Vec textStart(double width, double x, double y) const;          // from align and base to the left end of the line

  void drawImage(const Sprite& s, double x, double y, double w, double h) { doImage(s, 0, 0, s.img.w, s.img.h, x, y, w, h); }
  void drawImage(const Sprite& s, double sx, double sy, double sw, double sh, double x, double y, double w, double h) { doImage(s, sx, sy, sw, sh, x, y, w, h); }

  Path path;
 protected:
  virtual void doFill(const Path& p, bool evenOdd) = 0;
  virtual void doStroke(const Path& p) = 0;
  virtual void doClip(const Path& p, bool evenOdd) = 0;
  virtual void undoClip(int clips) = 0;                           // back to that many clips
  virtual void doText(std::string_view s, double x, double y, bool lines) = 0;
  virtual void doImage(const Sprite& s, double sx, double sy, double sw, double sh, double x, double y, double w, double h) = 0;
  vector<CanvasState> stack;
  vector<Gradient> gradients;
  Path spare;
  Line text;
  Ribs ribs;
};

// a gradient as 256 colours in a row, premultiplied. alpha: how solid all of it is
void gradientRow(const Gradient& g, double alpha, u32 out[256]);

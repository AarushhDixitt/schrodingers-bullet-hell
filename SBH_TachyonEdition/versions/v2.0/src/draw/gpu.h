// GpuCanvas: turns drawing commands into triangles, collects them, and sends them to the graphics card in as few
// packages as possible. One package ("batch") can hold thousands of shapes, sprites and letters, solid ones and glowing
// ones, as long as they are drawn into the same place.
//
// Besides the commands of Canvas there are two fast ways in for things that exist by the thousand: sprite() and quad().
#pragma once
#include "draw/atlas.h"

struct Vertex { float x, y, u, v; u32 color; u32 kind; };        // kind: 0 picture, 1 straight gradient, 2 round gradient; the gradient's row above that

class GpuCanvas : public Canvas {
 public:
  void start();                                                  // when the graphics card is ready, and again if a phone has lost its graphics memory
  void begin(int w, int h, int targetHeight = 0);                // a new picture of that size
  void flush();                                                  // draw everything that waits
  void resetState() { static_cast<CanvasState&>(*this) = CanvasState{}; stack.clear(); }

  // a sprite with its middle at x, y (in the units of m), size w x h, turned by cos/sin; color multiplies the picture
  void sprite(const Place& p, double x, double y, double w, double h, u32 color, double c = 1, double s = 0);
  void sprite(const Sprite& p, double x, double y, double w, double h, u32 color, double c = 1, double s = 0) { sprite(atlas::find(p), x, y, w, h, color, c, s); }
  // four corners in pixels, one colour each
  void quad(Vec a, Vec b, Vec c, Vec d, u32 ca, u32 cb, u32 cc, u32 cd);

  // a thin bright line through many points, in the units of m. Much cheaper than stroke(), for things like the grid
  void wire(const Vec* pts, int n, double width, u32 color);

  bool crisp = false;                                            // text at exactly its size (menus, HUD), not from the size ladder
  struct Count { int calls = 0, vertices = 0; } count;           // since the picture began (for F3)
 protected:
  void doFill(const Path& p, bool evenOdd) override;
  void doStroke(const Path& p) override;
  void doClip(const Path& p, bool evenOdd) override;
  void undoClip(int n) override;
  void doText(std::string_view s, double x, double y, bool lines) override;
  void doImage(const Sprite& s, double sx, double sy, double sw, double sh, double x, double y, double w, double h) override;
 private:
  struct Look { u32 color; const Gradient* g = nullptr; Mat to; u32 kind = 0; double shift = 0, size = 1; }; // how to colour a point
  Look look(const Paint& p);
  void setBlend(Blend b);
  Vertex* add(int vertices, int indices);                        // room for that many; idx points at the indices
  void put(Vertex& v, Vec p, const Look& l, bool faded);
  void convexFill(const Vec* p, int n, const Look& l);
  void anyFill(const Path& p, bool evenOdd, const Look& l);
  void ribFill(const Ribs& r, const Look& l, float fade);
  void drawText(Vec at, Look l, double glow);
  void setScissor();

  vector<Vertex> verts; vector<u32> index; u32 first = 0; u32* idx = nullptr;
  GLuint vao = 0, vbo = 0, ibo = 0, ramps = 0; gl::Program prog; GLint uSize = -1;
  int rampRow = 0; std::unordered_map<u64, int> rampOf;
  int flipHeight = 0;
  struct Clip { bool box; double x0, y0, x1, y1; Path shape; bool evenOdd; }; vector<Clip> clipsNow; int stencilLevel = 0;
  Blend now = Blend::Over;
};

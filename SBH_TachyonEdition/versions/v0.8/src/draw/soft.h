// SoftCanvas: paints into a picture in memory, with exact edges and without a graphics card. Works on any thread.
#pragma once
#include "draw/canvas.h"
#include "draw/raster.h"

class SoftCanvas : public Canvas {
 public:
  SoftCanvas(int w, int h) : img(w, h) { width = img.w; height = img.h; path.tol = spare.tol = 0.1; }
  Image img;
 protected:
  void doFill(const Path& p, bool evenOdd) override;
  void doStroke(const Path& p) override;
  void doClip(const Path& p, bool evenOdd) override;
  void undoClip(int n) override { masks.resize(n); }
  void doText(std::string_view s, double x, double y, bool lines) override;
  void doImage(const Sprite& s, double sx, double sy, double sw, double sh, double x, double y, double w, double h) override;
 private:
  bool area(double x0, double y0, double x1, double y1, int out[4]) const;
  void paint(const Paint& p, bool evenOdd);          // what cover holds, in that paint
  void shadow(const Paint& p, bool evenOdd);
  void mixIn(u32& to, u32 color, float cover) const;
  Coverage cover;
  vector<vector<float>> masks;                       // one per clip, already multiplied with those before it
};

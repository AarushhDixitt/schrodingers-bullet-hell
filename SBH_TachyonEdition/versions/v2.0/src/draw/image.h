// A picture in memory. Every pixel is premultiplied RGBA (see core/color.h), row by row from the top left.
#pragma once
#include "core/color.h"

struct Image {
  int w = 0, h = 0;
  vector<u32> px;
  Image() = default;
  Image(int w, int h) : w(most(1, w)), h(most(1, h)), px(size_t(this->w) * this->h, 0) {}
  u32* row(int y) { return px.data() + size_t(y) * w; }
  const u32* row(int y) const { return px.data() + size_t(y) * w; }
};
Image blurred(const Image& src, double radius);                 // a soft copy, same size (for glows and shadows)
bool savePng(const Image& img, const string& path);             // for the photo button and for tests
string pngBytes(const Image& img);
string squeeze(std::string_view raw);                           // zlib format, used by the png writer
u32 crc32(std::string_view s);                                  // a number that changes if even one letter is different
string unsqueeze(std::string_view packed, size_t expected);     // and back

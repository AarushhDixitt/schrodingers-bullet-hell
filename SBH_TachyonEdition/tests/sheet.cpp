// Every cat design on one sheet, for looking at them.   test-sheet out.png [size of one cat] [columns]
#include "core/files.h"
#include "draw/soft.h"
#include "look/art.h"
#include "look/cats.h"
#include "core/text.h"
#include <cstdio>
int main(int n, char** a) {
  files::init(); buildPalette("off", nullptr); cats::load(); int size = n > 2 ? atoi(a[2]) : 96, cols = n > 3 ? atoi(a[3]) : 12;
  vector<string> names; string all = files::data("looks/cats.art"); for (auto& l : split(all, '\n')) if (startsWith(l, "= ") && l.back() == '0' && !contains(l, "bare")) { string s = split(l, ' ')[1]; if (!art::find("cat:" + s + " bare0")) names.push_back(s); }
  int rows = (int(names.size()) + cols - 1) / cols; SoftCanvas c(cols * size, rows * size); c.fillStyle = ink(0x0c0a18); c.fillRect(0, 0, c.width, c.height);
  for (size_t i = 0; i < names.size(); i++) cats::draw(c, int(i * 8) % 32, i % 9 == 4 ? cats::Happy : cats::Open, (i % cols + 0.5) * size, (i / cols + 0.52) * size, size * 0.9, -1, 0, nullptr, names[i]);
  savePng(c.img, a[1]); std::printf("%zu cats\n", names.size());
}

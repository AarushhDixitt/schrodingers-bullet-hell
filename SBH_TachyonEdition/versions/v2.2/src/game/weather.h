// Space weather: sudden events in Endless, Boss rush and the Research programme. Each kind is a small class in weather.cpp.
#pragma once
#include "draw/gpu.h"
#include "draw/post.h"
#include "space/fields.h"

struct Weather : Field {
  string id, name, line, law; double t = 0, length = 10; // law: one it brought along, and takes away again
  virtual void start() {}
  virtual void update(double) {}
  virtual void stop() {}
  virtual void drawUnder(GpuCanvas&) {}
  virtual void drawMid(GpuCanvas&) {}                     // over the enemies, but under your cats and the bullets
  virtual void post(Looks&) {}
};
namespace weather {
void load();
const vector<string>& ids(); string nameOf(const string& id); string glyphOf(const string& id);
extern vector<std::unique_ptr<Weather>> list; extern double next;
void clear();
void start(const string& id);
void update(double dt);
void drawUnder(GpuCanvas& c); void drawMid(GpuCanvas& c); void post(Looks& p);
}

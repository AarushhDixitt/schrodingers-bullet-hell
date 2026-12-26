// Black holes: one number, the mass, decides everything else about them: size, pull, speed, temperature, jets, and what
// happens when two of them meet. Masses are in suns. The classes are only names for ranges:
//   primordial below 3 (hot, and they evaporate), stellar, intermediate from 100 (jets), supermassive from 100,000 (only made by mergers)
#pragma once
#include "draw/gpu.h"
#include "draw/post.h"
#include "space/fields.h"

struct Pair;
struct HoleFacts { double r = 10, GM = 0, drift = 0, every0 = 0, every1 = 0, grip = 1, kick = 0, hawk = 1, jetW = 9; bool jets = false; int cls = 0; }; // what follows from the mass
struct Hole {
  double x = 0, y = 0, vx = 0, vy = 0, tvx = 0, tvy = 0, M = 20; HoleFacts f; double born = 0, arrive = 0, life = 1e9, fade = 0, fed = 0, hawk = 1, kickT = 0, recoilT = 0;
  int jet = 0; double jetT = 5, jetA = 0; const char* tag = ""; Pair* pair = nullptr; bool told = false;
  struct Dust { double r, a, life, t; int hue; }; vector<Dust> disk;
  double there() const { return arrive > 0 ? 0 : born * (1 - fade); }              // 0 to 1: how much of it is here already, or still
};
struct Pair { Hole *a, *b; double t = 0, length = 2.6, angle = 0, r0 = 0, cx = 0, cy = 0; };  // two holes on their way into each other
struct Ripples { double x, y, r, speed, w, s; bool hurts; double dmg; bool hitCat = false; vector<int> hit; }; // a gravitational wave. s: how strong

struct HoleSpec { double M = 0; int cls = -1; double arrive = 1.6, life = 1e9; const char* tag = ""; };
namespace holes {
extern vector<std::unique_ptr<Hole>> list; extern vector<Ripples> waves;
extern Field& field;
const char* className(int cls); const char* classId(int cls);
string massText(double M);
HoleFacts facts(double M);
void clear();
Hole* add(double x, double y, double M, const HoleSpec& o = {});
Hole* spawn(const HoleSpec& o = {});                                               // somewhere far from the cats
void evaporate(const char* tag);
Hole* holding(double x, double y, int cats, double run);                           // the hole those cats can't run away from, if there is one
void feed(Hole& h, Enemy& e, double share = 1);
void tear(Hole& h, Enemy& e, double dt);                                           // an elite in a hole: it loses health, then breaks free
bool threat(double pad);                                                           // is a wave or a horizon right on top of a cat?
void update(double dt);
void draw(GpuCanvas& c);
void labels(Canvas& c);
void post(Looks& p);
}

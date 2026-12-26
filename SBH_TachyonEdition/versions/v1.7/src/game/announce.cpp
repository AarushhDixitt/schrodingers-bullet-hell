#include "game/announce.h"
#include "game/game.h"

// 5 death and ending, 4 boss, 3 new wave, 2 laws, weather, elites, 1 small news. A message stays at least two seconds. A more
// important one cuts in once the current one has been readable for a moment; what waits too long is dropped, so nothing is stale.
namespace announce {
std::unique_ptr<Announcement> now;
namespace {
struct Waiting { Announcement a; double age = 0; }; vector<Waiting> queue; constexpr double STALE[] = {0, 3, 5, 12, 12, 12};
bool same(const Announcement& a, const Announcement& b) { return a.card == b.card && (a.card ? a.n == b.n : a.title == b.title); }
void show(Announcement a) { if (a.card) game.cardT = 0; now = std::make_unique<Announcement>(std::move(a)); }
void push(Announcement a) {
  if (game.mode == Mode::Attract) return;
  if (now && same(*now, a)) { if (!a.card) { now->sub = a.sub; now->t = least(now->t, 0.4); } return; } // the same news again: keep it up
  std::erase_if(queue, [&](Waiting& w) { return same(w.a, a); });
  if (!now) { show(std::move(a)); return; }
  if (a.prio >= 5 || (a.prio > now->prio && (now->t > 0.8 || now->prio <= 1))) { if (now->card && now->t < now->length * 0.6 && a.prio < 5) { now->t = 0; queue.insert(queue.begin(), {*now}); } show(std::move(a)); return; } // a card that was cut short comes back
  queue.push_back({std::move(a)}); std::stable_sort(queue.begin(), queue.end(), [](const Waiting& x, const Waiting& y) { return x.a.prio > y.a.prio; }); if (queue.size() > 6) queue.resize(6);
}
}
void clear() { now.reset(); queue.clear(); }
void banner(string title, string sub, double seconds, int prio) { Announcement a; a.title = std::move(title); a.sub = std::move(sub); a.length = most(2, seconds + 0.3); a.prio = prio >= 0 ? prio : game.boss && !game.boss->dead ? 4 : 2; push(std::move(a)); }
void card(Announcement a) { a.card = true; a.prio = 3; a.t = 0; a.length = a.experiment ? (a.saying.empty() ? 6.5 : 8) : a.boss ? 3 : 2; push(std::move(a)); }
bool reading() { return now && now->card && now->t < now->length - CARD_FADE && game.mode != Mode::Attract; }
bool dismiss() { if (!now || !now->card || now->t < (now->experiment ? 0.8 : 0.5) || !reading()) return false; now->t = most(now->t, now->length - CARD_FADE); return true; }
void tick(double dt) { std::erase_if(queue, [&](Waiting& w) { return (w.age += dt) > STALE[w.a.prio]; }); if (now && (now->t += dt) >= now->length) now.reset(); if (!now && !queue.empty()) { Announcement a = std::move(queue.front().a); queue.erase(queue.begin()); show(std::move(a)); } }
}

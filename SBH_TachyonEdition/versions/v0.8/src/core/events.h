// Events: one part of the game says what happened, others react. The rules send "a cat was hit" and don't know who listens.
// The notebook, the medals, the sound and the hints each listen for what they care about.
//
//   struct EnemyDied { Enemy& who; const char* cause; };        any plain struct can be an event
//   events::on<EnemyDied>([](const EnemyDied& e) { ... });      once, at start-up
//   events::send(EnemyDied{enemy, "fold"});
#pragma once
#include "core/base.h"

namespace events {
template <class E> vector<std::function<void(const E&)>>& listeners() { static vector<std::function<void(const E&)>> v; return v; }
template <class E, class F> void on(F fn) { listeners<E>().push_back(fn); }
template <class E> void send(const E& e) { for (auto& fn : listeners<E>()) fn(e); }
}

// Two containers for things that come and go during a fight.
//
// Pool:  a fixed row of plain items, tightly packed. Removing one moves the last one into its place, so the row never has
//        holes and nothing is ever allocated in the middle of a fight. For bullets and particles.
// Slots: items that keep their address while they live (enemies: others point at them). A Ref is a careful pointer:
//        when its target is gone it says so, instead of pointing at whatever took the place.
#pragma once
#include "core/base.h"

template <class T, int N> class Pool {
 public:
  static constexpr int max = N;
  int n = 0;
  Pool() : items(N) {}
  bool full() const { return n >= N; }
  T* add() { return n < N ? &(items[n++] = T{}) : nullptr; }
  void kill(int i) { if (i < --n) items[i] = items[n]; }
  void clear() { n = 0; }
  T& operator[](int i) { return items[i]; }
  const T& operator[](int i) const { return items[i]; }
  T* begin() { return items.data(); }
  T* end() { return items.data() + n; }
 private:
  vector<T> items;
};

template <class T> class Slots;

template <class T> class Ref {
 public:
  Ref() = default;
  Ref(T* p) : ptr(p), id(p ? p->id : 0) {}
  T* get() const { return ptr && ptr->id == id ? ptr : nullptr; } // a reused place has another id
  T* operator->() const { return get(); }
  explicit operator bool() const { return get() != nullptr; }
  void clear() { ptr = nullptr; id = 0; }
  bool operator==(const Ref& o) const { return get() == o.get(); }
 private:
  T* ptr = nullptr;
  int id = 0;
};

// T needs a field `int id`. list() is in order of arrival.
template <class T> class Slots {
 public:
  T* add() {
    T* p;
    if (!spare.empty()) { p = spare.back(); spare.pop_back(); *p = T{}; }
    else { store.push_back(std::make_unique<T>()); p = store.back().get(); }
    p->id = ++lastId; order.push_back(p); return p;
  }
  // takes out everything for which gone(item) is true
  template <class F> void sweep(F gone) {
    size_t k = 0;
    for (T* p : order) { if (gone(*p)) { p->id = 0; spare.push_back(p); } else order[k++] = p; }
    order.resize(k);
  }
  void clear() { sweep([](T&) { return true; }); }
  vector<T*>& list() { return order; }
  size_t size() const { return order.size(); }
 private:
  vector<std::unique_ptr<T>> store;
  vector<T*> order, spare;
  int lastId = 0;
};

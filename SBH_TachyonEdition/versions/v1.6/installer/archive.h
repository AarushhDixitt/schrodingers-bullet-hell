// The package inside the installer: an ordinary .zip, glued to the end of the program. So a zip program can open the
// installer too, and the build needs no packing tool of its own.
#pragma once
#include "core/base.h"

class Archive {
 public:
  struct Entry { string name; u32 packed, size, check, at; bool squeezed; }; // at: where its header starts. check: its CRC-32
  bool open(string file);                          // the whole program file. false: nothing is glued to it, or it is damaged
  bool unpack(const Entry& e, string& out) const;  // false: damaged
  const Entry* find(std::string_view name) const;
  std::string_view program() const { return std::string_view(all).substr(0, start); } // the file without its package
  u64 size() const { u64 n = 0; for (auto& e : entries) n += e.size; return n; }      // of everything, unpacked
  vector<Entry> entries; bool damaged = false;     // damaged: there is a package, but it can not be read
 private:
  string all; size_t start = 0;
};

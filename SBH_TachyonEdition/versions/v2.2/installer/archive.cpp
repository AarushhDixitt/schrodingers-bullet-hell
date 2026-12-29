#include "installer/archive.h"
#include "draw/image.h"

// ----- the .zip -----
// Its table of contents is at the very end, and tells where everything else is. "PK" marks the beginning of each piece
bool Archive::open(string file) { damaged = false; 
  all = std::move(file); entries.clear(); start = all.size();
  auto n2 = [&](size_t i) { return u32(u8(all[i]) | u8(all[i + 1]) << 8); }; auto n4 = [&](size_t i) { return n2(i) | n2(i + 2) << 16; };
  // a download that broke off has something after the program, but no table of contents any more
  if (all.size() > 1024 && all.compare(0, 2, "MZ", 2) == 0) { size_t pe = n4(60), at = 0; if (pe + 24 < all.size()) { at = pe + 24 + n2(pe + 20); size_t last = 0; for (u32 i = 0; i < n2(pe + 6) && at + 40 <= all.size(); i++, at += 40) last = std::max<size_t>(last, n4(at + 20) + size_t(n4(at + 16))); damaged = last && all.size() > last; } }
  if (all.size() < 22) return false; size_t end = all.size() - 22, stop = end > 65535 ? end - 65535 : 0; while (all.compare(end, 4, "PK\5\6", 4)) if (end-- == stop) return false;
  damaged = true; u32 count = n2(end + 10), size = n4(end + 12), from = n4(end + 16); if (u64(size) + from > end) return false;
  size_t base = end - size - from, p = end - size;   // base: how much program comes before the .zip
  for (u32 i = 0; i < count; i++) {
    if (p + 46 > end || all.compare(p, 4, "PK\1\2", 4)) return false;
    u32 way = n2(p + 10), nn = n2(p + 28); Entry e{"", n4(p + 20), n4(p + 24), n4(p + 16), n4(p + 42), way == 8}; if (p + 46 + nn > end || (way != 0 && way != 8)) return false;
    e.name = all.substr(p + 46, nn); p += 46 + nn + n2(p + 30) + n2(p + 32); if (u64(base) + e.at + 30 > all.size()) return false; e.at += u32(base);
    if (e.name.empty() || e.name.back() == '/') continue; // a folder
    if (e.name[0] == '/' || e.name.find("..") != string::npos || e.name.find(':') != string::npos || e.name.find('\\') != string::npos) return false; // would end up outside the folder
    entries.push_back(std::move(e));
  }
  start = base; damaged = false; return !entries.empty();
}
bool Archive::unpack(const Entry& e, string& out) const {
  auto n2 = [&](size_t i) { return size_t(u8(all[i]) | u8(all[i + 1]) << 8); }; if (all.compare(e.at, 4, "PK\3\4", 4)) return false;
  size_t from = e.at + 30 + n2(e.at + 26) + n2(e.at + 28); if (from + e.packed > all.size()) return false; auto raw = std::string_view(all).substr(from, e.packed);
  if (e.squeezed) out = unsqueeze("\x78\x01" + string(raw), e.size); else out = raw; // those two letters say "squeezed the usual way"; a .zip leaves them out
  return out.size() == e.size && crc32(out) == e.check;
}
const Archive::Entry* Archive::find(std::string_view name) const { for (auto& e : entries) if (e.name == name) return &e; return nullptr; }

#include "core/json.h"
#include "core/text.h"
#include <cstdlib>

const Json& Json::nothing() { static const Json n; return n; }

int Json::find(std::string_view key) const {
  if (names.size() < 12) { for (size_t i = 0; i < names.size(); i++) if (names[i] == key) return int(i); return -1; }
  auto it = index.find(string(key)); return it == index.end() ? -1 : it->second;
}

Json& Json::operator[](std::string_view key) {
  if (kind == Null) kind = Object;
  int i = find(key); if (i >= 0) return items[i];
  names.emplace_back(key); items.emplace_back();
  if (names.size() == 12) for (size_t k = 0; k < names.size(); k++) index[names[k]] = int(k);
  else if (names.size() > 12) index[names.back()] = int(names.size()) - 1;
  return items.back();
}

void Json::remove(std::string_view key) {
  int i = find(key); if (i < 0) return;
  names.erase(names.begin() + i); items.erase(items.begin() + i);
  index.clear(); if (names.size() >= 12) for (size_t k = 0; k < names.size(); k++) index[names[k]] = int(k);
}

struct JsonReader {
  const char *p, *end; string error; int depth = 0;
  void space() { while (p < end && u8(*p) <= ' ') p++; }
  Json fail(const char* why) { if (error.empty()) error = str("%s, near \"%.20s\"", why, p < end ? string(p, std::min<size_t>(20, end - p)).c_str() : "the end"); p = end; return {}; }
  string words() {
    string s; p++; // the opening quote
    while (p < end && *p != '"') {
      if (*p != '\\') { s += *p++; continue; }
      if (++p >= end) break;
      char c = *p++;
      if (c == 'n') s += '\n'; else if (c == 't') s += '\t'; else if (c == 'r') s += '\r'; else if (c == 'b') s += '\b'; else if (c == 'f') s += '\f';
      else if (c == 'u') {
        auto hex4 = [&] { u32 v = 0; for (int i = 0; i < 4 && p < end; i++) { char d = *p++; v = v * 16 + (d >= 'a' ? d - 'a' + 10 : d >= 'A' ? d - 'A' + 10 : d - '0'); } return v; };
        u32 v = hex4();
        if (v >= 0xd800 && v < 0xdc00 && end - p >= 6 && p[0] == '\\' && p[1] == 'u') { p += 2; v = 0x10000 + ((v - 0xd800) << 10) + (hex4() - 0xdc00); }
        addChar(s, v);
      } else s += c;
    }
    if (p < end) p++; else error = "a text without an end";
    return s;
  }
  Json value() {
    space(); if (p >= end) return fail("the text stops too early");
    if (depth > 200) return fail("too many levels");
    char c = *p;
    if (c == '"') return Json(words());
    if (c == '{' || c == '[') {
      Json j; j.kind = c == '{' ? Json::Object : Json::List; char close = c == '{' ? '}' : ']'; p++; depth++; space();
      if (p < end && *p == close) { p++; depth--; return j; }
      while (p < end) {
        space();
        if (c == '{') {
          if (p >= end || *p != '"') return fail("expected a name");
          string k = words(); space(); if (p >= end || *p != ':') return fail("expected ':'"); p++;
          Json v = value(); j[std::string_view(k)] = std::move(v);
        } else j.items.push_back(value());
        space(); if (p < end && *p == ',') { p++; continue; }
        if (p < end && *p == close) { p++; depth--; return j; }
        return fail("expected ',' or the end of a list");
      }
      return fail("a list without an end");
    }
    auto word = [&](const char* w) { size_t n = std::strlen(w); if (size_t(end - p) >= n && !std::strncmp(p, w, n)) { p += n; return true; } return false; };
    if (word("true")) return Json(true);
    if (word("false")) return Json(false);
    if (word("null")) return {};
    // Numbers. strtod would do, but it reads the decimal sign of the PC's language, and it is slow on big files.
    const char* from = p; bool neg = *p == '-'; if (neg) p++;
    double v = 0; int digits = 0, shift = 0;
    while (p < end && *p >= '0' && *p <= '9') { v = v * 10 + (*p++ - '0'); digits++; }
    if (p < end && *p == '.') { p++; while (p < end && *p >= '0' && *p <= '9') { v = v * 10 + (*p++ - '0'); digits++; shift--; } }
    if (!digits) { p = from; return fail("something that isn't JSON"); }
    if (p < end && (*p == 'e' || *p == 'E')) { p++; bool en = false; if (p < end && (*p == '-' || *p == '+')) en = *p++ == '-'; int e = 0; while (p < end && *p >= '0' && *p <= '9') e = e * 10 + (*p++ - '0'); shift += en ? -e : e; }
    if (digits > 17 || shift < -22 || shift > 22) v = std::strtod(string(from, p).c_str(), nullptr), neg = false;
    else if (shift < 0) v /= std::pow(10, -shift); else if (shift > 0) v *= std::pow(10, shift);
    return Json(neg ? -v : v);
  }
};

Json Json::parse(std::string_view text, string* error) {
  JsonReader r{text.data(), text.data() + text.size(), "", 0};
  Json j = r.value(); r.space();
  if (r.error.empty() && r.p != r.end) r.error = "extra text after the end";
  if (error) *error = r.error;
  return r.error.empty() ? j : Json();
}

static void writeWords(string& o, const string& s) {
  o += '"';
  for (char c : s) {
    if (c == '"' || c == '\\') { o += '\\'; o += c; } else if (c == '\n') o += "\\n"; else if (c == '\t') o += "\\t"; else if (c == '\r') o += "\\r";
    else if (u8(c) < 32) o += str("\\u%04x", c); else o += c;
  }
  o += '"';
}

void Json::writeTo(string& o, int indent) const {
  auto line = [&](int n) { if (indent >= 0) { o += '\n'; o.append(size_t(n) * 2, ' '); } };
  switch (kind) {
    case Null: o += "null"; break;
    case Bool: o += number ? "true" : "false"; break;
    case Number: o += !std::isfinite(number) ? string("null") : number == std::floor(number) && std::abs(number) < 1e15 ? str("%.0f", number) : [&] { string s = str("%.15g", number); return std::strtod(s.c_str(), nullptr) == number ? s : str("%.17g", number); }(); break;
    case Text: writeWords(o, words); break;
    case List:
      o += '['; for (size_t i = 0; i < items.size(); i++) { if (i) o += ','; line(indent + 1); items[i].writeTo(o, indent < 0 ? -1 : indent + 1); }
      if (!items.empty()) line(indent); o += ']'; break;
    case Object:
      o += '{'; bool first = true; for (size_t i = 0; i < items.size(); i++) { if (items[i].isNull()) continue; if (!first) o += ','; first = false; line(indent + 1); writeWords(o, names[i]); o += ':'; if (indent >= 0) o += ' '; items[i].writeTo(o, indent < 0 ? -1 : indent + 1); }
      if (!items.empty()) line(indent); o += '}'; break;
  }
}
string Json::write(bool pretty) const { string o; writeTo(o, pretty ? 0 : -1); return o; }

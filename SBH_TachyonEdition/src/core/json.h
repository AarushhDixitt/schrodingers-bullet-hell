// JSON: the text format for saves and for every file in data/. Reads it into a tree of values and writes it back.
//
//   Json j = Json::parse(text);
//   double hp = j["enemies"]["electron"]["hp"].num(1);    // 1 if it isn't there
//   j["name"] = "Schrodinger";
// Asking for something that isn't there never fails: it gives an empty value, and num(x), text(x) fall back to x.
#pragma once
#include "core/base.h"

class Json {
 public:
  enum Kind : u8 { Null, Bool, Number, Text, List, Object };
  Json() = default;
  Json(bool v) : kind(Bool), number(v) {}
  Json(double v) : kind(Number), number(v) {}
  Json(int v) : kind(Number), number(v) {}
  Json(const char* v) : kind(Text), words(v) {}
  Json(string v) : kind(Text), words(std::move(v)) {}
  static Json list() { Json j; j.kind = List; return j; }
  static Json object() { Json j; j.kind = Object; return j; }

  static Json parse(std::string_view text, string* error = nullptr);
  string write(bool pretty = false) const;

  Kind kind = Null;
  bool isNull() const { return kind == Null; }
  bool isNum() const { return kind == Number; }
  bool isText() const { return kind == Text; }
  bool isList() const { return kind == List; }
  bool isObject() const { return kind == Object; }

  double num(double otherwise = 0) const { return kind == Number || kind == Bool ? number : otherwise; }
  int whole(int otherwise = 0) const { return kind == Number || kind == Bool ? int(number) : otherwise; }
  bool yes(bool otherwise = false) const { return kind == Bool || kind == Number ? number != 0 : kind == Null ? otherwise : true; }
  const string& text() const { static const string none; return kind == Text ? words : none; }
  string text(const char* otherwise) const { return kind == Text ? words : otherwise; }

  // lists
  size_t size() const { return items.size(); }
  const Json& operator[](size_t i) const { return i < items.size() ? items[i] : nothing(); }
  const Json& operator[](int i) const { return i >= 0 ? (*this)[size_t(i)] : nothing(); }
  Json& at(size_t i) { return items[i]; }
  void add(Json v) { if (kind == Null) kind = List; items.push_back(std::move(v)); }
  vector<Json>::const_iterator begin() const { return items.begin(); }
  vector<Json>::const_iterator end() const { return items.end(); }
  vector<Json>& all() { return items; }

  // objects: the names keep the order they were added in
  const Json& operator[](std::string_view key) const { int i = find(key); return i < 0 ? nothing() : items[i]; }
  const Json& operator[](const char* key) const { return (*this)[std::string_view(key)]; }
  Json& operator[](std::string_view key);            // makes the entry if it is missing
  Json& operator[](const char* key) { return (*this)[std::string_view(key)]; }
  Json& operator[](const string& key) { return (*this)[std::string_view(key)]; }
  const Json& operator[](const string& key) const { return (*this)[std::string_view(key)]; }
  bool has(std::string_view key) const { return find(key) >= 0; }
  void remove(std::string_view key);
  const vector<string>& keys() const { return names; }

 private:
  double number = 0;
  string words;
  vector<Json> items;
  vector<string> names;
  std::unordered_map<string, int> index;             // only used once an object gets big
  int find(std::string_view key) const;
  static const Json& nothing();
  void writeTo(string& out, int indent) const;
  friend struct JsonReader;
};

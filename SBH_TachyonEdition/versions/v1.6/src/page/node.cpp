#include "page/node.h"
#include "core/text.h"
#include "page/page.h"

namespace page {
Node& Node::set(const string& name, const string& value) {
  if (name == "id") id = value; else if (name == "class") { classes.clear(); for (auto& c : split(value, ' ')) if (!c.empty()) classes.push_back(c); } else if (name == "style") inlineStyle = value; else if (name == "value") { this->value = atof(value.c_str()); typed = value; caret = value.size(); } else if (name == "min") least = atof(value.c_str()); else if (name == "max") most = atof(value.c_str()); else if (name == "step") step = atof(value.c_str());
  for (auto& a : attrs) if (a.first == name) { if (a.second == value) return *this; a.second = value; touch(); return *this; } attrs.emplace_back(name, value); touch(); return *this;
}
Node& Node::drop(const string& name) { for (size_t i = 0; i < attrs.size(); i++) if (attrs[i].first == name) { attrs.erase(attrs.begin() + long(i)); touch(); break; } return *this; }
Node& Node::cls(const string& c, bool on) { bool is = has(c); if (is == on) return *this; if (on) classes.push_back(c); else classes.erase(std::find(classes.begin(), classes.end(), c)); touch(); return *this; }
Node& Node::look(const string& css) { if (inlineStyle != css) { inlineStyle = css; touch(); } return *this; }
Node& Node::look(const string& name, const string& value) { string out; bool found = false; for (auto& d : split(inlineStyle, ';')) { size_t c = d.find(':'); if (c == string::npos) continue; if (trim(d.substr(0, c)) == name) { found = true; if (!value.empty()) out += name + ":" + value + ";"; } else out += d + ";"; } if (!found && !value.empty()) out += name + ":" + value + ";"; return look(out); }
Node& Node::clear() { if (!kids.empty()) { page::forget(*this); kids.clear(); touch(); } return *this; }
Node& Node::add(Made n) { if (!n) return *this; n->parent = this; kids.push_back(std::move(n)); touch(); return *this; }
Node& Node::html(const string& markup) { clear(); for (auto& k : parse(markup)) add(std::move(k)); return *this; }
Node& Node::say(const string& w) { if (kids.size() == 1 && kids[0]->isText()) { if (kids[0]->text != w) { kids[0]->text = w; touch(); } return *this; } clear(); if (w.empty()) return *this; auto t = std::make_unique<Node>(); t->text = w; return add(std::move(t)); }
string Node::words() const { if (isText()) return text; string s; for (auto& k : kids) s += k->words(); return s; }
Node* Node::find(const string& s) { for (auto& k : kids) if (!k->isText()) { if (sheet::fits(*k, s)) return k.get(); if (Node* n = k->find(s)) return n; } return nullptr; }
vector<Node*> Node::all(const string& s) { vector<Node*> v; std::function<void(Node&)> go = [&](Node& n) { for (auto& k : n.kids) if (!k->isText()) { if (sheet::fits(*k, s)) v.push_back(k.get()); go(*k); } }; go(*this); return v; }
Node* Node::closest(const string& s) { for (Node* n = this; n; n = n->parent) if (sheet::fits(*n, s)) return n; return nullptr; }
int Node::place() const { int i = 0; if (parent) for (auto& k : parent->kids) { if (k.get() == this) return i; if (!k->isText()) i++; } return -1; }
void Node::remove() { if (!parent) return; Node* p = parent; for (size_t i = 0; i < p->kids.size(); i++) if (p->kids[i].get() == this) { page::forget(*this, true); auto me = std::move(p->kids[i]); p->kids.erase(p->kids.begin() + long(i)); touch(); return; } }

Made el(const string& tag, const string& cls, const string& markup) { auto n = std::make_unique<Node>(); n->tag = tag; for (auto& c : split(cls, ' ')) if (!c.empty()) n->classes.push_back(c); if (!markup.empty()) for (auto& k : parse(markup)) n->add(std::move(k)); return n; }
string safe(const string& w) { return replaceAll(replaceAll(w, "&", "&amp;"), "<", "&lt;"); }
static string plain(std::string_view s) { // &amp; and friends
  string out; for (size_t i = 0; i < s.size();) { if (s[i] != '&') { out += s[i++]; continue; } size_t e = s.find(';', i); if (e == string::npos || e - i > 9) { out += s[i++]; continue; } string n(s.substr(i + 1, e - i - 1)); i = e + 1; if (n == "amp") out += '&'; else if (n == "lt") out += '<'; else if (n == "gt") out += '>'; else if (n == "quot") out += '"'; else if (n == "nbsp") addChar(out, 0xa0); else if (n == "shy") addChar(out, 0xad); else if (n == "times") addChar(out, 0xd7); else if (n[0] == '#') addChar(out, n[1] == 'x' ? u32(strtoul(n.c_str() + 2, nullptr, 16)) : u32(atoi(n.c_str() + 1))); else out += '&' + n + ';'; } return out;
}
vector<Made> parse(const string& s) {
  static const vector<string> ALONE = {"br", "input", "img", "hr", "meta", "link"}; vector<Made> top; vector<Node*> open; auto put = [&](Made n) -> Node* { Node* p = n.get(); if (open.empty()) top.push_back(std::move(n)); else { n->parent = open.back(); open.back()->kids.push_back(std::move(n)); } return p; };
  for (size_t i = 0; i < s.size();) {
    if (s[i] != '<') { size_t e = s.find('<', i); if (e == string::npos) e = s.size(); auto t = std::make_unique<Node>(); t->text = plain(std::string_view(s).substr(i, e - i)); if (!t->text.empty()) put(std::move(t)); i = e; continue; }
    if (s.compare(i, 4, "<!--") == 0) { size_t e = s.find("-->", i); i = e == string::npos ? s.size() : e + 3; continue; } if (s[i + 1] == '/') { size_t e = s.find('>', i); string name = trim(s.substr(i + 2, e - i - 2)); i = e + 1; for (size_t k = open.size(); k--;) if (open[k]->tag == name) { open.resize(k); break; } continue; }
    size_t k = i + 1; while (k < s.size() && (isalnum(u8(s[k])) || s[k] == '-')) k++; auto n = std::make_unique<Node>(); n->tag = s.substr(i + 1, k - i - 1); bool closed = false; while (k < s.size() && s[k] != '>') {
      if (isspace(u8(s[k]))) { k++; continue; } if (s[k] == '/') { closed = true; k++; continue; } size_t b = k; while (k < s.size() && s[k] != '=' && s[k] != '>' && s[k] != '/' && !isspace(u8(s[k]))) k++; string name = s.substr(b, k - b), v; if (k < s.size() && s[k] == '=') { k++; if (s[k] == '"' || s[k] == '\'') { char q = s[k]; size_t e = s.find(q, k + 1); v = plain(std::string_view(s).substr(k + 1, e - k - 1)); k = e + 1; } else { b = k; while (k < s.size() && s[k] != '>' && !isspace(u8(s[k]))) k++; v = s.substr(b, k - b); } } n->set(name, v); if (name == "checked") n->checked = true;
    }
    i = k + 1; bool alone = closed || std::find(ALONE.begin(), ALONE.end(), n->tag) != ALONE.end(); Node* p = put(std::move(n)); if (!alone) open.push_back(p);
  } return top;
}
}

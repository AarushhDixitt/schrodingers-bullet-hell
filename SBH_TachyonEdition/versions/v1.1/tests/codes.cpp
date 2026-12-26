// Reads save codes, one per line, and answers each with the code of what it understood, or with why it can't be used.
// tools/compare/codes.mjs sends it codes from the web version.   test-codes file.json: the texts and codes that both editions
// have to agree on ("good": text and code, "refused": codes that must not be read), see tools/compare/codes.json
#include "core/files.h"
#include "look/cats.h"
#include "look/theme.h"
#include "game/game.h"
#include "meta/cabinet.h"
#include "meta/codes.h"
#include "meta/save.h"
#include "meta/settings.h"
#include <iostream>

static int check(const char* file) {
  string all; if (!files::read(file, all)) return 2; const Json j = Json::parse(all); int bad = 0, n = 0; auto test = [&](bool ok, const string& what) { n++; if (!ok) { bad++; std::cout << "WRONG: " << what << "\n"; } };
  for (auto& g : j["good"]) { string text = g["text"].text(), code = g["code"].text(), back; test(codes::pack(text) == code, "another code for " + text.substr(0, 40)); test(codes::unpack(code, back) && back == text, "not read: " + code.substr(0, 40)); if (code.size() > 60) for (size_t i = 6; i < code.size(); i += 1 + code.size() / 200) { string x = code; x[i] = x[i] == '7' ? '8' : '7'; if (x != code) test(!codes::unpack(x, back), "a changed digit was not noticed"); } }
  for (auto& r : j["refused"]) { string c = r.isText() ? r.text() : r["code"].text(); test(!save::why(c).empty(), "accepted: " + c.substr(0, 60)); } std::cout << n << " checks, " << bad << " wrong\n"; return bad > 0;
}
int main(int count, char** words) {
  files::init(); files::readOnly = true; settings_file::load(); fonts::load(); cats::load(); buildPalette("off", nullptr); theme::load(); game.init(); cabinet::load(); save::load(); if (count > 1) return check(words[1]);
  string line; while (std::getline(std::cin, line)) { string bad = save::take(line); std::cout << "> " << (bad.empty() ? save::code() : bad) << "\n"; }
}

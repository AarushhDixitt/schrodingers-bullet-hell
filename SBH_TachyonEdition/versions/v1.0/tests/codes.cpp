// Reads save codes, one per line, and answers each with the code of what it understood, or with why it can't be used.
// tools/compare/codes.mjs sends it codes from the web version.
#include "core/files.h"
#include "look/cats.h"
#include "look/theme.h"
#include "game/game.h"
#include "meta/cabinet.h"
#include "meta/save.h"
#include "meta/settings.h"
#include <iostream>

int main() {
  files::init(); files::readOnly = true; settings_file::load(); fonts::load(); cats::load(); buildPalette("off", nullptr); theme::load(); game.init(); cabinet::load(); save::load();
  string line; while (std::getline(std::cin, line)) { string bad = save::take(line); std::cout << "> " << (bad.empty() ? save::code() : bad) << "\n"; }
}

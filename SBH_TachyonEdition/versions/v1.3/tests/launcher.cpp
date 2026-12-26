// The launcher's bookkeeping, without a window and without the internet: which versions are there, are their files whole, and does
// removing one leave everything else alone? And does each version find its own progress?
#include "core/files.h"
#include "core/text.h"
#include "launcher/copies.h"
#include "launcher/saves.h"
#include "launcher/shelf.h"
#include "launcher/sum.h"
#include <cstdio>
#include <filesystem>

static int wrong = 0; static void check(bool ok, const char* what) { if (!ok) { printf("WRONG: %s\n", what); wrong++; } }
int main() {
  namespace fs = std::filesystem; const string home = (fs::temp_directory_path() / "sbh-test-launcher").generic_string() + "/"; fs::remove_all(home); files::init(); files::setSaveFolder(home + "save/");
  check(sha256("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", "fingerprint of nothing"); check(sha256("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "fingerprint of abc");
  check(shelf::newer("1.10", "1.9") && !shelf::newer("1.2", "1.2") && shelf::newer("1.2.1", "1.2") && !shelf::newer("0.9", "1.0"), "which number is newer");

  string list = "the first line\r\nlauncher/a.txt\r\n"; auto put = [&](const string& v) { string sums, in = "versions/" + v + "/"; for (const char* f : {"SchrodingersBulletHell.exe", "data/x.txt"}) { fs::create_directories(fs::path(home + in + f).parent_path()); files::write(home + in + f, v + f); sums += sha256(v + f) + "  " + f + "\n"; list += in + f + "\r\n"; } files::write(home + in + "files.txt", sums); list += in + "files.txt\r\n"; };
  put("1.0"); put("1.10"); put("1.9"); fs::create_directories(home + "versions/1.8.part"); fs::rename(home + "versions/1.9", home + "versions/1.9.old"); fs::create_directories(home + "versions/not a version"); files::write(home + "installed.txt", list); shelf::start(home);
  check(shelf::best() && shelf::best()->v == "1.10", "the newest one on this PC"); check(shelf::all().size() == 3, "three versions"); check(!fs::exists(home + "versions/1.8.part"), "half a download is thrown away"); check(shelf::find("1.9") && shelf::find("1.9")->here, "a version comes back if a repair was cut off");
  check(shelf::whole("1.0"), "whole"); files::write(home + "versions/1.0/data/x.txt", "?"); check(!shelf::whole("1.0"), "a changed file is found");
  files::write(home + "versions/1.0/mine.txt", "mine"); check(shelf::drop("1.0").empty() && shelf::drop("1.9").empty(), "removing"); check(!shelf::drop("../1.10").empty(), "only versions can be removed"); shelf::again(); check(!shelf::find("1.0")->here && !fs::exists(home + "versions/1.9"), "gone"); check(fs::exists(home + "versions/1.0/mine.txt"), "the player's own file stays"); check(shelf::whole("1.10"), "the other version is untouched");
  string left; files::read(home + "installed.txt", left); check(left.find("the first line") == 0 && left.find("launcher/a.txt") != string::npos && left.find("versions/1.0/") == string::npos && left.find("versions/1.10/files.txt") != string::npos, "the uninstaller's list");

  // progress: a save here is only {"n": number}. play() is what a game does: it reads the save folder, and may write to it
  const string save = files::saveFolder(); auto play = [&](const string& v) { check(saves::turn(v).empty(), "changing over"); string t; return files::read(save + "save.json", t) ? Json::parse(t)["n"].whole() : 0; }; auto score = [&](int n) { files::write(save + "save.json", str("{\"n\": %d}", n)); files::write(save + "run.json", str("{\"n\": %d}", n)); };
  score(12); saves::start("1.2"); check(play("1.2") == 12, "what was there before belongs to the newest version"); check(play("1.0") == 0 && !files::exists(save + "run.json"), "an older version starts from nothing"); score(10); check(play("1.2") == 12, "1.2 has its own back"); check(play("1.0") == 10, "and so has 1.0");
  check(play("1.3") == 12, "an update takes over the newest progress, not the last one played"); score(13); check(play("1.2") == 12, "and 1.2 keeps its own"); check(play("1.1") == 0, "a version in between is no update"); check(play("1.3") == 13, "1.3 again");
  check(copies::read("1.4")["n"].whole() == 13 && copies::read("1.0")["n"].whole() == 10 && copies::read("0.9").isNull(), "looking without changing anything"); check(copies::make("1.3", "test"), "a copy"); score(14); check(copies::bringBack(copies::all()[0], "1.3") && play("1.3") == 13 && copies::all().size() == 2, "bringing it back");
  fs::rename(save + "save.json", save + "progress/1.3/save.json"); saves::start("1.3"); check(files::exists(save + "save.json") && files::exists(save + "run.json"), "a change that was cut off is finished"); check(play("1.3") == 13, "with nothing lost");
  fs::remove_all(home); printf("launcher: %d wrong\n", wrong); return wrong != 0;
}

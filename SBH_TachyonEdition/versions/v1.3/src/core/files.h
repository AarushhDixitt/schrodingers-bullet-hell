// Files: the data folder next to the program (read only) and the player's own folder (saves, log, pictures).
#pragma once
#include "core/json.h"

namespace files {
void init();                                    // finds both folders
const string& dataFolder();
const string& saveFolder();                     // on Windows: AppData\Roaming\SchrodingersBulletHell
void setSaveFolder(string path);                // for tests
void setDataFolder(string path);                // the launcher has one of its own

bool read(const string& path, string& out);     // whole file, any path
bool write(const string& path, std::string_view content); // to a second file first, then swapped, so a crash can't leave half a save
extern bool readOnly;                           // the speed test: nothing of it is saved
bool exists(const string& path);

string data(const string& name);                // a file from data/, "" if it is missing (and a line in the log)
Json json(const string& name);                  // the same, read as JSON
}

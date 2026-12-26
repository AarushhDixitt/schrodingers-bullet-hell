// The log: log.txt in the save folder. If something goes wrong on a PC I can't see, this file says what.
#pragma once
#include "core/base.h"
void logStart(const string& name = "log");  // starts a new log.txt (keeps the last one as log-before.txt)
void logLine(const char* format, ...);       // also printed when the program runs in a terminal
void watchForCrashes();                      // Windows: write where the program stopped before it closes

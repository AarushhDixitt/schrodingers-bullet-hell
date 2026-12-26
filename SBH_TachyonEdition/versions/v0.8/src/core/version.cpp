#include "core/version.h"
const string VERSION = SBH_VERSION, VERSION_NAME = string(VERSION[0] == '0' ? "Native live v" : "Native v") + VERSION;
